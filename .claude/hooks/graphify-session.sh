#!/usr/bin/env bash
# Historical filename: the session now refreshes SpannerCG.
if [ -n "${WSL_DISTRO_NAME:-}" ]; then
  bash /mnt/c/Users/Administrator/.codex/spannercg/sync.sh /mnt/d/git/dev/kefir-hub
else
  # Git Bash rewrites /mnt/... into C:/Program Files/Git/mnt/... without this.
  MSYS_NO_PATHCONV=1 wsl.exe bash /mnt/c/Users/Administrator/.codex/spannercg/sync.sh /mnt/d/git/dev/kefir-hub
fi
status=$?
if [ "$status" -eq 0 ]; then echo 'SpannerCG: synced'; else echo 'SpannerCG: sync failed'; fi
exit 0
