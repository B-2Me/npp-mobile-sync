# Configuration

Settings live in
`%APPDATA%\Notepad++\plugins\config\NppMobileSync.ini`.
**Plugins → Mobile Sync → Settings…** opens it in the editor — **saving
reloads the plugin**, so changes take effect immediately.

## Reference

```ini
[sync]

; Folder on this PC whose contents get mirrored. Edit files under it.
local_dir=C:\Users\you\Documents\NppSync

; The folder your phone can reach — a Syncthing share, an SMB-shared
; folder, an iCloud Drive folder, a git working copy, ...
remote_dir=

; OR point at a WebDAV collection instead — wins over remote_dir when
; set. remote_pass is stored DPAPI-encrypted after save.
remote_url=             ; e.g. https://vps.example.com/nppsync/
remote_user=
remote_pass=

; 1 = sync on folder-change events and the poll timer
auto_sync=1

; 1 = sync right after you save a file inside local_dir
sync_on_save=1

; Fallback interval when a directory can't be watched
; (e.g. a share that isn't mounted yet). 0 disables polling.
poll_seconds=30

; Glob filters, comma/semicolon-separated, '*' and '?' wildcards,
; case-insensitive.
;   A pattern without '/' matches any path component:
;     exclude=*.tmp        -> x.tmp at any depth
;   A trailing '/' matches a whole directory:
;     exclude=build/       -> any directory named build
exclude=
; If non-empty, ONLY matching files sync:
;     include=*.md,*.txt
include=

; If remote_dir is a git working copy, commit changes after syncs.
; Requires git on PATH. Tip: add .stfolder/.stignore to that repo's
; .gitignore when remote_dir is a Syncthing folder.
git_auto_commit=0
git_push=0              ; also push after each auto-commit
git_commit_message=     ; empty = 'npp-mobile-sync auto-commit'
```

## Notes

- **`remote_dir` or `remote_url` is required** — with both empty the
  plugin idles and the status bar says so. Set `remote_url` to use a
  [WebDAV endpoint](/transports/webdav) instead of a local folder.
  Everything else has working defaults.
- **Deletions propagate both ways.** Keep `local_dir` scoped to files you
  actually want on the phone — don't point it at `Documents` as a whole.
- **The state file** (`NppMobileSync.state`, same folder as the INI) is
  the engine's memory of "what was synced". Delete it to force a full
  re-merge on next sync — conflicts will be preserved, not lost.
- **Log file**: `NppMobileSync.log` records every sync run, per-file
  action, and settings reload. First place to look when something's off.
