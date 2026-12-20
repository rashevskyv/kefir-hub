#!/usr/bin/env bash
# SessionStart hook: take the robot's releases (OpenPak sync) from origin/master into dev, but only when it is safe:
# branch dev and a clean tree (TegraExplorer.bin changes in the background and does not count). Never blocks the session.
cd "${CLAUDE_PROJECT_DIR:-$(dirname "$0")/../..}" || exit 0
[ "$(git branch --show-current 2>/dev/null)" = dev ] || { echo "Master sync: not on dev, skipped"; exit 0; }
[ -z "$(git status --porcelain | grep -v 'assets/romfs/tegra/TegraExplorer.bin')" ] || {
  python tools/dev/merge_master.py --check 2>&1 | sed 's/^/Master sync (tree not clean, not merged): /'; exit 0; }
python tools/dev/merge_master.py 2>&1 | sed 's/^/Master sync: /'
exit 0
