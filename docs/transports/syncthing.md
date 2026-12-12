# Syncthing

End-to-end encrypted, peer-to-peer, no server — the recommended
transport for most setups. Traffic goes device-to-device; nothing lives
on anyone's cloud.

## PC side

1. Install [Syncthing](https://syncthing.net/).
2. Share your `remote_dir` folder.
3. If you already run Syncthing for other things, run a *dedicated*
   instance instead of touching it:
   ```powershell
   syncthing.exe --home C:\path\to\NppSync-config
   ```
   and pin a non-default `listenAddresses` port (e.g. `tcp://0.0.0.0:22001`)
   so the two instances never contend for the discovery/listen ports.
4. Pair the phone by device ID (QR scan on both ends) and share the
   folder to it.

::: warning The classic gotcha
When pairing, make sure you're adding *your* PC instance's device ID —
if you have multiple Syncthing instances running, their IDs look alike.
A wrong ID pairs cleanly but never connects, and looks exactly like a
network problem. Double-check the ID in the instance's own GUI.
:::

## iPhone side

- **[Synctrain](https://synctrain.omar-polo.eu)** — free, open source.
  Recommended.
- **Möbius Sync** — $4.99 one-time, closed source, 20 MB free cap.

Files live under **Files → On My iPhone → Synctrain** (Synctrain is not
a File Provider). Edit in place with **Runestone** (free) or any editor
that opens Files locations.

Set the PC peer's address in Synctrain to `tcp://<pc-ip>:<port>` for a
direct LAN connection instead of relay hunting.

## The iOS suspension problem

iOS suspends Synctrain the moment it backgrounds — **all sockets die at
once**. Consequences:

- Edits made in Runestone write to Synctrain's container but **don't
  wake it** — they sit until Synctrain is opened (or iOS grants one of
  its rare background-refresh windows).
- Opening Synctrain does **not** rescan — it syncs what it knows.
  *Watch for changes* only catches changes made while it runs.

Mitigations, in order of effort:

1. **Shorten the folder rescan interval** — Synctrain → folder →
   Rescan interval → `60s`. Then opening Synctrain gets changes flowing
   within a minute.
2. **Manual rescan** — folder menu → rescan, when you want it *now*.
3. **Shortcuts automation** (the slick fix) — *Automation → when app
   "Runestone" is closed → Synctrain: rescan folder (+ "synchronize for
   a while")*. Every time you leave the editor, edits flush themselves.

::: tip The actual workflow
Edit in Runestone → open Synctrain briefly → done. The PC side picks it
up in seconds once Synctrain pushes it.
:::

<!-- TODO(screenshot): synctrain-rescan.png — Synctrain folder settings showing rescan interval -->

## Android side

**Syncthing-Fork** (F-Droid / Play — the official app was discontinued,
the fork is maintained) runs as a real background service: near-real-time
sync, no suspension problems, no rescan fiddling needed. Edit files
in-place with Markor or any editor.

## Latency expectations

| Hop | Typical |
|---|---|
| PC save → `remote_dir` | ~1.5 s (watch debounce) |
| `remote_dir` → phone | seconds *while the phone app is running* |
| Phone edit → PC | seconds after Synctrain wakes + rescans (iOS); near-instant (Android) |
| `remote_dir` → `local_dir` → NPP buffer | ~1.5 s |
