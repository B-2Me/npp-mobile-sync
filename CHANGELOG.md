# Changelog

## v1.0.2 — 2026-12-15

### Added
- **WebDAV transport** — `remote_url`/`remote_user`/`remote_pass` INI keys
  point the remote at any WebDAV collection (dufs, nginx-dav, Nextcloud)
  instead of a folder; wins over `remote_dir`. Basic auth; `remote_pass`
  is stored DPAPI-encrypted. A `.nppis_meta` sidecar manifest preserves
  PC mtimes across PUTs (WebDAV can't set Last-Modified on upload).
  Ships `tools/dufs/` (hardened localhost endpoint kit) and a
  `webdav_smoke` end-to-end test tool.
- **Syncthing recommended as the default transport** — fresh INIs, the
  unconfigured status hint, and the docs all steer there first (works
  remotely over the internet, not just LAN).
- **Donation links** — Buy Me a Coffee across `FUNDING.yml`, site
  nav/footer/home, and a README badge (GitHub Sponsors swap when org
  enrollment completes).
- Docs site: prerequisites (Notepad++ install), Updating section,
  release runbook, `transports/webdav.md`, transport matrix updates.

### Fixed
- WebDAV pull mtime round-trip — `ns`-since-1601 overflows `int64`; the
  manifest now tracks FILETIME ticks for disk writes, wrapped ns only
  for comparisons. Last-Modified queried as SYSTEMTIME.
- WPAD proxy discovery crashing inside `webio` — direct WinHTTP access
  (documented tradeoff: no corporate-proxy WebDAV).
- Infinite PROPFIND recursion.
- PROPFIND listings on servers returning absolute-URL `href`s.
- Scrubbed a stale project reference from the default-INI comment.

## v1.0.1 — 2026-12-14

### Fixed
- Dockable panel layout: `WS_CHILD` style (was `WS_POPUP|WS_CAPTION`),
  DPI-aware control sizing, top-down `WM_SIZE` flow, graceful
  narrow-width degradation.

### Added
- Activity list seeded from the log tail on startup; timestamps shown
  on row selection; double-click opens the referenced file in the
  editor (activity and conflict lists).
- Notepad++ install prerequisites in README + docs.

## v1.0.0 — 2026-12-13

First public release.

- Two-way merge between `local_dir` and `remote_dir`: watchers with
  1.5 s debounce + poll fallback, save-triggered sync, deletion
  propagation, last-writer-wins conflicts preserved under `.conflicts\`
- Glob include/exclude filters (`exclude=`, `include=` INI keys)
- Optional `git_auto_commit`/`git_push` for git-backed `remote_dir`
- Dockable sync panel (status, per-file activity, conflict list)
- Explorer *Send To → Send to phone*
- CI-built x64 / x86 / ARM64 release zips
