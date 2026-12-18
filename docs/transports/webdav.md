# WebDAV

`remote_url` points the plugin at a WebDAV collection instead of a local
folder — useful when the "remote" is a server you own (a VPS, a NAS, a
self-hosted endpoint) rather than something the phone mounts directly.

```ini
remote_url=https://vps.example.com/nppsync/
remote_user=you          ; optional — basic auth
remote_pass=hunter2      ; stored DPAPI-encrypted after save
```

`remote_url` **wins over `remote_dir`** when both are set — set both only
on purpose. When `remote_dir` is empty the folder watchers can't see the
remote anyway, so syncs run on the `poll_seconds` timer (30 s default).

## Why this exists

- **iOS without a cloud account** — any WebDAV-capable files app can
  reach the endpoint (FileBrowser, FE File Explorer, Documents by
  Readdle)
- **One endpoint, many clients** — the same collection can be the phone's
  drive *and* a second PC's `remote_dir`-equivalent
- **Self-hosted** — a `dufs`/`nginx-dav`/Nextcloud collection on your own
  hardware or a cheap VPS; pair with a tunnel or reverse proxy for
  off-LAN access

## Server notes

- **dufs** — single-binary DAV server, easiest endpoint. The repo ships a
  hardened localhost kit under `tools/dufs/` (`dufs.yaml.example` +
  `install-service.ps1`, runs at logon on `127.0.0.1:5599`)
- **Authentication** — HTTP basic auth only, so use HTTPS when the
  endpoint isn't localhost (plain HTTP sends credentials in clear)
- **The `.nppis_meta` file** — a small manifest in the collection root
  that preserves PC mtimes across PUTs (WebDAV can't set Last-Modified
  on upload). It's hidden from sync; don't delete it
- The client talks **direct** — no system proxy. localhost/LAN/VPS
  endpoints are the intended targets; a corporate proxy in the path
  isn't supported

## Phone side

The phone doesn't need to know anything about WebDAV — it just edits
files inside whatever synced/mounted view of the collection you give it.
On iOS, FileBrowser and FE File Explorer mount WebDAV natively; on
Android, FolderSync and Solid Explorer both speak it. Syncthing-style
"run an app, pick a folder" flows work identically once the files land
in a folder the phone's sync app can see.
