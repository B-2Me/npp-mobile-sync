# NppMobileSync

[![Buy me a coffee](https://img.shields.io/badge/coffee-FFDD00?logo=buy-me-a-coffee&logoColor=black)](https://buymeacoffee.com/nathan_)

A Notepad++ plugin that syncs a notes folder with your phone — iPhone,
Android, anything that can reach a shared folder. The plugin never talks to
the device directly; it syncs a local folder with a "remote" folder that
your phone can reach through whatever transport you choose (SMB share,
Syncthing, iCloud Drive, ...).

## How it works

```
Notepad++  ⇄  local_dir   ⇄  [SyncEngine]  ⇄  remote_dir  ⇄  phone
             (edit here)      two-way merge   (folder the    (via SMB share,
                                             phone can see)  iCloud, Syncthing)
```

The plugin mirrors `local_dir` ↔ `remote_dir` both ways:

- watches both directories (`ReadDirectoryChangesW`, 1.5 s debounce; polling
  fallback when a folder can't be watched)
- syncs on startup, on change, when you save a file inside `local_dir`, and on
  demand via **Plugins → Mobile Sync → Sync now**
- change detection: size + mtime vs. last-sync state (4 s tolerance for
  SMB/FAT timestamp granularity); content hash when both sides differ
- conflicts: **last-writer-wins**, losing copy preserved in
  `local_dir\.conflicts\` — nothing is ever silently lost
- deletions propagate both ways
- log: `%APPDATA%\Notepad++\plugins\config\NppMobileSync.log`

## Install

1. **Install [Notepad++](https://notepad-plus-plus.org/downloads/)** if you
   haven't — any recent release, any architecture (x64 / x86 / ARM64 all
   supported). `winget install Notepad++.Notepad++` works too.
2. Download `NppMobileSync.<ver>.<arch>.zip` from
   [releases](https://github.com/B-2Me/npp-mobile-sync/releases/latest)
   and unzip into `%ProgramFiles%\Notepad++\plugins\` so you get
   `plugins\NppMobileSync\NppMobileSync.dll`.
3. Restart Notepad++ → **Plugins → Mobile Sync → Settings…** and set
   `local_dir` / `remote_dir`. Saving the INI live-reloads — done.

Once the [plugin-list submission](#roadmap--ideas) lands this all becomes
*Plugins → Plugins Admin → Mobile Sync → Install*.

## Pick your transport

`remote_dir` is just a folder. What makes it reach the phone is your choice:

### SMB share (most private, no cloud)

Share a folder on this PC; the iPhone connects directly.

1. Run `tools\setup-smb-share.ps1` as admin (creates `C:\NppSync`, shares it).
2. Set `remote_dir=C:\NppSync`.
3. iPhone: **Files** → ⋯ → *Connect to Server* → `smb://YOUR-PC` (or Tailscale
   IP — works off-LAN over your tailnet).
4. Edit on iPhone with **Runestone** (free, opens files in place via Files) or
   **FileBrowser** (paid, best SMB client, built-in editor).

Traffic never leaves your LAN/tailnet. Notes live only on your hardware.

### iCloud Drive (least friction, works anywhere)

1. Install *iCloud for Windows*, sign in, enable iCloud Drive.
2. Set `remote_dir=%USERPROFILE%\iCloudDrive\NppSync`.
3. On iPhone, files appear in **Files → iCloud Drive → NppSync**; edit with
   Runestone / Pretext / iA Writer / etc.
4. Privacy: enable **Advanced Data Protection** (Settings → iCloud → ADP) —
   iCloud Drive then syncs end-to-end encrypted, which is materially better
   than a "private" GitHub repo (access-controlled plaintext on GitHub's
   servers).

### Syncthing (E2E, no server, works over internet) — **active setup**

1. Syncthing on the PC shares `remote_dir` folder.
2. **iPhone**: **Synctrain** (free, open source, 4.9★ — recommended) or
   **Möbius Sync** ($4.99 one-time, closed source, 20 MB free cap). Files
   surface in the Files app via a file-provider extension → edit with
   Runestone etc.
3. **Android**: **Syncthing-Fork** on F-Droid/Play (the official app was
   discontinued; the fork is maintained). Runs as a real background
   service — near-real-time sync, none of iOS's suspension limitations.
   Edit files in-place with any editor (Markor, etc.).
4. Fully encrypted device-to-device; no cloud at all.

Setup sketch: run a Syncthing instance on the PC sharing `remote_dir`
(a dedicated `syncthing.exe --home <dir>` with a pinned
`listenAddresses` port avoids clashing with any existing instance), pair
the phone by device ID, and share the folder. Set the PC
peer's address to `tcp://<pc-ip>:<port>` for direct LAN sync; note iOS
only syncs while the app runs, so on iPhone shorten the folder's rescan
interval (Android doesn't need this).

### SMB on Android

Any file-manager SMB client works — **Solid Explorer** or
**Cx File Explorer** browse the share directly; editors open files
in-place. `tools\setup-smb-share.ps1` on the PC side is unchanged.

### Git (version history)

Set `remote_dir` to a git working copy and use *Send current file* / sync as
normal; `git_auto_commit=1` (optionally `git_push=1`) commits remote-side
changes automatically after syncs. For real privacy use a
self-hosted remote (Gitea etc.) or git-crypt — a GitHub "private" repo is only
access-controlled, not encrypted from the provider.

### WebDAV (self-hosted endpoint)

Point `remote_url` at a WebDAV collection (wins over `remote_dir`) —
dufs, nginx-dav, Nextcloud, anything that speaks PROPFIND:

```ini
remote_url=https://vps.example.com/nppsync/
remote_user=you
remote_pass=secret    ; stored DPAPI-encrypted after save
```

`tools/dufs/` ships a hardened localhost kit (`install-service.ps1` runs
a single-binary `dufs` endpoint at logon on `127.0.0.1:5599`) — the
easiest way to run your own endpoint. Basic auth over plain HTTP is
cleartext — use HTTPS anywhere but localhost. Phone-side, FileBrowser /
FE File Explorer (iOS) and FolderSync / Solid Explorer (Android) all
mount WebDAV natively.

## Settings

`Plugins → Mobile Sync → Settings...` opens the INI in Notepad++;
**saving it reloads the plugin config** (no restart needed).

File: `%APPDATA%\Notepad++\plugins\config\NppMobileSync.ini`

```ini
[sync]
local_dir=C:\Users\you\Documents\NppSync   ; what you edit in NPP
remote_dir=                                 ; folder the phone can reach
auto_sync=1                                 ; watch/poll sync
sync_on_save=1                              ; sync after saving inside local_dir
poll_seconds=30                             ; fallback if dir watch fails; 0=off

exclude=*.tmp,build/                        ; globs never synced ('*','?', trailing '/' = dir)
include=                                    ; if set, ONLY matching files sync

git_auto_commit=0                           ; commit remote_dir changes (if it's a git repo)
git_push=0                                  ; also push after auto-commit
git_commit_message=                         ; empty = 'npp-mobile-sync auto-commit'
```

## Build

Requires MSVC (VS 2022/2026). With the CMake bundled in VS:

```powershell
$cmake = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
& $cmake -S . -B build -A x64
& $cmake --build build --config Release
# -> build\bin64\Release\NppMobileSync.dll
```

(Any CMake ≥ 3.21 with a VS or Ninja generator works.)

## Deploy

Recommended: double-click `tools\install.cmd` — it asks for elevation once
(UAC) and creates a **junction** from
`C:\Program Files\Notepad++\plugins\NppMobileSync` to `build\bin64\Release`.
After that, every `cmake --build` output is already "deployed" — just restart
Notepad++.

Alternative: `tools\deploy.ps1` (admin prompt) copies the DLL into the same
plugin folder; use it for a standalone install not tied to the build dir.

Installed Notepad++ only loads plugins from `%ProgramFiles%\Notepad++\plugins`,
so the initial install needs elevation either way.
Restart Notepad++; menu appears under **Plugins → Mobile Sync**.

## Menu commands

| Command                    | What it does                                        |
|----------------------------|-----------------------------------------------------|
| Sync now                   | full two-way merge, status line in the status bar   |
| Send current file to phone | pushes the current file into `remote_dir`           |
| Auto-sync                  | toggle watch/poll/save-triggered syncing            |
| Open remote folder         | Explorer on `remote_dir`                            |
| Settings...                | opens the INI in Notepad++ (save = live reload)     |
| Sync panel                 | dockable status panel: last sync + conflict list     |

## Context-menu integration

**Editor right-click** — add to `%APPDATA%\Notepad++\contextMenu.xml` inside
`<ScintillaContextMenu>` (restart NPP to apply):

```xml
<Item PluginEntryName="Mobile Sync" PluginCommandItemName="Sync now"/>
<Item PluginEntryName="Mobile Sync" PluginCommandItemName="Send current file to phone" ItemNameAs="Send to phone"/>
```

**Explorer right-click → Send to** — drop a shortcut to
`tools\send-to-phone.bat` into `shell:sendto`
(`%APPDATA%\Microsoft\Windows\SendTo`) and it shows up as
"Send to phone" for any file selection (copies into `local_dir`,
per-user, no admin).

## Roadmap / ideas

- multiple `local_dir`/`remote_dir` pairs
- publish to the Notepad++ plugins list (nppPluginList)

## License

Plugin interface headers and DLL scaffolding derive from the official
Notepad++ plugin template — GPL-2.0 (see `license.txt`).
