# SMB share

The most private transport — traffic never leaves your LAN (or
tailnet). The iPhone connects directly to a share on the PC; Android
file managers browse SMB natively.

## PC side

```powershell
# admin PowerShell
tools\setup-smb-share.ps1
```

Creates `C:\NppSync` and shares it. Set `remote_dir=C:\NppSync`. (Or
share any existing folder yourself — the script is just a convenience.)

## iPhone side

1. **Files** → ⋯ menu → **Connect to Server** → `smb://YOUR-PC` (PC
   name or IP — over Tailscale, the tailnet IP works off-LAN).
2. Sign in with a Windows account.
3. The share appears in Files → browse into `NppSync`.
4. Edit with **Runestone** (free, opens in place via Files) or
   **FileBrowser** (paid — the best SMB client on iOS, built-in editor).

<!-- TODO(screenshot): ios-files-smb.png — Files app Connect to Server -->

## Android side

**Solid Explorer** or **Cx File Explorer** → LAN/SMB → add the share →
files open in place. Any editor can then edit them.

## Trade-offs

- ✅ Zero cloud, zero accounts, zero background-sync problems
- ❌ LAN/tailnet only — no sync away from home unless you run a tunnel
  (Tailscale/WireGuard makes it work anywhere)
- ❌ Offline edits on the phone don't queue — SMB needs the connection
  live to write
