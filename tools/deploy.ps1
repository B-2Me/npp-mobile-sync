# Deploys NppMobileSync.dll into Notepad++'s plugin folder.
# Needs elevation for installed NPP (Program Files). Prefer tools\install.cmd
# instead: it junctions the plugin dir to the build output, so future
# rebuilds deploy automatically without elevation.
param(
    [string]$DllPath = "$PSScriptRoot\..\build\bin64\Release\NppMobileSync.dll",
    [string]$NppDir  = "$env:ProgramFiles\Notepad++"
)

$dll = Resolve-Path $DllPath -ErrorAction SilentlyContinue
if (-not $dll) {
    Write-Error "DLL not found at $DllPath - build Release first (see README)."
    exit 1
}

$destDir = Join-Path $NppDir "plugins\NppMobileSync"
New-Item -ItemType Directory -Force $destDir | Out-Null
Copy-Item $dll (Join-Path $destDir "NppMobileSync.dll") -Force

Write-Host "Deployed NppMobileSync.dll -> $destDir"
Write-Host "Restart Notepad++, then configure via Plugins > Mobile Sync > Settings..."
