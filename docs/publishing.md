# Plugins Admin submission

Getting into **Plugins → Plugins Admin** means a PR to
[`notepad-plus-plus/nppPluginList`](https://github.com/notepad-plus-plus/nppPluginList) —
one JSON entry per architecture file. Ready-made entries with the
release zips' SHA-256 live in
[`tools/nppPluginList-entry.json`](https://github.com/B-2Me/npp-mobile-sync/blob/main/tools/nppPluginList-entry.json).

## Checklist

1. Public repo with a tagged release — ✅ `v1.0.0`, CI-built zips in
   `NppMobileSync\NppMobileSync.dll` layout
2. Fork `nppPluginList`
3. Splice each entry into `src/pl.x64.json`, `src/pl.x86.json`,
   `src/pl.arm64.json` — **alphabetical order by folder-name**
4. PR it. Their CI re-downloads the zips, verifies the SHA-256 `id`
   fields, and test-loads the DLL in a fresh Notepad++.

::: warning Hashes are per-build
PE files embed a build timestamp — every rebuild changes the zip's
SHA-256. Always hash the **CI-built** zip attached to the release,
never a local build.
:::

## Per-release refresh

When cutting a new version for the list:

```powershell
# after the tag's CI run publishes the release zips:
curl -sLO https://github.com/B-2Me/npp-mobile-sync/releases/download/vX.Y.Z/NppMobileSync.X.Y.Z.x64.zip
sha256sum NppMobileSync.X.Y.Z.x64.zip   # -> update "id" and "version" in the entry
```

Then PR a `version` bump + new `id` against the existing list entry.
