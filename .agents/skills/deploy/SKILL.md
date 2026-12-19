---
name: deploy
description: >
  Ship Kefir Hub to GitHub as a new release: Ukrainian + English changelog, git push,
  tag without a leading v, gh release with kefir-hub.nro (Switch 1) and
  hub-switch2.nro (Switch 2). Not nxlink, not
  a console send. Use when the user says деплой, deploy, GitHub release,
  залий на гітхаб, зроби реліз, or runs /deploy.
---

# Deploy (GitHub only)

Console nxlink is a different request. This skill never sends the NRO to the Switch.

Repo: `rashevskyv/kefir-hub`. Always `gh --repo rashevskyv/kefir-hub`.
Checkout: only `D:\git\dev\kefir-hub` (WSL `/mnt/d/git/dev/kefir-hub`, see `AGENTS.md`). No worktrees.
Branches: work is on `dev`; `master` holds only released code. The Prelude robot commits and releases on `master`
by itself and merges `master` back into `dev`. A deploy is: bring the robot's commits into `dev`, then move `master` to `dev`.
Version: `sphaira/CMakeLists.txt` `set(sphaira_VERSION …)` is the only source.
Tag and title: `0.14.X` and `Kefir Hub 0.14.X`. Never `v0.14.X` — old 563–565 clients cannot parse a leading `v`.

## Before shipping

1. Confirm `git rev-parse --show-toplevel` is `D:\git\dev\kefir-hub` and the branch is `dev`.
1b. `python tools/dev/merge_master.py`: takes the robot's Prelude releases from `origin/master` (version line and
    CHANGELOG top are resolved by the script; any other conflict stops it, merge by hand).
1c. `python tools/openpak/sync.py --check` must exit 0 (the Hub holds the newest OpenPak). Exit 3 = behind: run `python tools/openpak/sync.py`
    (no `--bump`), then commit it with the version bump and CHANGELOG line per `AGENTS.md`, so every release carries the newest OpenPak.
2. Working tree clean. If product work is unfinished, bump + docs + commit per `AGENTS.md` first.
3. `kForceUpdateForTest` in `sphaira/source/ui/menus/main_menu.cpp` must be `false`. If it is `true`, set it false, bump, docs, commit — do not ship a test hook.
4. Run `python3 tests/test_i18n_deployment_contract.py`; stop if any shipped language is missing or incomplete.
5. Last GitHub release: `gh release view --repo rashevskyv/kefir-hub` (or `gh release list`). Changelog covers **that tag → HEAD**, not only the last commit.

## Build the NROs (one per console)

Need both, matching this version:
- Switch 1: `build/ReleaseWithInstall/switch/kefir-hub/kefir-hub.nro` (preset `ReleaseWithInstall`)
- Switch 2: `build/Switch2/kefir-hub.nro` (preset `Switch2`, libounce), copied to `build/Switch2/hub-switch2.nro`

Build from `/home/xhr/dev/kefir-hub` (the build caches are configured from that mount) with DEVKITPRO set.
Quote the bash script so PowerShell does not expand `$(nproc)`:

```
wsl bash -lc 'export DEVKITPRO=/opt/devkitpro; cd /home/xhr/dev/kefir-hub && dkp build bash -c "for p in ReleaseWithInstall Switch2; do cmake --preset \$p && cmake --build --preset \$p --parallel \$(nproc) || exit 1; done && cp build/Switch2/kefir-hub.nro build/Switch2/hub-switch2.nro"'
```

Check that both files carry the version string `0.14.X`.

Asset names are a contract (`auto_update::SWITCH2_ASSET`, `tests/test_auto_update_asset.cpp`):
`kefir-hub.nro` is what every Switch 1 client (old and new) installs; a Switch 2 build installs only
`hub-switch2.nro` and offers no update for a release without it. Never rename either. Never give the
Switch 2 asset a name with "kefir" or "sphaira" in it: older Switch 1 clients would then rank it equal to theirs.

Do not `make nxlink`. Do not copy to `_kefir`.

## Changelog

Two languages, Ukrainian first, in one file. Write `build/release_notes_0.14.X.md` (build/ is local; do not commit it unless asked).
The Hub picks one part by its UI language (Ukrainian UI: the UKR part; any other: the ENG part), so keep these exact markers.
An old release with no markers shows whole to everybody.

Shape (`X` = the new patch version from `sphaira/CMakeLists.txt`, now 0.14.x):

```
#### **UKR**
# Kefir Hub 0.14.X

Update from 0.14.Y.

### Section
- User-facing bullets in Ukrainian. No commit hashes, no ticket ids.
____
#### **ENG**
# Kefir Hub 0.14.X

Update from 0.14.Y.

### Section
- The same bullets in English.
```

The Hub shows every release the user skipped (installed to offered version), each under its own version heading,
and About lists the newest releases. So write each release's notes for that release only; never repeat older notes.

Sections only for what actually changed (Tools, Games, Text editor, USB and MTP, Fixes, …). Collect from `git log <last-release-tag>..HEAD` and `walkthrough.md`.

## Publish

```
git push origin dev
git push origin dev:master
gh release create 0.14.X --repo rashevskyv/kefir-hub --title "Kefir Hub 0.14.X" --notes-file build/release_notes_0.14.X.md build/ReleaseWithInstall/switch/kefir-hub/kefir-hub.nro build/Switch2/hub-switch2.nro
```

`dev:master` must be a fast-forward (step 1b makes it one); if git refuses it, run step 1b again, never force. Attach both NROs so the asset names are `kefir-hub.nro` and `hub-switch2.nro`.

Verify: `gh release view 0.14.X --repo rashevskyv/kefir-hub` — tag, title, notes, both assets.

The Prelude robot (`prelude-sync.yml`) releases `kefir-hub.nro` only: Switch 2 Hubs skip those releases
until the next manual deploy brings `hub-switch2.nro`.

## Tell the user

Paste the release URL and the full changelog (UKR and ENG parts). Say the NRO is on GitHub, not on the Switch, unless they also asked for nxlink.
