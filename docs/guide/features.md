# Features

## Sync engine

Two-way merge between `local_dir` and `remote_dir`:

- **Directory watchers** on both ends (`ReadDirectoryChangesW`, 1.5 s
  debounce) — edits in NPP and changes arriving from the phone both
  trigger a merge near-instantly
- **Poll fallback** (`poll_seconds`) covers folders that can't be
  watched — offline shares, late-mounting drives
- **Change detection** compares size+mtime against last-sync state
  (4 s tolerance for FAT/SMB timestamp granularity); when both sides
  changed, a content check decides same-vs-conflict
- **Deletions propagate** in both directions
- **Conflicts** resolve last-writer-wins; the losing version lands in
  `local_dir\.conflicts\` — nothing is silently discarded
- Syncthing internals (`.stfolder`, `.stignore`, `.stversions`,
  `.syncthing.*`) are never synced

## Sync panel

**Plugins → Mobile Sync → Sync panel** docks a status view (right side
by default):

- summary of the last sync (sent / received / deleted / conflicts)
- the per-file action list from the last run
- a live **conflict list** — double-click to open the preserved copy
- **Sync now** and **Open folder** buttons

<!-- TODO(screenshot): panel-docked.png — panel docked right, conflict list populated -->

## Menu commands

| Command | What it does |
|---|---|
| Sync now | Full two-way merge; result in the status bar |
| Send current file to phone | Pushes the current file into the sync tree |
| Auto-sync | Toggles watch/poll/save-triggered syncing |
| Open remote folder | Explorer on `remote_dir` |
| Settings… | Opens the INI (saving live-reloads) |
| Sync panel | Shows/hides the docked panel |

## Explorer integration

`tools\send-to-phone.bat` copies any selection into `local_dir`. Put a
shortcut to it in `shell:sendto` and it appears as
**Send to → Send to phone** — per-user, no admin.

NPP's editor context menu can host the commands too — see
`contextMenu.xml` entries in the repo README.

<!-- TODO(screenshot): sendto-menu.png — Explorer Send To menu with the phone icon -->

## Git-backed remote

With `git_auto_commit=1` and `remote_dir` pointing into a git working
copy, every sync that changes the tree produces a commit — including
changes Syncthing wrote from the phone. `git_push=1` pushes too. See
[Git transport](/transports/git).
