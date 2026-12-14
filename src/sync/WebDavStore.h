#pragma once

#include "FileStore.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <windows.h>
#include <winhttp.h>

namespace nppis {

// IFileStore over WebDAV (PROPFIND/GET/PUT/DELETE/MKCOL) via WinHTTP.
//
// Base URL points at the DAV collection root, e.g.
//   https://notes.example.com/nppsync/
// Plain HTTP works too but basic-auth credentials then travel in clear.
//
// mtime model: WebDAV servers can't set Last-Modified on PUT, so files
// we push keep their PC mtime in a small sidecar manifest (.nppis_meta)
// in the remote root. Each manifest entry also records the server's
// Last-Modified observed right after the PUT — if that no longer
// matches, someone else rewrote the file and the server's time wins.
// Files with no manifest entry (written by the phone) always report the
// server time. Keeps every mtime the sync engine sees consistent.
class WebDavStore : public IFileStore {
public:
    WebDavStore(std::wstring baseUrl, std::wstring user, std::wstring pass,
                std::vector<std::wstring> exclude = {},
                std::vector<std::wstring> include = {});
    ~WebDavStore() override;

    bool available() override;
    bool list(std::vector<FileEntry>& out) override;
    bool readToLocal(const std::wstring& rel, const std::wstring& destAbs) override;
    bool writeFromLocal(const std::wstring& srcAbs, const std::wstring& rel) override;
    bool remove(const std::wstring& rel) override;
    std::wstring describe() const override;

private:
    struct DavResponse {
        DWORD status = 0;
        std::string body;                 // raw bytes (XML or file data)
        int64_t lastModifiedNs = 0;       // response Last-Modified, 0 if absent
        uint64_t lastModifiedTicks = 0;   // same value as FILETIME ticks
    };
    // rel -> mtimes for files we pushed. The PC mtime is kept as FILETIME
    // ticks because ns-since-1601 overflows int64 and can't be inverted;
    // reported mtimes use wrapped ns (ticks*100), matching fileTimeNs().
    struct MetaEntry {
        uint64_t size = 0;
        uint64_t mtimeTicks = 0;  // PC mtime at push (authoritative)
        int64_t serverLmNs = 0;   // server Last-Modified observed at push
    };

    // One HTTP exchange on a path under the server root.
    bool request(const wchar_t* verb, const std::wstring& davPath,
                 const std::wstring& extraHeaders,
                 const std::string& body, DavResponse& out);

    // Depth-1 PROPFIND on a collection; entries come back root-relative.
    bool propfind(const std::wstring& davPath, std::vector<FileEntry>& files,
                  std::vector<std::wstring>& dirs);
    int64_t serverLastModified(const std::wstring& rel);
    bool listDir(const std::wstring& davPath, std::vector<FileEntry>& out);
    bool mkcolPath(const std::wstring& davPath);

    bool loadMeta();
    bool saveMeta();
    std::wstring davPathFor(const std::wstring& rel) const;
    static std::string percentEncode(const std::wstring& rel);

    HINTERNET _session = nullptr;
    HINTERNET _conn = nullptr;
    std::wstring _host, _basePath;          // e.g. "/nppsync"
    INTERNET_PORT _port = 0;
    bool _https = false;
    std::wstring _user, _pass;
    std::wstring _describe;
    std::vector<std::wstring> _exclude, _include;
    std::unordered_map<std::wstring, MetaEntry> _meta;
};

} // namespace nppis
