# nim browser patch (web applet check)

Before the web applet opens, system module `nim` (program id `0100000000000025`) runs `nn.nim.SafeSystemVersionTask`.
It sends `GET https://bvc-hac-lp1.cdn.nintendo.net/<major>-<minor>-<micro>`:

| Answer | Result |
|--------|--------|
| 404 | the browser opens |
| 200 | "update the system" |
| no answer (DNS goes to 127.0.0.1 on emuMMC) | 2137-0510, "This function is unavailable" |

The Nextendo server used to answer 404. It is gone, so the browser failed on emuMMC.

## Preferred way: nim mitm in Atmosphère (no offsets)

Kefirosphere patch `0042` (`D:\git\dev\Kefirosphere\patches\core\0042-KEFIR-ams_mitm-nim-mitm-makes-the-safe-system-versio.patch`)
adds the `ams_mitm` module `nim_mitm`. It mitm-s `nim` for `ns` and the web applets and answers command 142
(`RequestCheckSafeSystemVersion`, 17.0.0+) with a finished async task: a signaled event and `Get()` = success.
Other `nim` commands are forwarded. It needs nothing per firmware. Compiled with `ams_mitm` in WSL; **not tested on a console**.
The IPS patch below stays as a fallback while the mitm is not proven; then turn `NimPatch` off in `build_config.json`.

## The IPS patch

An IPS patch for `nim`: the first two instructions of the task become `mov w0, wzr; ret`. The check always succeeds,
with no network, no hosts line and no `ssl` patch. File name = build id of the `nim` NSO,
folder `atmosphere/exefs_patches/nim_browser_check/<BUILD ID>.ips` (21 bytes).

`tools/nim/browser_patch.py` finds the task by code, not by offset:
the URL builder is the only function that writes `https://` and `bvc-hac-` with immediates;
its only caller is the task; the task must also hold the 2137-0510 result (`0x3FC89`).
If one of these does not match, it raises instead of guessing.
Verified by hand on 23.0.1 and 23.6.0: task at `0x1411a0` in the NSO image (IPS offset `0x1412a0`).

## Kefir build

`D:\git\dev\Kefirosphere\build.py` runs the component `NimPatch` (on by default, `NimPatch` in `build_config.json`
turns it off) after the logo patcher. It writes `D:\git\dev\_kefir\kefir\atmosphere\exefs_patches\nim_browser_check\`
for every firmware from 17.0.0 that the store has, so a new firmware gets its patch with the next build.
Keys: `KEFIR_PROD_KEYS`, `~/.switch/prod.keys`, `E:/Switch/prod.keys` (merged; the newest generation is needed).
A firmware that fails is reported in the log; the build goes on and the older files stay.
The download cache is `D:\git\dev\Kefirosphere\scratch\nim_cache` (about 40 MB, kept between builds).

By hand:

```
python tools/nim/make_browser_patch.py --keys <prod.keys> --out <folder> --cache <cache> --since 17.0.0
```

Firmware 12.x–16.x is not covered (the code of `nim` is different there).
It downloads the small cnmt NCAs and the `nim` NCA from `kefircfw/nx-firmware`, decrypts them with your own
`prod.keys` and writes `<build id>.ips`. Keys are only read.

Test: `tests/test_nim_browser_patch_contract.py` (synthetic image, no firmware).
