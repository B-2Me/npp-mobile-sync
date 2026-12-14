---
layout: home

hero:
  name: NppMobileSync
  text: Notepad++ ⇄ your phone
  tagline: Two-way folder sync for iPhone and Android — no accounts, no servers, no Apple Developer fee. Just a folder.
  image:
    src: /logo.svg
    alt: NppMobileSync
  actions:
    - theme: brand
      text: Get started
      link: /guide/getting-started
    - theme: alt
      text: Download v1.0.1
      link: https://github.com/B-2Me/npp-mobile-sync/releases/latest
    - theme: alt
      text: GitHub
      link: https://github.com/B-2Me/npp-mobile-sync

features:
  - icon: { src: /icons/merge.svg, width: 32, height: 32, alt: '' }
    title: Real two-way merge
    details: Watches both directories with a poll fallback. Size+mtime state tracking, and deletions propagate both ways.
  - icon: { src: /icons/shield.svg, width: 32, height: 32, alt: '' }
    title: Nothing silently lost
    details: Conflicts resolve last-writer-wins — the losing copy is preserved under .conflicts\ for review.
  - icon: { src: /icons/panel.svg, width: 32, height: 32, alt: '' }
    title: Dockable status panel
    details: Last-sync summary, per-file actions, and a live conflict list. Double-click a conflict to open it in the editor.
  - icon: { src: /icons/filter.svg, width: 32, height: 32, alt: '' }
    title: Glob filters
    details: INI-driven include/exclude wildcards — exclude *.tmp noise, or whitelist only what belongs on the phone.
  - icon: { src: /icons/git.svg, width: 32, height: 32, alt: '' }
    title: Git auto-commit
    details: Point remote_dir at a git working copy and every sync becomes a commit — a real audit trail of phone-side edits.
  - icon: { src: /icons/send.svg, width: 32, height: 32, alt: '' }
    title: Send To integration
    details: Right-click any file in Explorer → Send to → Send to phone. Per-user, zero admin.
---

## Support the project

NppMobileSync is free and open source (GPL-2.0). If it saves you time,
you can [sponsor the project on GitHub](https://github.com/sponsors/B-2Me)
— it helps keep the releases coming.
