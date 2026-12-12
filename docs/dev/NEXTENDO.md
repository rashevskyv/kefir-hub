# Nextendo: paused since v0.14.574

Nextendo Network shut down. The code, tests and data stay in the repo; the Hub is built without the feature.

With `KEFIR_NEXTENDO=OFF` (the default):
- no Nextendo page, launch-dialog button, game badge or network request;
- at every start the Hub looks for Nextendo on the SD card (hosts file or lines, patches, certificates) and asks to
  remove it (v0.14.588, `OfferCleanup`); the user's own hosts file comes back. The on/off choice stays in the Hub config;
- the browser check is answered by Kefir's nim patch (`docs/dev/NIM-BROWSER-PATCH.md`), not by a hosts line; the Hub
  removes the old `bvc-hac-lp1` line (dead Nextendo server or GitHub Pages `kBrowserCheckIp`) at every start (v0.14.610);
- `romfs/nextendo/sd` (patch files) is not packed into the NRO.

## Bring it back
1. `sphaira/CMakeLists.txt`: `option(KEFIR_NEXTENDO "Nextendo online in the Hub" ON)`.
2. `.github/workflows/prelude-sync.yml`: uncomment `schedule` (it runs from `master`). The workflow is also disabled
   on GitHub (2026-12-10): `gh workflow enable prelude-sync --repo rashevskyv/kefir-hub`.
3. Run `python tools/nextendo/sync.py` (new server addresses and patches), then build.
4. User docs: revert the Nextendo parts of the v0.14.574 commit under `docs/site/`.
   Guide site (`switch-hub`, branch `kefir-hub`): revert commit `1a8cfd87`.
