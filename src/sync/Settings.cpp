#include "Settings.h"
#include "Util.h"
#include <windows.h>
#include <wincrypt.h>
#include <filesystem>
#include <fstream>
#include <vector>

namespace nppis {

// ---------- secret storage (DPAPI, per-user) ----------

static std::wstring b64encode(const BYTE* d, DWORD n)
{
    DWORD need = 0;
    ::CryptBinaryToStringW(d, n, CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF,
                           nullptr, &need);
    std::wstring s(need, L'\0');
    ::CryptBinaryToStringW(d, n, CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF,
                           s.data(), &need);
    while (!s.empty() && (s.back() == L'\0')) s.pop_back();
    return s;
}

static std::vector<BYTE> b64decode(const std::wstring& s)
{
    DWORD need = 0;
    ::CryptStringToBinaryW(s.c_str(), (DWORD)s.size(), CRYPT_STRING_BASE64,
                           nullptr, &need, nullptr, nullptr);
    std::vector<BYTE> out(need);
    ::CryptStringToBinaryW(s.c_str(), (DWORD)s.size(), CRYPT_STRING_BASE64,
                           out.data(), &need, nullptr, nullptr);
    out.resize(need);
    return out;
}

// "dpapi:<base64>" — decryptable only by this user on this machine.
// Plain values pass through unchanged so hand-edited inis still work.
static std::wstring protectSecret(const std::wstring& plain)
{
    if (plain.empty()) return {};
    DATA_BLOB in{ (DWORD)(plain.size() * sizeof(wchar_t)),
                  (BYTE*)plain.data() }, out{};
    if (!::CryptProtectData(&in, L"NppMobileSync", nullptr, nullptr,
                           nullptr, 0, &out))
        return plain;
    std::wstring r = L"dpapi:" + b64encode(out.pbData, out.cbData);
    ::LocalFree(out.pbData);
    return r;
}

static std::wstring unprotectSecret(const std::wstring& stored)
{
    if (stored.rfind(L"dpapi:", 0) != 0) return stored;
    std::vector<BYTE> blob = b64decode(stored.substr(6));
    if (blob.empty()) return {};
    DATA_BLOB in{ (DWORD)blob.size(), blob.data() }, out{};
    if (!::CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr,
                             0, &out))
        return {};
    std::wstring r((const wchar_t*)out.pbData, out.cbData / sizeof(wchar_t));
    ::LocalFree(out.pbData);
    return r;
}

Settings loadSettings(const std::wstring& iniPath)
{
    Settings s;
    wchar_t buf[4096];
    DWORD n;

    n = ::GetPrivateProfileStringW(L"sync", L"local_dir", L"", buf, _countof(buf), iniPath.c_str());
    s.localDir.assign(buf, n);
    n = ::GetPrivateProfileStringW(L"sync", L"remote_dir", L"", buf, _countof(buf), iniPath.c_str());
    s.remoteDir.assign(buf, n);
    n = ::GetPrivateProfileStringW(L"sync", L"remote_url", L"", buf, _countof(buf), iniPath.c_str());
    s.remoteUrl.assign(buf, n);
    n = ::GetPrivateProfileStringW(L"sync", L"remote_user", L"", buf, _countof(buf), iniPath.c_str());
    s.remoteUser.assign(buf, n);
    n = ::GetPrivateProfileStringW(L"sync", L"remote_pass", L"", buf, _countof(buf), iniPath.c_str());
    s.remotePass = unprotectSecret(std::wstring(buf, n));
    s.autoSync = ::GetPrivateProfileIntW(L"sync", L"auto_sync", 1, iniPath.c_str()) != 0;
    s.syncOnSave = ::GetPrivateProfileIntW(L"sync", L"sync_on_save", 1, iniPath.c_str()) != 0;
    s.pollSeconds = (int)::GetPrivateProfileIntW(L"sync", L"poll_seconds", 30, iniPath.c_str());

    auto splitList = [&buf, &iniPath](const wchar_t* key) {
        std::vector<std::wstring> out;
        DWORD n = ::GetPrivateProfileStringW(L"sync", key, L"", buf, _countof(buf), iniPath.c_str());
        std::wstring v(buf, n);
        size_t pos = 0;
        while (pos < v.size()) {
            size_t sep = v.find_first_of(L",;", pos);
            std::wstring item = v.substr(pos, sep == std::wstring::npos ? std::wstring::npos : sep - pos);
            size_t a = item.find_first_not_of(L" \t"), b = item.find_last_not_of(L" \t");
            if (a != std::wstring::npos) out.push_back(item.substr(a, b - a + 1));
            if (sep == std::wstring::npos) break;
            pos = sep + 1;
        }
        return out;
    };
    s.exclude = splitList(L"exclude");
    s.include = splitList(L"include");

    s.gitAutoCommit = ::GetPrivateProfileIntW(L"sync", L"git_auto_commit", 0, iniPath.c_str()) != 0;
    s.gitPush = ::GetPrivateProfileIntW(L"sync", L"git_push", 0, iniPath.c_str()) != 0;
    n = ::GetPrivateProfileStringW(L"sync", L"git_commit_message", L"", buf, _countof(buf), iniPath.c_str());
    s.gitCommitMessage.assign(buf, n);
    return s;
}

void saveSettings(const std::wstring& iniPath, const Settings& s)
{
    ::WritePrivateProfileStringW(L"sync", L"local_dir", s.localDir.c_str(), iniPath.c_str());
    ::WritePrivateProfileStringW(L"sync", L"remote_dir", s.remoteDir.c_str(), iniPath.c_str());
    ::WritePrivateProfileStringW(L"sync", L"remote_url", s.remoteUrl.c_str(), iniPath.c_str());
    ::WritePrivateProfileStringW(L"sync", L"remote_user", s.remoteUser.c_str(), iniPath.c_str());
    ::WritePrivateProfileStringW(L"sync", L"remote_pass", protectSecret(s.remotePass).c_str(), iniPath.c_str());
    ::WritePrivateProfileStringW(L"sync", L"auto_sync", s.autoSync ? L"1" : L"0", iniPath.c_str());
    ::WritePrivateProfileStringW(L"sync", L"sync_on_save", s.syncOnSave ? L"1" : L"0", iniPath.c_str());
    ::WritePrivateProfileStringW(L"sync", L"poll_seconds", std::to_wstring(s.pollSeconds).c_str(), iniPath.c_str());
}

std::wstring defaultLocalDir()
{
    wchar_t prof[MAX_PATH];
    DWORD n = ::ExpandEnvironmentStringsW(L"%USERPROFILE%", prof, _countof(prof));
    std::wstring base = (n && n <= _countof(prof)) ? prof : L"C:\\";
    return base + L"\\Documents\\NppSync";
}

void writeDefaultSettings(const std::wstring& iniPath)
{
    // UTF-16LE + BOM so GetPrivateProfileString reads it regardless of ANSI codepage.
    std::wstring text =
        L"; NppMobileSync settings\r\n"
        L"[sync]\r\n"
        L"\r\n"
        L"; Folder on this PC whose contents get mirrored to the phone.\r\n"
        L"; Edit files under this folder in Notepad++.\r\n"
        L"local_dir=" + defaultLocalDir() + L"\r\n"
        L"\r\n"
        L"; The folder your phone can reach. Pick ONE transport:\r\n"
        L";   Syncthing    : RECOMMENDED — point this at a Syncthing-shared\r\n"
        L";                  folder on this PC. Works remotely over the\r\n"
        L";                  internet, not just on your LAN; end-to-end\r\n"
        L";                  encrypted, no account needed.\r\n"
        L";                  iPhone: Synctrain app. Android: Syncthing-Fork.\r\n"
        L";   iCloud Drive : %USERPROFILE%\\iCloudDrive\\NppSync  (needs iCloud for Windows)\r\n"
        L";   SMB share    : LAN only — the folder you share (e.g. C:\\NppSync)\r\n"
        L";   OneDrive/etc.: any cloud-drive folder works the same way\r\n"
        L";   WebDAV       : leave remote_dir empty, set remote_url below\r\n"
        L"remote_dir=\r\n"
        L"\r\n"
        L"; WebDAV transport (wins over remote_dir when set). Point at a\r\n"
        L"; dufs/nginx-dav collection, optionally fronted by a reverse\r\n"
        L"; proxy or tunnel. remote_pass is stored DPAPI-encrypted on save.\r\n"
        L"remote_url=       ; e.g. https://vps.example.com/nppsync/\r\n"
        L"remote_user=\r\n"
        L"remote_pass=\r\n"
        L"\r\n"
        L"auto_sync=1       ; 1 = sync on folder-change events / poll\r\n"
        L"sync_on_save=1    ; 1 = sync when you save a file inside local_dir\r\n"
        L"poll_seconds=30   ; fallback interval if dir watching fails; 0 disables\r\n"
        L"\r\n"
        L"; Glob filters, comma/semicolon-separated. '*' and '?' wildcards,\r\n"
        L"; case-insensitive. A pattern without '/' matches any path component\r\n"
        L"; (so '*.tmp' excludes x.tmp anywhere); a trailing '/' is a whole\r\n"
        L"; directory (so 'build/' excludes build dirs at any depth).\r\n"
        L"exclude=          ; never synced, e.g. exclude=*.tmp,build/\r\n"
        L"include=          ; if set, ONLY matching files sync, e.g. include=*.md,*.txt\r\n"
        L"\r\n"
        L"; If remote_dir is a git working copy, commit its changes after syncs.\r\n"
        L"; Requires git on PATH. Tip: add .stfolder/.stignore to that repo's\r\n"
        L"; .gitignore if remote_dir is a Syncthing folder.\r\n"
        L"git_auto_commit=0 ; 1 = git add -A + commit whenever the tree changes\r\n"
        L"git_push=0        ; 1 = also git push after each auto-commit\r\n"
        L"git_commit_message= ; empty = 'npp-mobile-sync auto-commit'\r\n";

    std::filesystem::create_directories(std::filesystem::path(iniPath).parent_path());
    std::ofstream f(iniPath, std::ios::binary | std::ios::trunc);
    const wchar_t bom = 0xFEFF;
    f.write(reinterpret_cast<const char*>(&bom), 2);
    f.write(reinterpret_cast<const char*>(text.data()), (std::streamsize)(text.size() * sizeof(wchar_t)));
}

} // namespace nppis
