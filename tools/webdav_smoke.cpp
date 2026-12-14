// webdav_smoke — end-to-end WebDavStore + SyncEngine check against a
// live WebDAV endpoint (dufs/nginx-dav). Verifies the transport AND the
// manifest mtime model: the second sync after a push MUST be a no-op,
// otherwise remote files ping-pong forever.
//
//   webdav_smoke.exe <base-url> <user> <pass> <local-dir>
//
// Exit 0 on success, 1 on failure. Leaves the remote collection clean.

#include "sync/WebDavStore.h"
#include "sync/SyncEngine.h"
#include "sync/Settings.h"
#include "sync/Util.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

using namespace nppis;
namespace fs = std::filesystem;

static int failures = 0;
static void check(bool cond, const char* what)
{
    std::printf("%s %s\n", cond ? "PASS" : "FAIL", what);
    if (!cond) ++failures;
}

static SyncReport runSync(const fs::path& local, const Settings& s)
{
    // state file must live OUTSIDE the synced root (like the real
    // plugin, which keeps it in the NPP config dir)
    SyncEngine eng(local,
        std::make_unique<WebDavStore>(s.remoteUrl, s.remoteUser, s.remotePass),
        local.parent_path() / L".smoke-state.txt",
        [](const std::wstring& m) { std::printf("   %ls\n", m.c_str()); });
    return eng.syncNow();
}

int wmain(int argc, wchar_t** argv)
{
    if (argc < 5) {
        std::printf("usage: webdav_smoke <base-url> <user> <pass> <local-dir>\n");
        return 2;
    }
    Settings s;
    s.remoteUrl = argv[1];
    s.remoteUser = argv[2];
    s.remotePass = argv[3];
    fs::path local = argv[4];
    fs::create_directories(local);

    WebDavStore probe(s.remoteUrl, s.remoteUser, s.remotePass);
    check(probe.available(), "remote available (PROPFIND/MKCOL)");
    if (!probe.available()) return 1;

    const std::wstring f1 = L"smoke-note.txt";
    const std::wstring f2 = L"smoke-from-phone.txt";

    // --- push: local file -> remote ---
    {
        std::ofstream f(local / f1, std::ios::binary);
        f << "hello from PC\n";
    }
    // Nested dir exercises recursive Depth-1 PROPFIND — a server's echo
    // of the collection itself used to recurse forever (0xc0000409).
    {
        fs::create_directories(local / L"sub\\inner");
        std::ofstream f(local / L"sub\\inner\\nested.txt", std::ios::binary);
        f << "nested file\n";
    }
    SyncReport r = runSync(local, s);
    std::printf("sync1: %ls\n", r.summary().c_str());
    check(r.pushed == 2 && r.errors == 0, "push new files");

    // --- stability: identical state must produce a no-op sync ---
    r = runSync(local, s);
    std::printf("sync2: %ls\n", r.summary().c_str());
    check(r.pushed == 0 && r.pulled == 0 && r.errors == 0
          && r.conflicts == 0, "second sync is a no-op (mtime stable)");

    // --- modify local -> pushed again ---
    {
        std::ofstream f(local / f1, std::ios::binary | std::ios::app);
        f << "edited\n";
    }
    Sleep(1100);   // HTTP-date resolution is 1s — ensure mtime moves
    r = runSync(local, s);
    std::printf("sync3: %ls\n", r.summary().c_str());
    check(r.pushed == 1 && r.errors == 0, "push after local edit");

    // --- remote-side write -> pulled ---
    {
        fs::path tmp = local / L"..\\_smoke_tmp";
        fs::create_directories(tmp);
        {
            std::ofstream f(tmp / f2, std::ios::binary);
            f << "created on the phone\n";
        }
        WebDavStore other(s.remoteUrl, s.remoteUser, s.remotePass);
        check(other.writeFromLocal((tmp / f2).wstring(), f2),
              "remote-side file written");
        std::error_code ec2;
        fs::remove_all(tmp, ec2);
    }
    Sleep(1100);
    r = runSync(local, s);
    std::printf("sync4: %ls\n", r.summary().c_str());
    check(r.pulled >= 1 && r.errors == 0, "pull remote-created file");
    {
        std::ifstream f(local / f2, std::ios::binary);
        std::string got((std::istreambuf_iterator<char>(f)),
                        std::istreambuf_iterator<char>());
        if (got != "created on the phone\n")
            std::printf("   got %zu bytes: '%s'\n", got.size(), got.c_str());
        check(got == "created on the phone\n", "pulled content matches");
    }

    // --- delete local -> propagates remote ---
    fs::remove(local / f1);
    r = runSync(local, s);
    std::printf("sync5: %ls\n", r.summary().c_str());
    check(r.removedRemote == 1 && r.errors == 0, "local delete propagates");

    // --- remote listing is clean + manifest mtime still consistent ---
    {
        WebDavStore fin(s.remoteUrl, s.remoteUser, s.remotePass);
        std::vector<FileEntry> entries;
        check(fin.list(entries), "final remote list");
        bool f1Gone = true, f2There = false, nestedThere = false;
        for (auto& e : entries) {
            if (e.relPath == f1) f1Gone = false;
            if (e.relPath == f2) f2There = true;
            if (e.relPath == L"sub/inner/nested.txt") nestedThere = true;
        }
        check(f1Gone && f2There && nestedThere, "remote state correct");
    }

    // cleanup: leave remote tidy
    {
        WebDavStore clean(s.remoteUrl, s.remoteUser, s.remotePass);
        clean.remove(f2);
        clean.remove(L"sub/inner/nested.txt");
        clean.remove(L"sub/inner");
        clean.remove(L"sub");
    }
    fs::remove_all(local / L"sub");
    fs::remove(local / f2);
    fs::remove(local.parent_path() / L".smoke-state.txt");

    std::printf("%s\n", failures ? "SMOKE FAILED" : "SMOKE OK");
    return failures ? 1 : 0;
}
