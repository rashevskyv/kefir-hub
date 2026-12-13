# OpenPak in Kefir Hub

[OpenPak](https://openpak.org/) replaces the Nintendo online services for supported games. Kefir Hub does the job of
the OpenPak Switch Patcher app (github.com/openpak/switch-patcher, AGPL-3.0) without its own Atmosphere package.

## What the Hub writes
Only while OpenPak is on for the current mode, and only after the user switched it on once:
- hosts block `# >>> openpak >>>` … `# <<< openpak <<<` in `emummc.txt` (emuMMC) or `sysmmc.txt` (Semi-stock);
  other lines for the same names get `#openpak-off# `;
- `openpak_*` folders in `exefs_patches` and `nro_patches`, the browser CA bundles in `contents/0100000000000803`;
- `blank_prodinfo_emummc=0` (or `…_sysmmc=0`), `enable_dns_mitm=u8!0x1`.

| Source | File |
|---|---|
| Domain list and server address | openpak.org `/api/v1/network/ceiling` (Ed25519 signed) and `/profile?platform=switch`; saved in `/config/kefir/openpak/` |
| Patch files and CA | `assets/romfs/openpak/sd`, copied from a patcher release by `tools/openpak/sync.py` |
| Rules (host tests) | `openpak_{hosts,rules,plan,patches,accounts}.hpp` |
| Card and network | `openpak_apply.cpp`, `openpak_refresh.cpp` |

## Release watcher
`.github/workflows/openpak-sync.yml` runs `sync.py`, host tests and a build, then releases. Its `schedule` is
commented out: it runs from `master`, so switch it on only after OpenPak is released and checked on a console.
`sync.py` stops (exit 2) when the CA, the license or the ceiling key changes, or a file lies outside the patch folders.

## Not ported
| Part of the patcher | Why |
|---|---|
| `openpak-fetchd` sysmodule | needs their loader |
| system certificate store (`contents/0100000000000800`), `bsd_mitm` IP redirect | need their Atmosphere patches |
| save data cloud, eShop | outside this change |
| online player count badge | OpenPak has no public API for it |

## Open: Kefir dns_mitm patch 0010
On the emuMMC, patch 0010 (Kefirosphere) answers every unmatched `*nintendo*` name with 127.0.0.1. The NAT check
names (`nncs1-%`, `nncs2-%`) must not be answered, so peer-to-peer matches will probably fail there until the patch
skips them when the hosts file has the OpenPak block. Not tested on a console.

## Console checks
1. emuMMC: switch on, restart, sign a profile in (QR + six-digit code on openpak.org).
2. One supported game online; one peer-to-peer match (see patch 0010).
3. Switch off: hosts file as before, no `openpak_*` folder, no CA bundle left.
4. Semi-stock: nothing of OpenPak live unless its sysNAND option is on.

## Nextendo
It shut down. The Hub only removes what it left (`nextendo_cleanup.cpp`, asked at every start).
