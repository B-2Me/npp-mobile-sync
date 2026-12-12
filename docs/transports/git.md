# Git

Use a git working copy as `remote_dir` and every file crossing the wire
gets version history — the phone effectively commits to your notes repo.

## PC side

```ini
remote_dir=C:\src\notes           ; a git working copy
git_auto_commit=1                  ; add -A + commit after syncs change the tree
git_push=0                         ; also push (needs credentials that work unattended)
git_commit_message=                ; empty = 'npp-mobile-sync auto-commit'
```

The commit check runs after every sync pass, unconditionally — so
changes written *by the phone's sync agent* (Syncthing delivering a
phone edit) get committed too, not just plugin-written files. History
becomes a real audit trail of what came off the phone and when.

## Phone side

- **iPhone**: Working Copy, iSH + git, or any git client pointed at the
  remote
- **Android**: Termux (`pkg install git`), MGit, or again Syncthing
  carrying the working copy itself

## Privacy note

A GitHub "private" repo is access-controlled, not encrypted — GitHub's
servers hold plaintext. For real privacy: self-hosted remote (Gitea on
your own box), git-crypt, or keep it local and let git be history-only.

## Tips

- Add `.stfolder`, `.stignore`, `.stversions` to the repo's `.gitignore`
  if the same folder is also a Syncthing share
- `git_push=0` (the default) is the safe choice — pushes fail offline
  and with missing credentials; commits never do
