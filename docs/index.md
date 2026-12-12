---
layout: home

hero:
  name: NppMobileSync
  text: Notepad++ ⇄ your phone
  tagline: Two-way folder sync for iPhone and Android — no accounts, no servers, no Apple Developer fee. Just a folder.
  actions:
    - theme: brand
      text: Get started
      link: /guide/getting-started
    - theme: alt
      text: Download v1.0.0
      link: https://github.com/B-2Me/npp-mobile-sync/releases/latest
    - theme: alt
      text: GitHub
      link: https://github.com/B-2Me/npp-mobile-sync

features:
  - title: Real two-way merge
    details: Watches both directories with a poll fallback. Size+mtime state tracking, and deletions propagate both ways.
  - title: Nothing silently lost
    details: Conflicts resolve last-writer-wins — the losing copy is preserved under .conflicts\ for review.
  - title: Dockable status panel
    details: Last-sync summary, per-file actions, and a live conflict list. Double-click a conflict to open it in the editor.
  - title: Glob filters
    details: INI-driven include/exclude wildcards — exclude *.tmp noise, or whitelist only what belongs on the phone.
  - title: Git auto-commit
    details: Point remote_dir at a git working copy and every sync becomes a commit — a real audit trail of phone-side edits.
  - title: Send To integration
    details: Right-click any file in Explorer → Send to → Send to phone. Per-user, zero admin.
---
