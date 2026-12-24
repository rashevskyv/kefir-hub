# OpenPak in Kefir Hub

[OpenPak](https://openpak.org/) replaces the Nintendo online services for supported games. Kefir Hub does the job of
the OpenPak Switch Patcher app (github.com/openpak/switch-patcher, AGPL-3.0) without its own Atmosphere package.

## What the Hub writes
Only while OpenPak is on for the current mode, and only after the user switched it on once:
- hosts block `# >>> openpak >>>` … `# <<< openpak <<<` in `emummc.txt` (emuMMC) or `sysmmc.txt` (Semi-stock);
  other lines for the same names get `#openpak-off# `;
- `openpak_*` folders in `exefs_patches` and `nro_patches`, the browser CA bundles in `contents/0100000000000803`;
- `contents/0100000000000800/romfs/ssl_TrustedCerts.bdf` (Kefir `kMinKefir` or newer): the certificate store of this
  console with the OpenPak CA in slot 1033, and `kefir_openpak.txt` next to `romfs/` = the firmware it was made for;
- `blank_prodinfo_emummc=0` (or `…_sysmmc=0`), `enable_dns_mitm=u8!0x1`.

| Source | File |
|---|---|
| Domain list and server address | openpak.org `/api/v1/network/ceiling` (Ed25519 signed) and `/profile?platform=switch`; saved in `/config/kefir/openpak/` |
| Patch files and CA | `assets/romfs/openpak/sd`, copied from a patcher release by `tools/openpak/sync.py` |
| Rules (host tests) | `openpak_{hosts,rules,plan,patches,accounts}.hpp` |
| Card and network | `openpak_apply.cpp`, `openpak_refresh.cpp` |

## Certificate store
NPLN games (Splatoon 3 and other new ones, error 2321-4992) trust only the system store. The Hub reads the original with
`romfsMountFromDataArchive`, so no Nintendo data is shipped. Rules: `openpak_certs.hpp`.
- A live card file hides the original from the Hub too, until a restart. A stale file (other firmware) is removed at
  one Hub start and written at the next one after a restart. The firmware update of the Hub deletes it itself.
- A file without the OpenPak CA belongs to another mod: never touched, the check names it.
- ams_mitm keeps `romfs_metadata.bin` of a live store open: deleting it is best effort, and Semi-stock moves the two
  files, not the folder. The Semi-stock package outside the Hub does not move them; Reconcile removes the store at the
  next Hub start in Semi-stock.

## Kefir version gate
`kMinKefir` (946): the first Kefir with Kefirosphere core 0044 (ssl reads the card) and 0045 (dns_mitm answers the NAT
names). From it on the hosts block holds the rules as openpak.org gives them; before it `*.nintendo.net` is split and
the NAT names are left out. A Kefir 946 without these two patches would break the NAT check: change the constant then.

## Check OpenPak
`openpak_check.{hpp,cpp}`, page `settings_openpak_check.cpp`. It runs Reconcile, then reads slot 1033 from the running
ssl service, resolves three names and probes UDP 10025/10125 on both servers of the profile. A log line
`[openpak] check:` holds every result.

## Minimum firmware
22.5.0 (`kMinFirmware`). The ssl patches also match older firmware, but the server serves only the newer sign-in API
(`/v8` dauth, `/v5` aauth): linking on 18.x ended in 2124-4798. OpenPak Switch Patcher needs 23.0.0 since v0.6.0: its
own Atmosphere package no longer targets 22.5.0. The release still carries the 22.5.0 patches, so the Hub keeps it.

## Network profile
`version` in `/profile` is a counter of content changes that starts again at 1 when their server restarts
(openpak/website `internal/netprofile/netprofile.go`), not a format number. The Hub does not look at it. Up to
v0.14.763 it accepted only 1 and refused every profile from the first change on; the patcher v0.6.0 still does.

## Release watcher
`.github/workflows/openpak-sync.yml` runs `sync.py`, host tests and a build, then releases. Its `schedule` is on since
2026-12-18 and runs from `master`. It sees new patcher releases only, not changes of the server.
`sync.py` stops (exit 2) when the CA, the license or the ceiling key changes, or a file lies outside the patch folders.

## Not ported
| Part of the patcher | Why |
|---|---|
| `openpak-fetchd` sysmodule | needs their loader |
| `bsd_mitm` IP redirect, ssl client certificate | need their Atmosphere patches |
| save data cloud, eShop | outside this change |
| online player count badge | OpenPak has no public API for it |

## Kefir dns_mitm patch 0010
Kefirosphere `8bfef0794`: with the OpenPak block the fallback that answers `*nintendo*` with 127.0.0.1 leaves the NAT
check names (`nncs1-*`, `nncs2-*`) alone, and it is on for the sysMMC too. A console needs a `package3` built with it.
Not tested on a console.

## Console checks
1. emuMMC: switch on, restart, sign a profile in (QR + six-digit code on openpak.org).
2. One supported game online; one peer-to-peer match (needs patch 0010).
3. Switch off: hosts file as before, no `openpak_*` folder, no CA bundle left.
4. Semi-stock: nothing of OpenPak live unless its sysNAND option is on.
5. Kefir with core 0044/0045: the console boots with the store on the card; Check OpenPak is green; Splatoon 3 signs in.
6. Kefir 945: no store on the card, split hosts rules, the check shows only the Kefir row red.

## Nextendo
It shut down. The Hub only removes what it left (`nextendo_cleanup.cpp`, asked at every start).
