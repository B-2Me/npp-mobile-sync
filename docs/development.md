# Development

## Building locally

Requires MSVC (VS 2022/2026) + CMake ≥ 3.21:

```powershell
cmake -S . -B build -A x64          # or Win32 / ARM64
cmake --build build --config Release
# -> build\bin64\Release\NppMobileSync.dll
```

The CRT is statically linked — the DLL has no redist dependency.

## Deploying to your own Notepad++

`tools\install.cmd` (double-click, one UAC) creates a **junction**:

```text
C:\Program Files\Notepad++\plugins\NppMobileSync → build\bin64\Release
```

The plugin folder *is* your build output — every `cmake --build` is
deployed; just restart Notepad++. `tools\deploy.ps1` does a plain copy
instead for standalone installs.

::: tip The locked-DLL dance
NPP holds the loaded DLL open, so linking over it fails with LNK1104.
Workaround: `move build\bin64\Release\NppMobileSync.dll NppMobileSync.dll.loaded`
(Windows allows *renaming* a loaded DLL, not overwriting), rebuild, and
the `.loaded` leftover clears on the next NPP restart.
:::

## Layout

```text
src/
  NppMobileSync.cpp       plugin entry points (DllMain, setInfo, exports)
  PluginDefinition.{h,cpp} menu commands, NPP message handling, panel glue
  SyncPanel.{h,cpp}       dockable status/conflict dialog
  DockingFeature/         vendored docking-API header from the NPP template
  sync/
    SyncEngine            two-way merge core (state file, conflicts)
    SyncWorker            background thread: watches, poll, ops queue, git
    LocalFileStore        IFileStore impl for filesystem folders
    Settings              INI load/save/defaults
tools/
  install.cmd             junction installer (dev loop)
  deploy.ps1/.cmd         copy-based deploy
  package.ps1             release zip packager (Plugins Admin layout)
  send-to-phone.bat       Explorer Send To target
  setup-smb-share.ps1     share helper for the SMB transport
```

The engine is transport-agnostic by design — it talks to an
`IFileStore` interface (`src/sync/FileStore.h`), so a WebDAV/SFTP/etc.
backend slots in without touching merge logic.

## CI & releases

`.github/workflows/build.yml` builds x64/Win32/ARM64 on
`windows-latest` for every push/PR (compile validation + artifacts).
**Pushing a `v*` tag cuts the GitHub release** and attaches all three
per-arch zips — no locally-built binaries are published.

```powershell
git tag v1.0.1 && git push origin v1.0.1
```

`tools\package.ps1` produces the Plugins Admin zip layout
(`NppMobileSync\NppMobileSync.dll` at zip root) + SHA-256, used by CI
and usable locally.

## This site

VitePress, source in `docs/`, built + deployed to GitHub Pages by
`.github/workflows/deploy.yml` on every `docs/**` push to main.

```powershell
npm install        # once
npm run docs:dev   # live-preview at localhost:5173
npm run docs:build # output: docs/.vitepress/dist
```

Screenshots live in `docs/public/screenshots/` — pages reference them
as `/screenshots/<name>.png`.
