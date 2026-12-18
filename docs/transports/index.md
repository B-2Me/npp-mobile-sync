# Transports

`remote_dir` is just a folder. Whatever syncs it to your phone is your
choice — the plugin treats them all identically.

::: tip Recommended: Syncthing
If you don't have a preference, pick **[Syncthing](/transports/syncthing)** —
it's the only option that works **remotely over the internet**, not just
on your LAN, while staying account-free and end-to-end encrypted.
:::

| Transport | iPhone | Android | Cloud-free | Works off-LAN | Friction |
|---|---|---|---|---|---|
| **[Syncthing](/transports/syncthing)** ⭐ | Synctrain / Möbius Sync | Syncthing-Fork | ✅ | ✅ | Medium |
| **[SMB share](/transports/smb)** | Files → Connect to Server | Solid Explorer / Cx | ✅ | via tailnet | Low |
| **[iCloud Drive](/transports/icloud)** | Built in | — | ❌ (E2E w/ ADP) | ✅ | Lowest on iOS |
| **[Git](/transports/git)** | Working Copy etc. | Termux / MGit | self-hosted | ✅ | Medium |
| **[WebDAV](/transports/webdav)** | FileBrowser / FE / Documents | FolderSync / Solid Explorer | self-hosted | ✅ | Medium |
| Cloud folders | OneDrive/Dropbox apps | FolderSync / Autosync | ❌ | ✅ | Low |

## The one rule

Whatever you pick: **edit files inside `local_dir` on the PC, and inside
the synced tree on the phone.** Editing a copy outside the sync roots
doesn't propagate — *Send current file to phone* exists for one-off
pushes.

## iOS vs Android

The big platform difference is runtime, not features:

- **Android** sync apps run as real background services — near-real-time
  sync, nothing to manage.
- **iOS** suspends backgrounded apps aggressively. Synctrain only syncs
  while running (or in rare background-refresh windows), so edits wait
  until it's opened. Mitigations on the
  [Syncthing page](/transports/syncthing#the-ios-suspension-problem).
