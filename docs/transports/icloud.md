# iCloud Drive

The lowest-friction iPhone transport — no third-party sync app on the
phone at all.

## Setup

1. Install **iCloud for Windows**, sign in, enable iCloud Drive.
2. Set `remote_dir=%USERPROFILE%\iCloudDrive\NppSync`.
3. On iPhone, files appear in **Files → iCloud Drive → NppSync** —
   edit with Runestone, Pretext, iA Writer, etc.

<!-- TODO(screenshot): icloud-files.png — Files app showing iCloud Drive/NppSync folder -->

## Privacy note

Enable **Advanced Data Protection** (Settings → iCloud → ADP): iCloud
Drive then syncs end-to-end encrypted — materially better than a
"private" repo on someone else's server, since even the provider can't
read contents.

## Trade-offs

- ✅ Nothing to install or manage on the phone
- ✅ Works anywhere, syncs in background properly (it's the OS's own drive)
- ❌ Apple-only — no Android story
- ❌ iCloud for Windows can be slow to notice remote changes; the
  plugin's `poll_seconds` interval covers the gap
- ❌ A folder `remote_dir` inside iCloud Drive can't be watched as
  reliably as a local path — the poll fallback handles it
