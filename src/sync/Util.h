#pragma once

#include <windows.h>
#include <chrono>
#include <cstdint>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <string>

namespace nppis {

// last-write time in ns since the filesystem clock's epoch (stable across runs)
inline int64_t fileTimeNs(const std::filesystem::path& p)
{
    std::error_code ec;
    auto t = std::filesystem::last_write_time(p, ec);
    if (ec) return 0;
    return std::chrono::duration_cast<std::chrono::nanoseconds>(t.time_since_epoch()).count();
}

inline std::string w2u8(const std::wstring& w)
{
    if (w.empty()) return {};
    int n = ::WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

inline std::wstring u82w(const std::string& s)
{
    if (s.empty()) return {};
    int n = ::MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

inline uint64_t fnv1aFile(const std::filesystem::path& p, bool& ok)
{
    ok = false;
    std::ifstream f(p, std::ios::binary);
    if (!f) return 0;
    uint64_t h = 14695981039346656037ull;
    char buf[8192];
    while (f) {
        f.read(buf, sizeof buf);
        std::streamsize n = f.gcount();
        for (std::streamsize i = 0; i < n; ++i) {
            h ^= (unsigned char)buf[i];
            h *= 1099511628211ull;
        }
    }
    ok = true;
    return h;
}

inline std::wstring timestampNow()
{
    SYSTEMTIME st{};
    ::GetLocalTime(&st);
    wchar_t b[32];
    swprintf(b, 32, L"%04d%02d%02d-%02d%02d%02d",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return b;
}

inline void logLine(const std::filesystem::path& logFile, const std::wstring& msg)
{
    std::ofstream f(logFile, std::ios::app | std::ios::binary);
    if (!f) return;
    SYSTEMTIME st{};
    ::GetLocalTime(&st);
    char b[64];
    sprintf_s(b, "%04d-%02d-%02d %02d:%02d:%02d  ",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    f << b << w2u8(msg) << "\r\n";
}

// ---------- path pattern matching (shared by all file stores) ----------

// rel is '/'-separated. Patterns: '?'/'*' case-insensitive; no slash =>
// match any path component; trailing '/' => directory pattern (matches
// the dir and anything under it, never a file of that name).
inline bool wildMatch(const wchar_t* pat, const wchar_t* str)
{
    while (*pat) {
        if (*pat == L'*') {
            while (*pat == L'*') ++pat;
            if (!*pat) return true;
            for (const wchar_t* s = str; ; ++s) {
                if (wildMatch(pat, s)) return true;
                if (!*s) return false;
            }
        }
        if (!*str) return false;
        if (*pat != L'?' && towlower(*pat) != towlower(*str)) return false;
        ++pat; ++str;
    }
    return !*str;
}

inline bool patMatch(std::wstring p, const std::wstring& rel, bool isDir)
{
    bool dirPat = !p.empty() && (p.back() == L'/' || p.back() == L'\\');
    if (dirPat) p.pop_back();
    if (p.empty()) return false;
    if (p.find_first_of(L"/\\") != std::wstring::npos)
        return !dirPat && wildMatch(p.c_str(), rel.c_str());
    for (size_t pos = 0; ;) {
        size_t sep = rel.find(L'/', pos);
        bool last = (sep == std::wstring::npos);
        std::wstring comp = rel.substr(pos, last ? std::wstring::npos : sep - pos);
        if (!(dirPat && last && !isDir) && wildMatch(p.c_str(), comp.c_str()))
            return true;
        if (last) return false;
        pos = sep + 1;
    }
}

inline bool matchAny(const std::vector<std::wstring>& pats,
                     const std::wstring& rel, bool isDir)
{
    for (const auto& p : pats)
        if (patMatch(p, rel, isDir)) return true;
    return false;
}

// Sync-internal names never synced from any store type.
inline bool isIgnoredRel(const std::wstring& rel)
{
    for (const auto& part : std::filesystem::path(rel)) {
        const std::wstring n = part.wstring();
        if (n == L".nppis_meta" || n == L".conflicts" || n == L".stfolder"
            || n == L".stignore" || n == L".stversions"
            || n.rfind(L".syncthing.", 0) == 0)
            return true;
    }
    return false;
}

// True if `path` is `dir` itself or lives underneath it (case-insensitive,
// separator-insensitive). Purely lexical — no filesystem access.
inline bool isUnderDir(const std::wstring& dir, const std::wstring& path)
{
    if (dir.empty() || path.empty()) return false;
    std::wstring d = std::filesystem::path(dir).lexically_normal().generic_wstring();
    std::wstring p = std::filesystem::path(path).lexically_normal().generic_wstring();
    for (auto& c : d) c = (wchar_t)towlower(c);
    for (auto& c : p) c = (wchar_t)towlower(c);
    if (p == d) return true;
    if (d.back() != L'/') d += L'/';
    return p.rfind(d, 0) == 0;
}

} // namespace nppis
