# Troubleshooting

## The plugin doesn't appear in the Plugins menu

- Check `%APPDATA%\Notepad++\plugins\config\NppMobileSync.log` — if it
  doesn't exist, the DLL never loaded
- Installed Notepad++ only loads plugins from
  `C:\Program Files\Notepad++\plugins\<Name>\<Name>.dll` — the folder
  name must match the DLL name exactly
- Architecture mismatch: x64 Notepad++ needs the x64 zip (check NPP's
  **? → Debug Info**)

## Syncs aren't happening

- Log file first: `NppMobileSync.log` shows every sync run and its result
- `remote_dir` empty → plugin idles; set it via **Settings…** and save
- **Auto-sync** menu item must be checked
- A folder that didn't exist at startup falls back to the
  `poll_seconds` interval — the watcher recovers on the next poll

## Phone edits take a long time to arrive (iOS)

That's Synctrain/iOS, not the plugin: iOS suspends backgrounded apps, so
edits sit in Synctrain's container until it's foregrounded or granted a
background window. Fixes: open Synctrain after editing, shorten the
folder's rescan interval (60 s), or a Shortcuts automation —
*Runestone closed → rescan folder*. Details:
[Syncthing transport](/transports/syncthing#the-ios-suspension-problem).

## Nothing merges despite both sides having files

- Check `exclude`/`include` — an `include` whitelist blocks everything
  not matching
- `NppMobileSync.state` is the merge memory; delete it (with the plugin
  stopped / Auto-sync off) to force a full re-evaluation

## Build fails with LNK1104 (can't open the DLL)

Notepad++ has the DLL loaded — Windows won't overwrite a mapped file.
Rename it first (`move NppMobileSync.dll NppMobileSync.dll.loaded`),
rebuild, restart NPP. See [Development](/development#building-locally).

## Two plugin folders in Program Files after the rename

`install.cmd` removes the legacy `NppIphoneSync` junction automatically
on its next run (it needs its one-time elevation for that).
