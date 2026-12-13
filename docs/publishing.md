# Plugins Admin submission

Getting into **Plugins → Plugins Admin** means a PR to
[`notepad-plus-plus/nppPluginList`](https://github.com/notepad-plus-plus/nppPluginList) —
one JSON entry per architecture file. Ready-made entries with the
release zips' SHA-256 live in
[`tools/nppPluginList-entry.json`](https://github.com/B-2Me/npp-mobile-sync/blob/main/tools/nppPluginList-entry.json).

## Checklist

1. Public repo with a tagged release — ✅ `v1.0.1`, CI-built zips in
   `NppMobileSync\NppMobileSync.dll` layout
2. Fork `nppPluginList`
3. Splice each entry into `src/pl.x64.json`, `src/pl.x86.json`,
   `src/pl.arm64.json` — **alphabetical order by folder-name**
4. PR it. Their CI re-downloads the zips, verifies the SHA-256 `id`
   fields, and test-loads the DLL in a fresh Notepad++.


## How updates reach users

Notepad++ has **no auto-update for plugins** — everything is manual
on the user's side:

1. You cut a release and PR the new `version` + `id` into the plugin
   list (same three files, updating the existing entry)
2. The updated list reaches users' Notepad++ on its refresh cadence
3. Users see **Mobile Sync** in *Plugins → Plugins Admin → Updates*
   and click Update

Plugins can't self-update either — the DLL is file-locked while
Notepad++ is running, so the supported channel is always the plugin
list (or a manual zip re-install).

## Release runbook

`src/version.h` is the single version source — `package.ps1` reads
`ProductVersion` off the built DLL, so zip names and the version
resource always agree. Bump it **before** tagging:

```powershell
# 1. bump NPPSYNC_VER_* / NPPSYNC_VER_STR in src/version.h
# 2. bump the version strings in docs (config.mts nav, index.md
#    download button, getting-started.md zip name)
git commit -am "Bump to vX.Y.Z"
git tag vX.Y.Z && git push origin vX.Y.Z      # CI builds all 3 archs + cuts the release
```

::: warning Tag after the bump, not before
A tag pushed before the version bump produces zips named for the
*previous* version — the release then has to be deleted and re-cut.
:::

## Per-release hash refresh

PE files embed a build timestamp — every rebuild changes the zip's
SHA-256. Always hash the **CI-built** zip attached to the release,
never a local build:

```powershell
# after the tag's CI run publishes the release zips:
curl -sLO https://github.com/B-2Me/npp-mobile-sync/releases/download/vX.Y.Z/NppMobileSync.X.Y.Z.x64.zip
sha256sum NppMobileSync.X.Y.Z.x64.zip   # -> update "id" and "version" in the entry
```

Then PR a `version` bump + new `id` against the existing list entry —
that PR is what makes the update show up in users' Updates tab.
