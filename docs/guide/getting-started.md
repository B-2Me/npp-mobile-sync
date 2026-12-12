# Getting started

NppMobileSync mirrors a folder you edit in Notepad++ (`local_dir`) with a
second folder your phone can reach (`remote_dir`). The plugin itself never
touches the network — the transport is whatever syncs `remote_dir` for you.

```text
Notepad++  ⇄  local_dir   ⇄  [SyncEngine]  ⇄  remote_dir  ⇄  phone
             (edit here)      two-way merge   (folder the    (Syncthing, SMB,
                                             phone can see)  iCloud, ...)
```

## 1. Install the plugin

Download `NppMobileSync.1.0.0.<arch>.zip` from
[releases](https://github.com/B-2Me/npp-mobile-sync/releases/latest)
(x64, x86, or ARM64 — all CI-built) and unzip it into:

```text
C:\Program Files\Notepad++\plugins\
```

so you end up with `plugins\NppMobileSync\NppMobileSync.dll`. Restart
Notepad++ — **Plugins → Mobile Sync** should appear.

::: tip Verify it loaded
`%APPDATA%\Notepad++\plugins\config\NppMobileSync.log` gets a
`plugin ready` line on every successful load. No log file = the DLL
didn't load (wrong architecture is the usual cause).
:::

<!-- TODO(screenshot): plugins-menu.png — Plugins menu showing Mobile Sync submenu -->

## 2. Point it at your folders

**Plugins → Mobile Sync → Settings…** opens the INI inside Notepad++:

```ini
[sync]
local_dir=C:\Users\you\Documents\NppSync   ; where you edit
remote_dir=C:\NppSync                       ; folder the phone can reach
```

**Saving the INI live-reloads the plugin** — no restart needed. On the
first sync everything in `remote_dir` is pulled into `local_dir`, and the
watcher/poller starts.

## 3. Choose the transport

`remote_dir` is just a folder. Pick whatever carries it to your phone —
the [transports](/transports/) section has per-platform walkthroughs:

- **[Syncthing](/transports/syncthing)** — E2E encrypted, works over the
  internet, best for most people (iPhone: Synctrain; Android: Syncthing-Fork)
- **[SMB share](/transports/smb)** — most private, LAN/tailnet only
- **[iCloud Drive](/transports/icloud)** — least friction on iPhone
- **[Git](/transports/git)** — version history on the wire

## 4. Daily use

Edit and save files inside `local_dir` — they sync automatically
(`sync_on_save=1`, plus directory watchers). To push an unrelated file,
use **Send current file to phone** or the Explorer
*Send to → Send to phone* entry. The **Sync panel** menu command opens a
docked view of everything the engine is doing.
