#include "WebDavStore.h"
#include "Util.h"
#include <fstream>
#include <regex>

namespace nppis {

static const wchar_t kMetaName[] = L".nppis_meta";

// ---------- time helpers ----------

// FILETIME ticks are 100ns on the same 1601 epoch MSVC's
// std::filesystem::file_clock uses, so *100 gives ns directly comparable
// to Util's fileTimeNs().
static int64_t fileTimeToNs(const FILETIME& ft)
{
    return ((int64_t(ft.dwHighDateTime) << 32) | ft.dwLowDateTime) * 100;
}

static int64_t httpDateToNs(const std::wstring& s)
{
    SYSTEMTIME st{};
    if (!::WinHttpTimeToSystemTime(s.c_str(), &st)) return 0;
    FILETIME ft{};
    return ::SystemTimeToFileTime(&st, &ft) ? fileTimeToNs(ft) : 0;
}

// file_clock ticks (100ns units) — the exact inverse of
// fileTimeNs()'s wrapped multiply, so dest mtimes round-trip.
static uint64_t fileTicks(const std::filesystem::path& p)
{
    std::error_code ec;
    auto t = std::filesystem::last_write_time(p, ec);
    return ec ? 0 : (uint64_t)t.time_since_epoch().count();
}

static int64_t ticksToNs(uint64_t ticks) { return (int64_t)(ticks * 100); }

static uint64_t httpDateToTicks(const std::wstring& s)
{
    SYSTEMTIME st{};
    if (!::WinHttpTimeToSystemTime(s.c_str(), &st)) return 0;
    FILETIME ft{};
    if (!::SystemTimeToFileTime(&st, &ft)) return 0;
    return (uint64_t(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
}

static void setLocalMtime(const std::wstring& abs, uint64_t ticks)
{
    FILETIME ft{};
    ft.dwLowDateTime = (DWORD)(ticks & 0xFFFFFFFF);
    ft.dwHighDateTime = (DWORD)(ticks >> 32);
    HANDLE h = ::CreateFileW(abs.c_str(), FILE_WRITE_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        ::SetFileTime(h, nullptr, nullptr, &ft);
        ::CloseHandle(h);
    }
}

// ---------- minimal XML helpers (DAV multistatus only) ----------

// Inner text of the first element whose local tag name matches `name`
// (any namespace prefix). "" when absent.
static std::string tagText(const std::string& xml, const std::string& name)
{
    std::regex re("<(?:[A-Za-z0-9_]+:)?" + name +
                  "(?:\\s[^>]*)?>([\\s\\S]*?)</(?:[A-Za-z0-9_]+:)?" + name + ">",
                  std::regex::icase | std::regex::optimize);
    std::smatch m;
    return std::regex_search(xml, m, re) ? m[1].str() : std::string();
}

// Inner content of every <response> element in a multistatus body.
static std::vector<std::string> responseBlocks(const std::string& xml)
{
    std::vector<std::string> out;
    std::regex re("<(?:[A-Za-z0-9_]+:)?response(?:\\s[^>]*)?>([\\s\\S]*?)"
                  "</(?:[A-Za-z0-9_]+:)?response>",
                  std::regex::icase | std::regex::optimize);
    for (std::sregex_iterator it(xml.begin(), xml.end(), re), end;
         it != end; ++it)
        out.push_back((*it)[1].str());
    return out;
}

static bool blockIsCollection(const std::string& blk)
{
    std::string rt = tagText(blk, "resourcetype");
    for (auto& c : rt) c = (char)tolower((unsigned char)c);
    return rt.find("collection") != std::string::npos;
}

// ---------- encoding ----------

static std::wstring percentDecodePath(const std::string& s)
{
    std::string out;
    out.reserve(s.size());
    auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int hi = hex(s[i + 1]), lo = hex(s[i + 2]);
            if (hi >= 0 && lo >= 0) { out += (char)((hi << 4) | lo); i += 2; continue; }
        }
        out += s[i];
    }
    return u82w(out);
}

std::string WebDavStore::percentEncode(const std::wstring& rel)
{
    std::string u8 = w2u8(rel), out;
    out.reserve(u8.size());
    for (unsigned char c : u8) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
            || (c >= '0' && c <= '9') || c == '/' || c == '-' || c == '_'
            || c == '.' || c == '~')
            out += (char)c;
        else {
            char b[4];
            sprintf_s(b, "%%%02X", c);
            out += b;
        }
    }
    return out;
}

// ---------- ctor / dtor ----------

WebDavStore::WebDavStore(std::wstring baseUrl, std::wstring user,
                         std::wstring pass,
                         std::vector<std::wstring> exclude,
                         std::vector<std::wstring> include)
    : _user(std::move(user)), _pass(std::move(pass)),
      _exclude(std::move(exclude)), _include(std::move(include)),
      _describe(baseUrl)
{
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof uc;
    wchar_t host[256]{}, path[2048]{}, extra[2048]{};
    uc.lpszHostName   = host;  uc.dwHostNameLength   = _countof(host);
    uc.lpszUrlPath    = path;  uc.dwUrlPathLength    = _countof(path);
    uc.lpszExtraInfo  = extra; uc.dwExtraInfoLength  = _countof(extra);

    if (!::WinHttpCrackUrl(baseUrl.c_str(), 0, 0, &uc)) return;

    _host = host;
    _port = uc.nPort;
    _https = (uc.nScheme == INTERNET_SCHEME_HTTPS);
    _basePath = path;
    while (!_basePath.empty() && _basePath.back() == L'/')
        _basePath.pop_back();

    // Direct access only: remote_url is localhost/LAN or the user's own
    // VPS endpoint. AUTOMATIC_PROXY triggers WPAD discovery inside webio
    // which fail-fasts (0xc0000409) on a plugin worker thread.
    _session = ::WinHttpOpen(L"NppMobileSync/1.0",
        WINHTTP_ACCESS_TYPE_NO_PROXY,
        WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (_session) {
        ::WinHttpSetTimeouts(_session, 15000, 15000, 30000, 30000);
        _conn = ::WinHttpConnect(_session, _host.c_str(), _port, 0);
    }
}

WebDavStore::~WebDavStore()
{
    if (_conn) ::WinHttpCloseHandle(_conn);
    if (_session) ::WinHttpCloseHandle(_session);
}

// ---------- transport ----------

std::wstring WebDavStore::davPathFor(const std::wstring& rel) const
{
    return _basePath + L"/" + u82w(percentEncode(rel));
}

bool WebDavStore::request(const wchar_t* verb, const std::wstring& davPath,
                          const std::wstring& extraHeaders,
                          const std::string& body, DavResponse& out)
{
    out = {};
    if (!_conn) return false;

    HINTERNET req = ::WinHttpOpenRequest(_conn, verb, davPath.c_str(),
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
        _https ? WINHTTP_FLAG_SECURE : 0);
    if (!req) return false;

    bool ok = false;
    do {
        if (!_user.empty())
            ::WinHttpSetCredentials(req, WINHTTP_AUTH_TARGET_SERVER,
                WINHTTP_AUTH_SCHEME_BASIC, _user.c_str(), _pass.c_str(),
                nullptr);

        if (!extraHeaders.empty()
            && !::WinHttpAddRequestHeaders(req, extraHeaders.c_str(),
                (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD))
            break;

        if (!::WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                body.empty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID)body.data(),
                (DWORD)body.size(), (DWORD)body.size(), 0)
            || !::WinHttpReceiveResponse(req, nullptr))
            break;

        DWORD sz = sizeof out.status;
        ::WinHttpQueryHeaders(req,
            WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &out.status, &sz,
            WINHTTP_NO_HEADER_INDEX);

        SYSTEMTIME st{};
        DWORD stSz = sizeof st;
        if (::WinHttpQueryHeaders(req,
                WINHTTP_QUERY_LAST_MODIFIED | WINHTTP_QUERY_FLAG_SYSTEMTIME,
                WINHTTP_HEADER_NAME_BY_INDEX, &st, &stSz,
                WINHTTP_NO_HEADER_INDEX)) {
            FILETIME ft{};
            if (::SystemTimeToFileTime(&st, &ft)) {
                out.lastModifiedTicks =
                    (uint64_t(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
                out.lastModifiedNs = ticksToNs(out.lastModifiedTicks);
            }
        }

        DWORD avail = 0;
        do {
            if (!::WinHttpQueryDataAvailable(req, &avail)) break;
            if (avail) {
                size_t off = out.body.size();
                out.body.resize(off + avail);
                DWORD got = 0;
                if (!::WinHttpReadData(req, out.body.data() + off, avail, &got))
                    { out.body.resize(off); break; }
                out.body.resize(off + got);
            }
        } while (avail > 0);

        ok = true;
    } while (false);

    ::WinHttpCloseHandle(req);
    return ok;
}

// ---------- PROPFIND / listing ----------

static const char kPropfindBody[] =
    "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
    "<D:propfind xmlns:D=\"DAV:\">"
    "<D:prop><D:resourcetype/><D:getcontentlength/><D:getlastmodified/>"
    "</D:prop></D:propfind>";

// Depth-limited PROPFIND on a collection. `files`/`dirs` get entries
// relative to the store root (collections excluded from `files`).
bool WebDavStore::propfind(const std::wstring& davPath,
                           std::vector<FileEntry>& files,
                           std::vector<std::wstring>& dirs)
{
    files.clear(); dirs.clear();
    DavResponse r;
    if (!request(L"PROPFIND", davPath,
            L"Content-Type: application/xml\r\nDepth: 1\r\n",
            kPropfindBody, r))
        return false;
    if (r.status != 207 && (r.status < 200 || r.status > 299))
        return false;

    const std::wstring prefix = _basePath + L"/";
    std::wstring selfPath = percentDecodePath(w2u8(davPath));
    while (!selfPath.empty() && selfPath.back() == L'/') selfPath.pop_back();
    for (const auto& blk : responseBlocks(r.body)) {
        std::wstring href = percentDecodePath(tagText(blk, "href"));
        // Some servers return absolute URLs in <href> — strip
        // scheme://authority so the path-prefix checks below hold
        if (href.rfind(L"http://", 0) == 0 || href.rfind(L"https://", 0) == 0) {
            size_t p = href.find(L'/', href.find(L"://") + 3);
            href = (p == std::wstring::npos) ? L"/" : href.substr(p);
        }
        std::wstring trimmed = href;
        while (!trimmed.empty() && trimmed.back() == L'/') trimmed.pop_back();
        if (trimmed == selfPath) continue;          // the collection itself
        if (href.rfind(prefix, 0) != 0) continue;   // outside our root — junk
        std::wstring rel = href.substr(prefix.size());
        if (!rel.empty() && rel.back() == L'/') rel.pop_back();
        if (rel.empty() || isIgnoredRel(rel)) continue;

        if (blockIsCollection(blk)) {
            dirs.push_back(rel);
        } else {
            FileEntry e;
            e.relPath = rel;
            std::string len = tagText(blk, "getcontentlength");
            if (!len.empty()) e.size = strtoull(len.c_str(), nullptr, 10);
            std::string lms = tagText(blk, "getlastmodified");
            if (!lms.empty()) e.mtimeNs = ticksToNs(httpDateToTicks(u82w(lms)));
            files.push_back(std::move(e));
        }
    }
    return true;
}

// Server-reported Last-Modified for a single file (Depth 0 PROPFIND).
int64_t WebDavStore::serverLastModified(const std::wstring& rel)
{
    DavResponse r;
    if (!request(L"PROPFIND", davPathFor(rel),
            L"Content-Type: application/xml\r\nDepth: 0\r\n",
            kPropfindBody, r) || r.status != 207)
        return 0;
    for (const auto& blk : responseBlocks(r.body)) {
        std::string lms = tagText(blk, "getlastmodified");
        if (!lms.empty()) return httpDateToNs(u82w(lms));
    }
    return 0;
}

bool WebDavStore::listDir(const std::wstring& davPath,
                          std::vector<FileEntry>& out)
{
    std::vector<FileEntry> files;
    std::vector<std::wstring> dirs;
    std::wstring p = davPath;
    if (p.empty() || p.back() != L'/') p += L'/';
    if (!propfind(p, files, dirs)) return false;

    for (const auto& d : dirs)
        if (!matchAny(_exclude, d, true))
            listDir(davPathFor(d), out);

    for (auto& e : files) {
        if (matchAny(_exclude, e.relPath, false)
            || (!_include.empty() && !matchAny(_include, e.relPath, false)))
            continue;
        // Manifest mtime wins only while the server copy is the one we
        // uploaded — a different server Last-Modified means the phone
        // (or another client) rewrote the file and server time rules.
        auto mi = _meta.find(e.relPath);
        if (mi != _meta.end() && e.mtimeNs == mi->second.serverLmNs)
            e.mtimeNs = ticksToNs(mi->second.mtimeTicks);
        out.push_back(std::move(e));
    }
    return true;
}

bool WebDavStore::list(std::vector<FileEntry>& out)
{
    out.clear();
    loadMeta();
    return listDir(_basePath, out);
}

// ---------- meta manifest ----------

// Format mirrors the engine's state file: size \t pcMtimeNs \t
// serverLmNs \t rel — serverLmNs is the Last-Modified observed right
// after our PUT; if it no longer matches, the entry is stale.
bool WebDavStore::loadMeta()
{
    _meta.clear();
    DavResponse r;
    if (!request(L"GET", davPathFor(kMetaName), L"", "", r)
        || r.status < 200 || r.status > 299)
        return false;   // 404 = no manifest yet — fine

    size_t pos = 0;
    while (pos < r.body.size()) {
        size_t nl = r.body.find('\n', pos);
        std::string line = r.body.substr(pos,
            nl == std::string::npos ? nl : nl - pos);
        pos = (nl == std::string::npos) ? r.body.size() : nl + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        auto t1 = line.find('\t');
        if (t1 == std::string::npos) continue;
        auto t2 = line.find('\t', t1 + 1);
        if (t2 == std::string::npos) continue;
        auto t3 = line.find('\t', t2 + 1);
        if (t3 == std::string::npos) continue;
        MetaEntry m;
        m.size       = strtoull(line.c_str(), nullptr, 10);
        m.mtimeTicks = strtoull(line.c_str() + t1 + 1, nullptr, 10);
        m.serverLmNs = strtoll(line.c_str() + t2 + 1, nullptr, 10);
        _meta[u82w(line.substr(t3 + 1))] = m;
    }
    return true;
}

bool WebDavStore::saveMeta()
{
    std::string buf = "# nppsync webdav meta v1\n";
    for (auto& [rel, m] : _meta)
        buf += std::to_string(m.size) + '\t' + std::to_string(m.mtimeTicks)
             + '\t' + std::to_string(m.serverLmNs) + '\t' + w2u8(rel) + '\n';
    DavResponse r;
    return request(L"PUT", davPathFor(kMetaName),
                   L"Content-Type: application/octet-stream\r\n", buf, r)
           && r.status >= 200 && r.status < 300;
}

// ---------- collection creation ----------

// MKCOL every path segment of `davPath` (absolute server path) in order.
// 405/403/409 mid-chain = already exists — keep going.
bool WebDavStore::mkcolPath(const std::wstring& davPath)
{
    std::wstring acc;
    size_t pos = 0;
    while (pos < davPath.size()) {
        size_t sep = davPath.find(L'/', pos);
        std::wstring seg = davPath.substr(pos,
            sep == std::wstring::npos ? sep : sep - pos);
        pos = (sep == std::wstring::npos) ? davPath.size() : sep + 1;
        if (seg.empty()) { acc += L"/"; continue; }
        acc += (acc.empty() || acc.back() == L'/' ? L"" : L"/") + seg;
        DavResponse r;
        if (!request(L"MKCOL", acc, L"", "", r)) return false;
        if (r.status >= 400 && r.status != 405 && r.status != 403
            && r.status != 409)
            return false;
    }
    return true;
}

// ---------- IFileStore ops ----------

bool WebDavStore::available()
{
    DavResponse r;
    if (!request(L"PROPFIND",
            _basePath.empty() ? L"/" : _basePath + L"/",
            L"Content-Type: application/xml\r\nDepth: 0\r\n",
            kPropfindBody, r))
        return false;
    if (r.status == 207 || (r.status >= 200 && r.status < 300)) return true;
    // Missing root collection — create it so first-run just works.
    if (r.status == 404)
        return mkcolPath(_basePath);
    return false;
}

bool WebDavStore::readToLocal(const std::wstring& rel,
                              const std::wstring& destAbs)
{
    DavResponse r;
    if (!request(L"GET", davPathFor(rel), L"", "", r)
        || r.status < 200 || r.status > 299)
        return false;

    std::error_code ec;
    std::filesystem::create_directories(
        std::filesystem::path(destAbs).parent_path(), ec);
    {
        std::ofstream f(destAbs, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(r.body.data(), (std::streamsize)r.body.size());
    }

    // Dest mtime = what list() reports for this file, keeping the
    // engine's recorded state consistent.
    uint64_t m = r.lastModifiedTicks;
    auto mi = _meta.find(rel);
    if (mi != _meta.end()) {
        if (r.lastModifiedNs == mi->second.serverLmNs) {
            m = mi->second.mtimeTicks;          // still our upload
        } else {
            _meta.erase(mi);                    // rewritten remotely — stale
            saveMeta();
        }
    }
    if (m) setLocalMtime(destAbs, m);
    return true;
}

bool WebDavStore::writeFromLocal(const std::wstring& srcAbs,
                                 const std::wstring& rel)
{
    // ensure parent collections exist (mkcolPath is idempotent)
    size_t sep = rel.find_last_of(L'/');
    if (sep != std::wstring::npos
        && !mkcolPath(davPathFor(rel.substr(0, sep))))
        return false;

    std::ifstream f(srcAbs, std::ios::binary);
    if (!f) return false;
    std::string data((std::istreambuf_iterator<char>(f)),
                     std::istreambuf_iterator<char>());

    DavResponse r;
    if (!request(L"PUT", davPathFor(rel),
            L"Content-Type: application/octet-stream\r\n", data, r)
        || r.status < 200 || r.status > 299)
        return false;

    // Record the PC mtime + the server LM we just caused so list() can
    // keep reporting the PC time until someone else rewrites the file.
    loadMeta();
    MetaEntry m;
    std::error_code ec;
    m.size = std::filesystem::file_size(srcAbs, ec);
    m.mtimeTicks = fileTicks(srcAbs);
    m.serverLmNs = serverLastModified(rel);
    _meta[rel] = m;
    saveMeta();
    return true;
}

bool WebDavStore::remove(const std::wstring& rel)
{
    DavResponse r;
    bool ok = request(L"DELETE", davPathFor(rel), L"", "", r)
              && ((r.status >= 200 && r.status < 300) || r.status == 404);
    if (ok && _meta.erase(rel)) saveMeta();
    return ok;
}

std::wstring WebDavStore::describe() const
{
    return _describe;
}

} // namespace nppis
