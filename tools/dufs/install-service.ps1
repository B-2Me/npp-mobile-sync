# Registers a per-user scheduled task "NppDav-dufs" that runs dufs at
# logon, fully hidden, with stdout/stderr appended to logs\dufs-service.log.
#
# Usage:
#   .\install-service.ps1            register only (starts at next logon)
#   .\install-service.ps1 -Start     register and start it now
#   .\install-service.ps1 -Uninstall remove the task
#
# Status/logs:
#   Get-ScheduledTask -TaskName NppDav-dufs
#   Get-Content logs\dufs-service.log -Tail 40 -Wait
#
# The task action is `conhost.exe --headless`: interactive-session tasks
# ignore -WindowStyle Hidden and pop a console window, and detached
# launches can die on CTRL_CLOSE_EVENT. A headless conhost hosts a real
# console invisibly: children attach to it, no window appears, and no
# close event can fire while the tree lives. (Same pattern as
# Kokoro-mynah's install-service.ps1.)

param([switch]$Start, [switch]$Uninstall)

$taskName = "NppDav-dufs"
$root = $PSScriptRoot

if ($Uninstall) {
    Unregister-ScheduledTask -TaskName $taskName -Confirm:$false -ErrorAction SilentlyContinue
    Write-Host "Removed scheduled task '$taskName'."
    exit 0
}

$yaml = Join-Path $root "dufs.yaml"
if (-not (Test-Path $yaml)) { Write-Error "missing $yaml - copy dufs.yaml.example and set a password"; exit 1 }

$logs = Join-Path $root "logs"
New-Item -ItemType Directory -Force $logs | Out-Null
$logFile = Join-Path $logs "dufs-service.log"
$runnerPs1 = Join-Path $root "run-service.ps1"
$dufs = Join-Path $root "..\dufs.exe"

# Generated launcher.
@"
Set-Location '$root'
& '$dufs' --config '$yaml' *> '$logFile'
"@ | Set-Content -Path $runnerPs1 -Encoding UTF8

$action = New-ScheduledTaskAction -Execute "conhost.exe" `
    -Argument "--headless powershell -NoProfile -ExecutionPolicy Bypass -File `"$runnerPs1`""
$trigger = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
$settings = New-ScheduledTaskSettingsSet -ExecutionTimeLimit 0 `
    -RestartCount 3 -RestartInterval (New-TimeSpan -Minutes 1) -StartWhenAvailable

Register-ScheduledTask -TaskName $taskName -Action $action -Trigger $trigger `
    -Settings $settings -Force | Out-Null
Write-Host "Registered '$taskName' (runs dufs hidden at logon)."

if ($Start) {
    Start-ScheduledTask -TaskName $taskName
    Write-Host "Started. Logs: $logFile"
} else {
    Write-Host "Start it now with: Start-ScheduledTask -TaskName $taskName"
}
