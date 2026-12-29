# plan.md — work queue

## Поточний delivery: v0.14.603
Попередній: v0.14.602

Source: `docs/dev/AUDIT-2026-10-01.md` (findings F1–F10). Baseline v0.13.922, commit `0c80cdd4`.
Rules: `AGENTS.md`. One task ≈ one session ≈ one commit. Do tasks in order inside a phase; phases in order.
Each task has **Do**, **Done when** (verifiable), **Verify** (command). Tick `[x]` when done; write nothing else here.
`[USER]` tasks are for the human (hardware). Build checkpoint (`test-build` skill) closes every phase.

---

## Phase 0 — Context diet and repo hygiene (no product code, no version bump)

- [x] 0.0 Audit report, new `AGENTS.md`, `CLAUDE.md`, this plan. Old `plan/task/walkthrough/audit.md` moved
      to `docs/dev/history/` (staged as renames). *(done by the audit session; commit it with 0.1)*
- [x] 0.1 **CHANGELOG from history.** *(accepted by senior: 638 versions → one line each; only `head -20` is read per session, so size is fine)* Create `docs/dev/CHANGELOG.md`. For every version in
      `git log --oneline | grep -oE 'v0\.13\.[0-9]+' | sort -uV` (and v0.13.871–922 described in
      `docs/dev/history/walkthrough.md`) write one entry: `## v0.13.X — <title>` + ≤2 lines (what shipped;
      verification state: host tests / nro / switch). Newest first. Then `git rm -r docs/dev/history`.
      **Done when:** every version number from git log appears exactly once; file ≤ 150 lines; history/ deleted.
      **Verify:** `for v in $(git log --oneline | grep -oE 'v0\.13\.[0-9]+' | sort -u); do grep -q "## $v " docs/dev/CHANGELOG.md || echo MISSING $v; done`
      <!-- blocked: git log has 638 distinct versions, so one heading each cannot fit 150 lines; CHANGELOG has all 638 (683 lines), history/ deleted -->
- [x] 0.2 **Untrack junk.** *(done by audit session: untracked, .gitignore updated, sphaira/graphify-out deleted)* `git rm --cached -r remote_log.txt .codex-tmp .grok .agents tools/i18n-translate/*.log`
      (only those that `git ls-files` lists). Append to `.gitignore`: `remote_log.txt`, `.codex-tmp/`, `.grok/`,
      `.agents/`, `tools/i18n-translate/*.log`, `.pytest_cache/`, `sphaira/graphify-out/`, `build/`.
      Delete `sphaira/graphify-out/` from disk (35 MB duplicate; canonical graph is repo-root `graphify-out/`).
      **Done when:** `git ls-files | grep -E 'remote_log|\.codex-tmp|\.grok|\.agents|run[0-9]*\.log'` is empty.
- [x] 0.3 **One test-build skill.** *(done; canonical moved to `.agents/skills/` for Codex/Gemini, `.claude/skills/` is a stub)* `git mv .agents/skills/test-build/SKILL.md .claude/skills/test-build/SKILL.md`
      (the `.grok` copy is identical — drop it). Rewrite its step 5 to the AGENTS.md delivery ritual
      (CHANGELOG + plan.md checkbox; no plan/task/walkthrough/audit quartet). Keep steps 1–4 as is.
      **Done when:** exactly one `SKILL.md` named test-build exists under `.claude/skills/`; it mentions `CHANGELOG.md`.
- [x] 0.4 **Graphify session hook.** *(done by audit session; verify once in Git Bash on Windows)* Add `.claude/hooks/graphify-session.sh`:
      if `graphify-out/GRAPH_REPORT.md` missing → `graphify .`; else if any file under `sphaira/ hbl/ sysmodule/ tests/`
      is newer than it → `graphify update .`; else print `Graphify: current`. Always `exit 0`.
      Register in `.claude/settings.json` as `SessionStart` hook (matcher `startup`, timeout 600).
      **Verify:** run the script by hand from repo root in Git Bash; second run prints `Graphify: current`.
- [x] 0.5 **README diet.** `README.md` (435 lines, 72 KB) → ≤ 150 lines: what it is, screenshots, install, feature
      list as one-liners linking to `docs/wiki/*.md` pages. Move any paragraph not already in the wiki into the matching
      wiki page (do not drop content; do not duplicate). **Done when:** `wc -l README.md` ≤ 150 and every removed
      heading's content is findable in `docs/wiki/` (`grep -ril "<key phrase>" docs/wiki`).
- [x] 0.6 Commit `chore: context diet — agent rules, changelog, untrack junk, README split`. No version bump.

## Phase 1 — Build truth and warning baseline

- [x] 1.1 **Build v0.13.922.** Run the `test-build` skill (WSL, preset `ReleaseWithInstall`). 922 was never built.
      Fix compile errors surgically if any. **Done when:** `[100%] Built target sphaira_nro`.
      *(verified clean build on v0.13.928: [100%] Built target sphaira_nro, host tests passed)*
- [x] 1.2 **Warning inventory.** Rebuild from clean (`rm -rf build/ReleaseWithInstall`), capture
      `cmake --build ... 2>&1 | grep -E 'warning:' | grep -E 'sphaira/|hbl/|sysmodule/' | sort -u > /tmp/warn.txt`.
      Record the count in the CHANGELOG entry. Fix every first-party warning (not `libs/`). Then enable `-Werror`
      for first-party sources only: in `sphaira/CMakeLists.txt` uncomment `-Werror` **inside the first-party
      compile-options block** (line ~376); if it also hits `libs/` targets, scope it with
      `set_source_files_properties(<first-party sources> PROPERTIES COMPILE_OPTIONS -Werror)` instead.
      Keep existing `-Wno-*` lines. **Done when:** clean build passes with `-Werror`; `/tmp/warn.txt` empty for first-party.
- [x] 1.3 **Host suite green in WSL.** `tests/run.sh` must pass end to end (all `tests/test_*.cpp`, dead-symbol
      guard, patch shape checks, Python contracts as they still exist). Fix only what is broken; do not delete tests here.
      **Verify:** `wsl bash -lc 'cd /mnt/d/git/dev/sphaira && tests/run.sh'` exits 0.
- [x] 1.4 `[USER]` **Hardware baseline.** *(done on v0.13.934, 2026-10-01 — results in the checklist; failures became Phase H)* Flash the 1.1 NRO and run `docs/dev/HARDWARE-CHECKLIST.md` sections A–C.
      Record pass/fail per item in the checklist file. This is the baseline for Phase 3.2 — do not start 3.2 before it.
- [x] 1.5 Build checkpoint + commit(s) `v0.13.9XX: warning-free first-party build with -Werror`.

## Phase H — bugs found on hardware (baseline v0.13.934, see `docs/dev/HARDWARE-CHECKLIST.md`)

Priority order. Each H task: investigate with `graphify explain` + the console log, fix surgically, bump + CHANGELOG,
and name the checklist item the user must re-run. Console log: `/config/kefir/log.txt` (Settings → Logging on);
the user drops logs into `scratch/` (git-ignored) as `scratch/<item>.log`. Do not guess when a log is missing — ask.
Evidence already on disk (git-ignored `scratch/`): `scratch/log-saves-session-v934.txt` (console log of the B-section run, 19:15–19:20), `scratch/errors-v934.txt` (append-only error log, all launches), `scratch/kefir-config.ini`, `scratch/dbi.config`. The MTP cancel runs (A3/A4) happened in earlier launches whose `log.txt` was overwritten — those logs are still pending from the user.

- [x] H1 **MTP drops after a Switch-side cancel (A3, A6, A7 note) — critical.** After B → «+» cancel, the console
      disconnects from MTP; the user must remount or re-plug. Expected: stay connected; if the transport really died,
      re-init MTP automatically in device mode (never host mode). This is what v0.13.911–922 tried to fix blind.
      Investigate: who calls `haze::Exit()` / USB reinit after `::haze::CancelTransfer()` (`graphify explain "Exit"`
      scoped to `sphaira/source/haze_helper.cpp`, `app_usb.cpp` `IsRecovering`/`pc_enumerated` path, `app_mtp_settings.cpp`),
      and what `patch_libhaze_cancel.cmake` makes libhaze do on cancel (does it close the USB interface?).
      **Evidence (`scratch/A3.log`, v0.13.934, 19:28:27):** B→«+» cancel → `[LIBHAZE] failed to cancel endpoint 0 for urb 3345: 0x828C` → `local cancel detected` → `transfer aborted by transport error: 0x7A4` → `Transfer Finished` → `CloseFile` → `DeleteFile` (good) → **`[USB] MTP session gone (state=0 recovering=0 unplugged=0); releasing port to host`** → `[MTP] exitied` → USBHSFS host polling.
      Root cause chain: `sphaira/cmake/patch_libhaze_cleanup.cmake:552` makes the local-cancel path call `m_usb_server.SetCancelled(true); m_usb_server.SetBroken(true);` — `SetBroken` tears down the whole USB/PTP session, usb:ds leaves Configured, and `sphaira/source/app_usb.cpp:57-61` (`haze::IsRunning() && (!is_recovering || genuinely_unplugged) && (!usbds_up || Detached)`) treats it as a PC unplug because `IsRecovering()` is false on the local-cancel path. Fix, in this order:
      (1) preferred — on local cancel do NOT `SetBroken(true)`: abort only the object transfer, respond to the host with a PTP cancel/incomplete-transfer response, keep the session open (verify what the responder does after `SetCancelled` without `SetBroken`; the host sends `GetObjectHandles` next and the session must still answer);
      (2) safety net — if the transport must be reset, set the haze recovering flag *before* `SetBroken` so `app_usb.cpp` takes the recovery branch (L44) and re-inits MTP in device mode (v0.13.922 path), never host mode; add a log line on that branch.
      Also `failed to cancel endpoint 0 … 0x828C` happens on every cancel and at every shutdown (`errors-v934.txt`) — check whether `usbDsEndpoint_Cancel` is called on an endpoint with no in-flight URB (harmless) or on the wrong endpoint. **Re-run:** A3, A6, A7, A5, A11.
      <!-- v0.13.935: fix (2) shipped (re-enumeration in device mode); fix (1) not viable without STALL + Get_Device_Status handling in libhaze — see CHANGELOG -->

- [x] H2 **PC-side cancel leaves the ProgressBox decaying to 0 B/s (A4).** Windows closes its dialog; the console box
      stays until speed hits zero. The box loop (`haze_helper.cpp` StartMtpProgressBox) only exits on `is_aborted`/seq
      change; a PC cancel (URB abort 0x748C) evidently never reaches `haze_callback` as an abort. Fix: surface the abort
      from libhaze (callback event) and close the box at once; as a fallback, if `is_active` and no bytes for >1.5 s and
      the USB transaction is gone, treat as aborted. Need `scratch/A4.log`. **Re-run:** A4, A1, A8.
- [x] H3 **Dropping a folder onto microSD via MTP does nothing (A2) — feature the user needs for translation packs.**
      Four files dropped at once work; a folder does not. MTP sends `SendObjectInfo` with format Association (0x3001)
      for the directory, then children. Check the device-root/SD route (`haze_fs_proxy.cpp`, `haze_game_proxy.cpp`,
      v0.13.913 routing) for missing directory creation / parent-handle mapping. **Re-run:** A2 (nested folder, 3+ files).
      <!-- A2 reported PASS by the user after v0.13.960; no separate fix: the folder drop works since the v0.13.913 routing was removed in H8 -->

- [x] H4 **New ZIP backup not listed in «Бекапи» (B2).** Backup written to `/dumps` (user's dump folder, v0.13.905)
      and visible in the file browser, but the Backups tab does not show it. Check the library scanner roots
      (`source/ui/menus/save/save_locations.cpp`, `save_backup_library*`): does it scan the configured dump folder or a
      hard-coded path? Is there a cache that is not invalidated after a backup? Facts: the backup in question is `/dumps/12Switch/20261001/01000320000CC000_D_20261001191222_0.zip` (892 bytes, type `_D_` = Device save; the other backups are `_A_`), `kefir-config.ini` has `[saves] show_backups=0` and `default_backup_location=sd||/dumps`. Check whether Device-type backups are filtered out of the Backups tab and what `show_backups` gates. **Re-run:** B1 → B2.
- [x] H5 **Restore to an uninstalled game fails (B4).** Dialog shows target as «Corrupted (Account: nin10do)
      [idx:0 rk:0 sp:1 …]» — the title-name fallback for a not-installed title should use the archive metadata name,
      not «Corrupted». After «Так»: «Вибраний архів резервної копії змінився або більше не доступний» — the staged-ZIP
      revalidation (v0.13.882 blocker 4) rejects a valid archive; likely compares path/size/mtime after staging or after
      slot creation changed the catalog entry. Find the exact failing comparison and log it. **Re-run:** B4.
- [x] H6 **Restore picker: duplicate users, wrong game name, «дублікат цільового слота» (B5).** «Бекапи» → Real Boxing 2
      → the dialog is titled «Відновити для користувача (Minecraft)» (stale title from another entry), lists «nin10do»
      twice (same uid, not deduplicated — probably accounts + save owners merged), and selecting one yields the
      duplicate-slot error. Fix: dedupe targets by uid, take the title from the selected group. **Re-run:** B5.
- [x] H7 **Grouping by origin not visible (B3) + DBI save path from DBI config.** v0.13.882 claims sections by source
      (Kefir Hub/DBI/JKSV/Checkpoint); the user sees none. Check the condition that shows section labels (maybe only
      when ≥2 sources are found) and the DBI/JKSV/Checkpoint roots being scanned. Then read DBI's own config for its
      saves directory instead of a hard-coded path — DBI config is `/switch/DBI/dbi.config` (INI-like, `;` comments), key `SavesFolder=sdmc:/switch/DBI/saves/` (copy in `scratch/dbi.config`); fall back to `/switch/DBI/saves` when the file or key is missing. The user's DBI saves dir holds both title-ID-named and game-name-named subfolders.
      **Re-run:** B3.
- [x] H8 `[USER decision]` **MTP routing NSP → Install / other → SD (A9) does not work.** The user said this was
      deliberately dropped. Decide: fix it, or delete the routing code (less code, fewer states). Until decided — no work.
- [x] H10 **Log spam + suspicious result in save scan.** `scratch/log-saves-session-v934.txt` shows `[SAVE] fsOpenSaveDataInfoReader failed for space 100: 0x…ee202` ~70 times in 5 minutes (twice per UI action), and the result value **increments by 0x00400000 on every call** (0xc22ee202, 0xc26ee202, …) — a Result should not change like that; check whether the logged value is actually a Result or a leaked handle/session id, and whether something is opened and never closed per call. Space 100 = `FsSaveDataSpaceId_ProperSystem`; it needs permissions the app does not have — skip it (or probe once and remember). Also `[SAVE] account uid is not found: 0x0` appears right before the B4/B5 flows — a uid-0 (Device) entry is being resolved as an account; likely the same root as H5/H6.
- [x] H10 **Zelda: Breath of the Wild shows the name "E" (user, 2026-11-09, still there).** The NACP v2 fix in the
      CHANGELOG (`## unreleased`, "Game names from a NACP v2") was never confirmed on the console, and the user still
      sees the English letter "E" instead of the name. Reproduce with the log first (`/config/kefir/log.txt`, look for
      "[nacp v2] decoded name" for 01007EF00011E000 on the first launch; if the line is missing, the fix is not in the
      running build or the code path differs). Check: Games list, game details, MTP names, and the cached title
      (a stale one-letter cache entry must be dropped). Ask the user for the log if it is not on disk.
- [ ] H9 Build checkpoint after H1–H2, then again after H4–H6; `[USER]` re-runs the listed items; then `[USER]` section C.

## Phase 2 — Tests that test (see audit F2)

Keep as is: `tests/*.cpp`, `tests/check_dead_symbols.py`, `tests/test_patch_libhaze.sh`, `tests/test_patch_ftpsrv.sh`.
Working rule: a test is kept only if it executes project C++ (`#include` of a project header, compiled with g++) or
validates real data files (i18n JSON, cmake patch files). Everything that asserts on C++ *source text* is deleted.

- [x] 2.1 **Delete static-review contracts.** For each `tests/test_*.py`: if it contains `read_text` / `in c_text` /
      `in h_text` / `test_static_review_*` style assertions on `.cpp/.hpp` text, delete those functions. If nothing
      remains but `main()`, delete the file and its `contract_fixtures/` modules that no other test imports.
      Known all-static: `test_live_queue_contract.py`, `test_mtp_routing_and_minibadge_contract.py`,
      `test_sphq_empty_queue_contract.py`, `test_save_backup_destination_contract.py`,
      `test_modal_priority_and_mtp_cancel_contract.py`, `test_dbi_usb_connection_contract.py`, the
      `check_*_contract()` functions of `test_mtp_cancellation_contract.py`.
      Exception: `test_i18n_deployment_contract.py` — keep the parts that read `assets/romfs/i18n/*.json`
      (real data); delete its source-text asserts. Update `tests/run.sh` so it only runs what exists.
      **Done when:** `grep -lE 'read_text\(|in [chs]_text' tests/*.py` returns only `check_dead_symbols.py` (if at all).
- [x] 2.2 **Map Python behavioral models to real C++.** For each remaining `tests/test_*.py` (and its
      `contract_fixtures/*_models.py`) fill the table below (edit this task in place): which C++ function it mirrors
      (`graphify explain "<name>"`), and the verdict: `PURE` (function already in a libnx-free header → write
      `tests/test_<name>.cpp` against it), `SEAM` (logic inside libnx-dependent code → extract the decision logic into
      `sphaira/include/<module>/<name>_logic.hpp` or a libnx-free `.cpp`, call it from the original site, then test),
      `DROP` (mirrors nothing real, or scenario is hardware-only).
      | py test | C++ mirror | verdict |
      |---|---|---|
      | test_mtp_cancellation_models.py + `simulate_*` in test_mtp_cancellation_contract.py | haze_helper.cpp StartMtpProgressBox / haze_callback; libhaze cancel patches | SEAM → Phase 3.2 |
      | test_mtp_cancellation_contract.py `test_patch_application_scenarios` | sphaira/cmake/patch_libhaze*.cmake applied to upstream libhaze (needs cmake + build/_deps) | KEEP (real patch files) |
      | test_dbi_restore_admission_contract.py marker/malformed matrix | path_util.hpp `IsDbiRootMarkerEntry`, `NormalizeSaveArchiveEntry` | PURE (part) |
      | test_dbi_restore_admission_contract.py preflight/unzip/sources | threaded_file_transfer_preflight.cpp `TransferUnzipPreflight`, `ResolveArchiveEntryName`; save_paths `BackupGroupKey` | SEAM |
      | test_safe_restore_target_contract.py | save_menu_target.cpp `ResolveRestoreTarget`; save_paths.hpp `MatchesRestoreDestination` (fs.hpp → libnx) | SEAM |
      | test_save_backup_library_contract.py (+ save_backup_library_* fixtures) | save_backup_inspection.cpp `BackupGroupKey`; save_game_group.cpp `CollectGroupArchives`; `CreateBackupIfNewer` | SEAM |
      | test_save_backup_identity_contract.py | save_backup_pub.cpp `BackupSaveInternal` identity guard, `WriteSaveBackupZip` | SEAM |
      | test_raw_save_restore_contract.py (+ raw_save_restore_* fixtures) | save_backup_inspection.cpp DISF header check; filebrowser_ops.cpp `RestoreSaveFile` refusal | SEAM |
      | test_recursive_install_contract.py | filebrowser_recursive_install.cpp | deleted in 2.1 (static only) |
      | test_ownfoil_contract.py (now `TestI18nCompleteness` only) | assets/romfs/i18n/*.json Ownfoil keys | KEEP (real data) |
      | test_i18n_deployment_contract.py | assets/romfs/i18n/*.json | KEEP (real data) |
      | test_backup_source_section_contract.py | save_backup_inspection.cpp source classification (uses `HasPathDirComponentIC`); save_menu_draw.cpp grid sections; save_folder_discovery.cpp `InspectBackupFolder` | SEAM |
      | test_exact_save_discovery_contract.py | save_discovery.cpp `DiscoverSaveDataInfo` (fsOpenSaveDataInfoReader) | SEAM |
      | test_existing_save_capacity_contract.py | save_restore_zip.cpp `RestoreSaveZip` capacity admission | SEAM |
      | test_game_save_manager_contract.py | game_save_manager.cpp inventory/create/grow; `test_localization_parity` reads en/uk JSON | SEAM (i18n part KEEP) |
      | test_mtp_save_contract.py (+ mtp_save_* fixtures) | haze_save_proxy.cpp / haze_save_proxy_scan.cpp naming and read-only enforcement | SEAM |
      | test_save_backup_publication_contract.py (+ fixtures) | save_backup_writer.cpp / save_backup_pub.cpp checked publication | SEAM |
      | test_save_folder_import_contract.py (+ fixtures) | save_folder_restore.cpp `RestoreSaveFolder`, save_folder_staging.hpp `CheckedJoinPath` | SEAM |
      | test_save_folder_restore_contract.py | save_restore_route.cpp; `MatchesRestoreDestination` | SEAM |
      | test_save_journal_lifecycle_contract.py (+ fixtures) | threaded_file_transfer_zip_io.cpp `TransferUnzipAll` checked commit loop | SEAM |
      | test_save_metadata_wire_contract.py (+ fixtures) | save_metadata_decoders.cpp / save_archive_metadata.cpp `ReadArchiveSaveMetadata` | SEAM |
      | test_save_payload_summary_contract.py (+ fixtures) | threaded_file_transfer_preflight.cpp `TransferUnzipPreflight` accounting and overflow guards | SEAM |
      | test_save_post_restore_verification_contract.py (+ fixtures) | threaded_file_transfer_verify.cpp `VerifyArchiveAgainstNative` | SEAM |
      | test_save_recovery_contract.py (+ fixtures) | save_restore_zip.cpp `RestoreSaveZip` recovery stream | SEAM |
      | test_save_slot_backend_contract.py | save_slot_backend.cpp / save_slot_admission.cpp `CreateSaveDataChecked`, `ExtendSaveDataChecked` | SEAM |
      | test_shutdown_lifecycle_contract.py | app/main/haze_helper/web exit ordering, modelled by MockSystem threads | DROP (hardware-only interleavings; no callable C++ unit) |
      **Done when:** every row has a verdict and the table is in this file.
- [x] 2.3 **Host test harness can link `.cpp` units.** *(runner verified with a scratch unit; first real LINK user arrives with 2.5)* Extend `tests/run.sh`: a test file may declare
      `// LINK: sphaira/source/foo_logic.cpp` lines at the top; the runner adds them to the g++ command.
      Rule: only libnx-free sources may be listed. **Verify:** existing tests still pass; add one test using `LINK:`.
      <!-- blocked: runner supports LINK: (checked with a scratch unit); no libnx-free .cpp exists yet, first LINK test arrives with the first 2.5 seam -->
- [x] 2.4 **Convert PURE rows** (one task per row, one commit each, in table order). Each new `tests/test_<name>.cpp`
      reproduces the scenarios from the Python model (same inputs/expectations), then the Python file + its fixtures
      are deleted. **Done when:** the py file is gone and the cpp test is in `run.sh` and passes.
- [ ] 2.5 **Convert SEAM rows** (one task per row). Extract decision logic into a header/libnx-free unit with
      **no behavior change** (same inputs → same outputs; keep call sites one-line thin), add the cpp test, delete the py.
      Build checkpoint after every 2–3 seams (these touch product code).
      <!-- build checkpoint passed at v0.13.934; next: test_dbi_restore_admission_contract.py preflight/unzip/sources seam (2.2 table order, MTP row waits for 3.2) -->
- [ ] 2.6 **Delete `tests/contract_fixtures/`** once nothing imports it. **Verify:** `grep -rl contract_fixtures tests` empty;
      `find tests -name '*.py' | xargs wc -l | tail -1` < 3000 lines.
- [ ] 2.7 Build checkpoint + commit.
- [ ] 2.8 **C++ tests that test copies.** Executor found 11 `tests/*.cpp` (incl. `test_save_restore_contract.cpp`) that re-implement project logic locally instead of including the project header, plus `test_save_restore_contract.cpp` and `tools/module_catalog/tests/test_catalog.py` asserting on C++ source text (catalog test currently fails 1/9). List them (`grep -L '#include "' tests/test_*.cpp` is a start; then read each), and for each: include the real header (PURE), extract a seam (SEAM, same rules as 2.5), or delete (DROP). Fix or delete the failing catalog test. **Done when:** every `tests/test_*.cpp` includes at least one project header and no test greps C++ source.
      <!-- build checkpoint passed at v0.13.934; done: test_save_restore_contract.cpp deleted (source greps only), test_catalog.py text check removed (8/8 pass); next: 10 copy tests, all SEAM (no real function of that name exists): hbl_nro_reader, header_network_layout, header_service_indicators, list_null_safety, queue_outcome, screensaver_title, tico_assoc, title_scaling (usb3_indicator done in v0.13.959; mtp_progress_calc folded into test_mtp_transfer_state.cpp in v0.13.960); test_transport_install_queue already includes a project header (<...>) -->

## Phase 3 — Stability (audit F3, F6, F7)

- [x] 3.1 **Cross-thread globals.** For each of the 45 plain `bool/u64/int g_*` globals
      (`grep -rnE '^(extern|static)?\s*(bool|u64|u32|int|size_t)\s+g_[a-z_0-9]+' sphaira/source sphaira/include`):
      list every reader/writer with `graphify explain` + grep; decide `single-thread` (leave, add a comment
      `// main thread only`) or `shared` (→ `std::atomic<T>` or move under the module's existing mutex).
      Known shared: `haze/haze_internal.cpp:33 g_is_running` (read by `IsRunning/IsRecovering` from UI thread, written
      in `Init/Exit`), `ftpsrv_helper.cpp:144 g_is_running`, `log.cpp g_thread_running/g_thread_stop`,
      `net.cpp g_cache_valid/g_cache_value/g_request_open`, `account_link.cpp g_daemons_terminated`.
      **Done when:** the grep above returns 0 unannotated non-atomic globals. One commit per module.
- [x] 3.2 **MTP transfer state machine** (after H1/H2 are fixed and re-verified — refactor the behavior that works, not the one that is broken). Create `sphaira/include/haze/mtp_transfer_state.hpp`:
      `struct MtpTransferState { bool active, aborted, ui_alive; u64 seq, handled_seq; }` plus pure transition
      functions, each returning the actions to perform: `OnFileStart(state, seq)`, `OnFileDone(state)`,
      `OnUserCancel(state) -> {cancel_worker, signal}`, `OnUiClosed(state) -> {relaunch}`, `OnExit(state)`.
      Move the logic now spread over `haze_helper.cpp` L54–235 (ProgressBox lambda, cancel callback, completion
      callback), `haze_callback` L237–350, `Init` L356–507, `Exit` L510–540 into those functions; the call sites keep
      the mutex and only apply returned actions. **No behavior change** vs. the 1.4 baseline.
      Write `tests/test_mtp_transfer_state.cpp` from `tests/test_mtp_cancellation_models.py` scenarios
      (Switch-side cancel, PC cancel/URB abort, cancel during idle window, relaunch after late file, exit during
      transfer, double cancel is a no-op). Then delete the py model. `[USER]` re-runs checklist section A.
      <!-- shipped in v0.13.960; the user re-ran checklist section A afterwards: all PASS, A10 remarks fixed in v0.13.961 -->
- [x] 3.3 **Thread lifecycle parity.** For each `threadCreate` (19) confirm a matching `threadWaitForExit` +
      `threadClose` on every exit path (normal, error, `Exit()` while running). Fix leaks. Start with
      `haze_helper.cpp`, `ftpsrv_helper.cpp`, `log.cpp`. **Done when:** a table thread→create/wait/close sites is in
      the CHANGELOG entry and no path lacks a wait.
- [x] 3.4 **Bounded string ops.** `grep -rnE '\b(strcpy|strcat|sprintf)\(' sphaira/source sphaira/include` (45).
      Skip calls whose source is a string literal into a buffer sized ≥ literal. Replace the rest with
      `snprintf`/`strncpy`+terminator/`std::string`. **Done when:** every remaining call has a `// literal, bounded`
      comment or is replaced.
- [x] 3.5 **Graph holes.** `defines.hpp` L255, `net.hpp` L32, `nxlink.h` L47, `ams_su.h` L36, `hbl/source/main.c` L27
      break the tree-sitter parser (macro-heavy). If a trivial rewrite (e.g. a macro used as a type, a missing
      semicolon in a macro) fixes extraction without changing semantics, do it; otherwise note `// graphify: parse stop`
      and move on. **Verify:** `graphify update .` warning count drops.
- [x] 3.7 **Follow-ups found by the executor in batch 2** (product code; one commit each, after the v0.13.933 build checkpoint):
      (a) `FsPath::From(std::string)` and `operator+=(std::string)` copy without a bound — add a bound, truncate with NUL, log on truncation.
      (b) `nro.cpp:61` `strncpy(..., len-4)`: no destination bound and `len < 4` underflows — guard `len >= 4` and bound by `sizeof(dst)-1`.
      (c) `fs.cpp:157` `strncat` without a bound.
      (d) `ProgressBox`, `download`, transfer core: if `threadStart` fails they still `threadWaitForExit` on a never-started thread — check the Result of `threadStart` and skip wait/close on failure.
      (e) `s_install_thread_created` is a plain `static bool` crossing threads — make it atomic or guard it.
      (f) `web.cpp`: restart while an old worker is still in `WebShareStop` races on `g_share_threads`; `g_share_port`/`g_share_offline` cross threads unguarded — serialize stop/start under one mutex or an atomic generation counter (no new abstractions).
      **Done when:** each item has a commit or a one-line `wontfix: reason` here.
- [ ] 3.6 Build checkpoint + `[USER]` checklist sections A–C again. Commit.

## Phase 4 — Documentation for humans and models

- [x] 4.1 **`docs/dev/ARCHITECTURE.md`** (≤ 200 lines, English): directory → responsibility table; the 21 `Menu`
      classes as a table `namespace | header | what it shows`; thread map (every thread: who starts it, which
      globals/mutex it shares); god nodes and the rule for each; build/test commands; where i18n keys live and how
      parity is checked. Generate from `graphify explain` + `GRAPH_REPORT.md` God Nodes, then verify against code.
      Add the path to AGENTS.md routing line.
- [x] 4.2 **Wiki parity.** For every feature heading removed from README in 0.5, confirm the wiki page covers it;
      add a `docs/wiki/Developer-Guide.md` that links `ARCHITECTURE.md`, `CHANGELOG.md`, test commands, test-build skill.
- [x] 4.3 **Tooling docs.** `tools/i18n-translate/README.md` (how to add a language, run parity test) and
      confirm `tools/module_catalog/README.md` is current.
- [x] 4.4 Commit `docs: architecture, developer guide, tooling`.

## Phase 5 — Executor ergonomics (small, do last)

- [x] 5.1 `tests/run.sh --quick`: host C++ tests + dead-symbol guard only (< 60 s). Document in AGENTS.md.
- [x] 5.2 `tools/dev/check.ps1`: PowerShell wrapper that calls the WSL `tests/run.sh --quick` so it works from a
      Windows shell with one command.
- [ ] 5.3 Final build checkpoint; `[USER]` full checklist; the user decides on `git push`.
- [x] 5.4 **Graphify noise.** `docs/dev/CHANGELOG.md` is indexed as a god node (640 edges) and skews the report. Exclude it (and `docs/dev/history`, `graphify-out`) via graphify's ignore mechanism (`graphify --help`, look for ignore/exclude; else a `.graphifyignore` or `.gitignore`-style config) and re-run `graphify update .`. **Done when:** CHANGELOG is absent from `## God Nodes`.

---

## Phase D — decisions from the docs review (2026-10-02)
Context: `docs/dev/AUDIT-2026-10-02-docs.md`. When a task changes behaviour, update the matching `docs/site/{en,uk}` page.

- [x] D.1 🔥 **DBI Backend Qt: ship the Windows USB driver** so "PC Install (USB)" works without a manual Zadig step
      (separate repo). Then replace the TODO in `docs/site/*/install/usb.md#requirements` and the site `inc/zadig.txt`.
      Done in DBI Backend Qt 2.9.0: bundled libusb-1.0, WinUSB installed by the app (UAC), udev rule on Linux.
      Hub unchanged (no MS OS 2.0 descriptors: usb:ds exposes only interface-level control requests). Console test pending.
- [x] D.2 **Remove the install-enable switch** (Settings → Install → Enable sysMMC/emuMMC and the ban-warning prompt).
      Installing is always allowed. Drop `install/index.md#enable` and the "turn installing on" steps (docs, site, video 02).
- [x] D.3 **Bring back restoring profile backups.** Backups from Delete user and Console Transfer → Share User Backups
      can be made but not restored (dead `users_restore*`, `users_manage*`). Give them a menu entry.
- [x] D.4 **After installing a system interface translation, ask before switching Kefir Hub's language.** Today
      `TryAutoSwitchLanguage` (settings_translations.cpp:427-518) switches it silently when a matching UI language
      exists. Offer it in a dialog instead.
- [x] D.6 **Auto-update check also on network connect**, not only once per launch (main_menu.cpp:90-226).
- [x] D.7 **Kefir Settings: USB 3.0 shows On when the key is absent** (settings_kefir.cpp:158-162). Every switch must
      read Off by default.
- [ ] D.5 `[USER]` Screenshots (`python docs/site/shotlist.py`) and video recording (`docs/video/*/script.md`).

---

## Phase F — features DBI has and Kefir Hub does not (decided 2026-10-03)
Sources: DBI 810 walked in Eden; DBI 912 strings (`D:\git\dev\dbi_patcher\data\dictionary.xlsx`, column 1); DBI
README (old). DBI 905/912 quit themselves in Eden and Ryujinx (`am Exit` at 3 s), so their screens are not seen yet:
F.0 first. Rule: user-first UI (names, one question, no dead options). Each task: check Hub first, then build only
the gap. Code tasks follow the delivery ritual and update `docs/site`.

- [ ] F.0 `[USER]` DVR capture of DBI 912 on the console: main menu, Tools, Installed games → (+) and game card,
      Saves → each tab (+), Tickets (+), file browser (+), Activity log, Settings. Confirms F.1–F.12 behaviour.
- [ ] F.1 ⏸ *Deferred by the user (needs a focused session).* **Game needs newer firmware (SDK).** (a) Install
      warning also when the Program NCA `SdkAddonVersion` major > firmware major (today only RequiredSystemVersion,
      `yati_metadata.cpp:427-440`). (b) Installed game → "Reset required version". (c) Experimental "Use SDK from
      another installed game" (DBI 828+ Export/Replace SDK): donor = installed game with the highest SDK ≤ firmware
      major; copy its exefs `sdk` to `/atmosphere/contents/<ProgramID>/exefs/sdk`; show it as active with one-tap
      removal; offer removal after a firmware or game update. Never download or bundle sdk files; never swap silently.
- [ ] F.2 **Game updates.** (Confirmed by the user 2026-11-09: install updates of installed games through services like
      OwnFoil and TorrentShop, not only list them. Today `game_updates.cpp` only finds outdated games; OwnFoil is in
      `ownfoil_api.hpp`. Also: a plain HTTP server added as a source can serve updates. The user picks WHERE to look:
      one or several of their own sources (their server, OwnFoil, TorrentShop) or the public list. If the update is on
      the user's own server, install from there; if not, the Hub must not tell the user the update exists somewhere
      else, unless the user chose a source that includes it.) Hub finds installed games with a newer update/DLC (titledb versions; Hub reads titledb in
      `ownfoil_api.cpp`), the user picks which app fetches it — TorrentShopNX or pipensx (confirmed 2026-10-04,
      `D:\git\dev\_kefir\kefir\switch`) — that app downloads, Hub installs. Better still (user): Hub downloads just
      the update itself. Research how both apps get a request and where they fetch updates from first.
      Research (2026-10-04): neither app takes argv yet; both install what they download. pipensx has an
      update-only download (`game_update_install.hpp`) and an index with `latestVersion` per torrent
      (i3sey/pipensx-metadata `game_metadata_index.json`). Hub: compare installed patch version, then
      `nro_launch(app, "--update <tid>")` once the authors add it (ask: `--update/--dlc <tid>`); native download
      only via a user's TorrServer (`/stream?...&index=N&play` + `yati::source::Http`).
- [x] F.4 **System cleanup** (Tools → "Clean system junk", today "Coming soon"). DBI 905 screen (user screenshot
      2026-10-04): one list of checkboxes, all on, then "Run selected": delete old game updates; orphaned content on
      SD; orphaned content on NAND; placeholders on SD; placeholders on NAND; unused tickets; fix tickets with dump
      errors; downloaded system update; clear erpt_reports; clear ticket cache; clean /atmosphere/contents (folders of
      titles no longer installed — keep sysmodules); saves of deleted users. Show what each step freed.
- [ ] F.5 **Mods.** Big area, split into tasks when started: (a) installing mods automatically when a game folder
      with mods is dropped over MTP together with the game (put them in `/atmosphere/contents/<TitleID>/`; agreed
      2026-10-04: folders accepted, files under `…/atmosphere/contents/<tid>/…` or `…/<tid>/…` go to the SD, mod files
      without a tid in the path are skipped without stopping the copy); (b) mods
      size in the game card, "Delete mods" (also offered when deleting the game) — done; (c) "Pack mods into romfs.bin".
- [x] F.6 **Saves.** "Check backups" (validate backup archives), browse a backup's files read-only, automatic backup
      before deleting a save (DBI FoolproofSaveDelete).
- [x] F.8 **Language bound to a translation pack.** Ukrainian translations ship as a repacked update + translation +
      metadata saying which language the game must start with (some must be forced to English). Hub reads that
      metadata on install and forces the language for that title; plus a manual "Force language" per installed game
      (DBI Force language). Find the mechanism first (how DBI forces it). The metadata format is mine to define, then
      agree it with the shop app `D:\git\dev\swuk_shop_nx` (user, 2026-10-04).
      Research (2026-10-04): mechanism = Atmosphère `/atmosphere/contents/<app_id>/config.ini`
      `[override_config] override_language=<en-US|en-GB|ja|fr|de|es-419|es|it|nl|fr-CA|pt|ru|ko|zh-Hant|zh-Hans|pt-BR>`
      (what DBI writes; Kefirosphere keeps it; merge with existing keys). Format: `kefir_lang.json` in the PFS0
      root of the repacked NSP: `{"format":1,"title_id":"<base tid>","language":"en-US"}`; swuk_shop_nx (PC
      repacker) adds it per title.
- [x] F.9 **Hex view** in the file browser. (Second panel exists. RAR/7z do not: only zip extracts; 7z only for RetroArch in the App Store.)
- [x] F.9b **Archive extraction** in the file browser: RAR, 7z, xz, tar, gz (zip already works). Approved 2026-10-04.
- [x] F.10 ~~**Fill free NAND space with zeros**~~ Removed on the user's request (2026-10-07, v0.14.018). The SD
      zero-fill stays (restored in v0.14.022 under Maintenance).
- [x] F.16 **Tools → Tools grouped** into Diagnostics / Settings / Maintenance captions (user, 2026-10-07; v0.14.018).
- [x] F.17 **PC Install on connect** (user, 2026-10-07; v0.14.023): on cable plug-in probe for a USB install app before
      auto MTP; a host that answers opens PC Install (USB) with its list. Also: indeterminate progress bar glides off the edge.
- [x] F.18 **First-start page** (user, 2026-10-08; v0.14.025): full page in the console's language (HOME icon advice,
      A = language list) instead of a popup over the rendered menu; restart only for a different language, announced first.
- [x] F.19 **USB queue two-way sync with DBI Backend Qt** (user, 2026-10-08; v0.14.026): QueuePlan command console → PC
      (selection, targets, Auto destination, install sizes); PC mirrors the Hub storage projection; sort survives polls;
      Target/Status sort keys. Backend side in E:\Switch\dbibackend-qt (uncommitted working tree, 68 tests green).
- [x] F.11 **Game patches, switchable at install and afterwards** (need sigpatches): remove the linked-account
      requirement, allow screenshots, allow video capture (DBI PatchUAC/PatchScreenshot/PatchVideoRec). Install
      options plus the same switches on an installed game (DBI "Edit parental controls"), on and off.
      Research (2026-10-04): NACP `startup_user_account`(0x3025)=1, `required_network_service_license_on_launch`
      (0x3213)=0, `screenshot`(0x3034)=0, `video_capture`(0x3035)=2 (+screenshots on). Patch the Control NCA after
      it is registered: read via ncm, decrypt section, patch, rehash IVFC (verify old hashes first), fs_header_hash,
      re-encrypt header, placeholder + Register same id, invalidate ns control cache. Base and update controls.
- [x] F.12 **MTP "Installed games": add a mods folder** per game (`atmosphere/contents/<TitleID>`; DBI "Mods &
      cheats"). NSP and combined NSP already exist.
- [x] F.14 **System information** (Tools, today "Coming soon"). DBI 905 has one scrolling page (user screenshots
      2026-10-04): firmware (version, hash, display name, DRAM id, burnt fuses, SoC, hardware type, purpose, device id,
      HiZ/kiosk, serial read/guessed, language, region, console nickname, parental PIN set?); Atmosphère (version, key
      generation, target firmware, git hash, RCM bug patched, exosphere CAL0 flags, emuMMC, USB 3.0 forced, supported
      HOS); SD card (CID, manufacturer, OEM, product, revision, serial, date); power source and battery charging
      (charge %, raw, age, voltage, current, limits, PD source); saved battery controller params and MAX17050
      registers (full capacity vs design, cycles); hardware (BT/WLAN MAC, config id, serial, battery lot, screen
      panel); play activity totals. User-first: group into sections, names not raw registers where possible.
- [x] F.15 **Save folder restore without metadata** (JKSV/Checkpoint folders): when the game is installed, take the
      save size from its NACP instead of refusing with "Backup folder metadata is missing…" (only for a user with
      no save of that game yet). Found by the other session 2026-10-04; user agreed.
- [x] F.14b **System information as grouped tables** (user, 2026-10-07; v0.14.019): groups open with A or a tap, rows are
      parameter → value; every DBI field; real serial from PRODINFO / a backup with the source named, never a computed one.
- [x] F.13 **Game transfer between two consoles** over the existing console-link mode, by cable and over the air.
      Entry: Console Transfer menu only (user, 2026-10-07: all console-to-console options in one place for now; other
      entry points, e.g. the installed game menu, to be decided after a walk through the menus). Base, updates and DLC.
      Wi-Fi shipped in v0.14.020 (web server /games + yati HTTP install). Cable shipped in v0.14.027 on the existing
      Dump → "USB transfer (Switch 2 Switch)" path (sender = usb:hs host, tinfoil protocol, receiver = PC Install
      (USB)); the 2026-10-07 note that cable was impossible was wrong — sphaira's uploader already runs the console as host.
- [ ] F.18 **Battery gauge (Battery Desync Fix)** in Tools → Tools → Maintenance (user, 2026-10-15). Reverse of
      CTCaer battery_desync_fix 1.5.1 (static only): WSL `/home/xhr/re-work/bdf-151/FINDINGS.md` (tables, 44-step chip
      sequence, batt.cal = libnx SetSysPtmFuelGaugeParameter, set:sys 86/87/172/173, CAL0 BIS 0x1B @0x2CE0/0x4310,
      i2c Max17050 writes with read-back). (a) read-only page: chip state, HOS-saved parameters, CAL0 battery type,
      verdict, "Back up" (batt.cal-compatible + register dump); (b) restore and factory re-init with automatic backup,
      read-back verify, next steps, per-MMC note; pure parts (table choice, struct, math) in a header with host tests.
      Root cause (fw 21.0.0 ptm RE, `/home/xhr/re-work/psm-fw/NOTES.md`; agreed 2026-10-15): HOS writes the set:sys
      snapshot into the chip only when MiscCFG bit 15 is set (after a chip POR); each MMC keeps its own snapshot and
      cycle baseline. (c) one shared snapshot on the SD (chip read over i2c, never written) copied into the current
      MMC's set:sys at every start, one cycle count for all MMCs; (d) the page shows the restore flag and both
      snapshots and walks the fix in order (100 % → re-init on the MMC booted next → two full cycles → copy to others);
      (e) sys-clk-OC (separate repo): HOS charging current by default, no charge cut-off by default.
      Calibration wizard (user, 2026-10-15): diagnosis → charge to 100 % (charge terminated) → reset from factory data
      (backup, gates: charger, full, >4.1 V; verify) → drain under load until the console turns off (max brightness,
      no sleep/dim, 3 cores + GPU load, live graph; load off above 60 °C battery; handheld only) → charge → second
      cycle → snapshot to SD. Progress file on SD rewritten every few seconds while draining; next start resumes.
      While unfinished, arm the Ultrahand boot notification (reuse account_restore's kefir-reopen.notify mechanism)
      with the current step ("put on the charger and open Kefir Hub"); remove it when done or cancelled.
      Order: (1) read-only Battery page + backup; (2) wizard without reset; (3) reset + shared SD snapshot.
- [ ] F.17 **MTP many small files** (measured 2026-10-14, v0.14.087): Windows Explorer waits ~0.3 ms per file
      already in the destination folder before each next file (1000 files ≈ 4 min; console side flat ~15 ms/file).
      Hub cannot speed that up. (a) Accept archives (.zip/.7z/.rar) dropped over MTP and extract them on the console
      (release install, phase 4 of the backend plan); (b) hint on the console when hundreds of small files arrive:
      "faster: pack the folder into a zip"; (c) MTP progress: a whole-transfer line under the file bar (files, bytes,
      time; no percent — MTP gives no total), and a real overall bar when DBI Backend Qt sends a manifest first;
      (d) the MTP ProgressBox runs with cpu_boost (FastLoad lowers the GPU clock): UI drops to 36 fps during MTP.
- [x] F.16 **Delete homebrew with its folder and forwarder** (user, 2026-10-14). Homebrew menu Delete today removes only
      the `.nro` (`homebrew_ops.cpp:233-265`). New: one question "only the NRO / the NRO and its folder" when the NRO
      has its own folder (`/switch/<name>/<name>.nro`, or another folder holding only this NRO's files; never `/switch/`
      itself), listing the folder size. Forwarders that start this NRO are listed in the same question and deleted with
      it (`nsDeleteApplicationCompletely`). Finding them: Hub-made forwarders by title ID = `owo_default_title_id` of
      every spelling of the path (with and without `sdmc:`, quoted); forwarders made by other tools by reading
      `/nextNroPath` from the romfs of installed apps whose title ID is not `0100…`. Fix on the way: the existing lookup
      at `homebrew_ops.cpp:189-191` hashes the path without `sdmc:`, so it misses forwarders made by `App::Install`.
- [ ] F.20 **Repack with mods** (user, 2026-10-15): Games list, one or several selected games → "Repack" submenu:
      (1) pack the mod's romfs into romfs.bin (done in v0.14.088, needs the submenu entry); (2) the whole game as NSP
      with the mod baked into the program NCA; (3) update + DLC + mod as NSP; (4) Atmosphère IPS exefs patches
      (`atmosphere/exefs_patches/*/<build id>.ips`) baked into the exefs NSO. Rebuilt NCAs carry no valid signature:
      they install and start only with sigpatches. New code goes to `source/repack/`. Order: (a) console spike: patch
      NCA with a plain (non-BKTR) romfs + rewritten Patch cnmt, installed by Hub — does HOS start it? If not, a
      one-entry BKTR (whole range from the patch); (b) BKTR reader (indirect + AesCtrEx) to merge base + update romfs,
      host test against a dumped update; (c) streaming romfs NCA writer, two passes (hash, then write); (d) cnmt
      rewrite for Application, Patch, AddOnContent; (e) NSP stream that mixes generated and copied NCAs; (f) Repack
      submenu (single game in details, several in the list), "Create repack" and "Pack into romfs.bin" move into it;
      (g) IPS: NSO LZ4 decompress, IPS/IPS32 apply (+0x100 header bias), exefs PFS0 rebuild; (h) DLC romfs mods.
      Spike (a) done 2026-10-15 on the console: SteamWorld Dig 2 update 4.1.1 rebuilt with a plain romfs (merged base +
      update + mod), IVFC as owo_nca, cnmt program entry patched; Hub installed it, the game ran with the mod. So the
      writer needs no BKTR; only the reader (b) does.
- [ ] F.21 **Joy-Con pairing and Wi-Fi sync between sysMMC and emuMMC** (user, 2026-10-16; later). Controllers paired
      in one MMC after the emuMMC was made work only there. Today a TegraExplorer script ("…Sync") copies Bluetooth
      pairings, Wi-Fi networks and (to check) the theme colour from sysMMC to emuMMC. First: find and read that script
      in the TE assets, list what it copies (which system saves / files, decrypted how). Then in Tools: a page that shows
      both sides (controllers, networks, theme), lets the user pick what to copy and in which direction, does the
      decrypt / copy itself like the account backup and Activity Log work did; fallback: run the TE script from a menu
      item with a short how-to.
- [ ] F.22 **Activity Log inside the Hub** (user, 2026-10-16; later; reverses the 2026-10-03 "not taken" for the
      activity log). Play time per game from the real sources DBI reads (pdm), so it survives firmware changes and does
      not break like nx-activity-log; the screen looks like nx-activity-log (per-game totals, launches, first / last
      played, timeline).
- [x] F.23 **Kefir Updater replaced by a guided tour** (user, 2026-10-16; later). Kefir Updater goes away with the Hub.
      When the user opens Kefir Updater (or its launcher), say it is no longer used and that the Hub updates Kefir, then
      walk them there with the scripted-input engine (demo input): press the buttons on screen step by step, show each
      menu passed, stop on the Hub's update page. Replaces today's unclear text instruction.

- [ ] F.24 **Console colours: Switch Lite body, Joy-Con** (user, 2026-10-17; later). A page to change the colours the system
      shows for the console (the Lite's shell colour, the Joy-Con colours): pick from the real Nintendo colour list (names and
      values from Switchbrew, offline copy in the Hub), or type any colour as hex. Joy-Con colours: from the same list, or
      hex. The change is written to the console's colour data (CAL0 / the controller colour store) with a backup before it;
      check how libnx/Atmosphere exposes it (set:sys / `PRODINFO`) before choosing the path. Lite only for the body colour.
- [ ] F.25 **Region change from a Chinese console to a global one** (user, 2026-10-17; later). Chinese consoles are made for
      the Chinese market and have no language choice. The region and language data live in PRODINFO (CAL0, "ProdInfo"). Today
      it is done with a payload. The Hub gets the interface (what to change, a backup of PRODINFO first, a clear warning) and
      then starts a TegraExplorer script (or the same payload); the Hub does not write PRODINFO itself in HOS. Needs
      a decision on which fields change and a hardware test on a Chinese unit before anything ships.
      Same tool also serves F.29 (battery type): one "edit PRODINFO" path with a backup, a field list per purpose,
      the CAL0 section CRC rewritten, and a verification read. The owner will say where the fields are (2026-10-21).

- [ ] F.29 **Battery calibration: the community guide merged in; enlarged batteries** (user, 2026-10-21). Full text and
      the gap table in `docs/dev/BATTERY-CALIBRATION.md`. (a) texts: "charge ~3 minutes before switching on after the red
      battery" (drain page, interrupted-drain notice), "keep the screen on while charging" (charging phase), the monthly
      maintenance cycle in the docs; (b) "full" check: on the charger show the charge current and tell when it has been ~0
      for 5 minutes (psm 100 % stays the counting rule); (c) enlarged battery: learned full capacity clearly above the
      design capacity gives the verdict "a larger battery is built in", the 10 % under-design rule must not misfire, and
      the page names what to check in CAL0 (battery type 02 = Lite, charge limit 4320 mV); (d) editing PRODINFO (battery
      type, later the region of F.25): the layout is known (BatteryVersionEditor V0.1, see the doc): backup, byte 0x4310, CRC16, SHA-256
      of the body, verify; the Hub writes it itself from HOS (pure header + host test), TegraExplorer only as the fallback.
      Atmosphère blocks CAL0 writes: the Hub turns on `allow_writing_to_cal_sysmmc=1` (exosphere.ini) and `enable_hbl_bis_write`
      (system_settings.ini), reboots, writes, turns them off again (doc, "Letting the Hub write PRODINFO"). The
      edit (from the video, 2026-10-21): byte 0x4310 00 -> 02, then the CRC16 and the SHA256 of the BatteryVersion block;
      the owner's Python script shows the block layout; (e) a "LiHV / LiPo" row from the CAL0 battery version (2 = LiHV,
      4.32 V) on the Battery page; expected full capacity of an enlarged cell 7500-8000 mAh; the reset must not ask for
      cycles (the SD copy keeps the count); see the doc.
      (f) **Calibration wizard** (user, 2026-10-22; logic corrected 2026-10-24): the gauge percent cannot be trusted (the console may
      cut off at 35 %, or show 0 % for an hour). Tools > "Battery calibration" (and + on the Battery page) opens one wizard with the
      pages of the guide and the logic of 0.14.111-163 (proven on a console): 1 reset to the factory model at 100 % (backup first),
      2 and 3 two cycles (drain, then 100 % on the charger; a cycle counts when 90 % was drained by HOS's cycle total and the console
      shows 100 %), 4 report, 5 transfer to the other MMC by a ledger. The drain: maximum load until the first cut-off, then after every
      restart the tail mode (auto-brightness off, minimum brightness and load); the screensaver on Minus or after 3 min; a log line a
      second. After a drain the console cut short the Hub offers "Align the charge to the voltage" (0.14.153/154). The first
      version (0.14.193-202) drained first and set a "zero" (N - X) at the cut-off; that was dropped. Design: `docs/dev/BATTERY-CALIBRATION.md`;
      the zero register research: `docs/dev/BATTERY-ZERO-REGISTER.md`. **[USER]** run it on a console; the guide (docs/site/en/battery-wizard)
      still shows the 0.14.197 order and must be redrawn.
      (g) **The zero and the log-counted cycles** (owner, 2026-10-29, v0.14.231). Five steps: 1 reset at 100 %, 2 cycle 1 = drain to
      the cut-off, the zero, charge to 100 %, 3 cycle 2 = drain, charge, 4 report, 5 transfer. The zero: at the Hub start after
      cycle 1's cut-off the last voltage of the drain log goes into the gauge (VE of 0x3A; counters 0x0F/0x05/0x06 at "what came in
      since the switch-on" from QH), charger in or out, no question; a later reset keeps that VE. A cycle counts by the log alone
      (cut-off, then 100 %), the reason in log.txt. After a cut-off the charge page opens, not the list. A road map on every page.
      `battery_zero.hpp`, `battery_zero_write.cpp`, `battery_calib_state.hpp`, `battery_calib.cpp`.
      **[USER]** a full run on the console; does the shown percent snap to 0 % after the zero (log `[Zero]`).

- [ ] F.26 **Repair the SD card after a copy** (user, 2026-10-17; research running). A user moved to a bigger card by copying
      the files through macOS: HOME shows the icons, DBI shows 0 bytes for every game, games and hbmenu fail with "unable
      to start". Likely cause: the archive (concatenation) bit lost on the NCA folders in `/Nintendo/Contents/registered`; the
      other idea (re-keying NAX0 to a new sdseed, from a DBI developer) only matters across consoles. Research asks which it
      is and what the console can repair itself. Then a Hub tool "Repair SD card": check the layout, set the archive bit,
      report what it did. Needs the research result and a test with a deliberately broken copy.

- [ ] F.27 **Failed installs: backend shows them first, retry in Title Mode** (user, 2026-10-18). After an install ends,
      the PC backend (DBI Backend Qt) lists the files that failed at the top and keeps them ticked; the console offers to
      restart Kefir Hub in Title Mode and go on with exactly those files (typical case: NSZ in Applet Mode, "not enough
      memory"). Part 1 is in 0.14.140 (warning before the install). Part 2 needs the Hub to tell the backend the per-file
      result (a new message of our USB protocol or a marker over MTP, like `kefir-hub.pc-install`) and a way to relaunch
      into Title Mode with the failed list (the next start reads it from `/config/kefir/`).

- [ ] F.28 **Storage manager in Tools** (user, 2026-10-21). A page that shows what really fills the console, as a pie
      (ring) chart: microSD and the internal memory, split into the parts the user knows: sysMMC (system NAND, with
      the games installed there), emuMMC (its own files or partition, with the games installed there), installed games
      by place (SD, system memory, game card is not counted), updates and DLC, saves (per user, device saves), Atmosphère
      and Kefir files, homebrew, mods and cheats, dumps and backups (`/dumps`, `/backups`), caches and downloads,
      "other" (the rest of the card), free space. Each slice is selectable; A on it opens a plain card: what it is,
      whether it can be deleted and what happens then, where it is physically (path or partition), why it exists, how
      big it is, and the action that fits (open in File Browser, delete, clean). Needs: size sources per slice (ncm
      content storages for games, `fsGetTotalSpaceSize`/free for the card, folder walks with a progress bar for files,
      the emuMMC partition size from `emummc.ini`), a pure model (slices, sizes, text keys) with a host test, the ring
      drawn with nanovg arcs, texts in `en.json`/`uk.json`, docs page `docs/site/{en,uk}/system-tools.md` with a shot.
      Never delete anything from this page without the same confirmations the File Browser uses.
      v1 (0.14.175-176): microSD ring from folder sizes and the card's own size; the emuMMC is one family (partition outside
      the file system, files, its games from emummc.ini nintendo_path), "emuMMC takes" total, "What is an emuMMC?" card; cards with
      text only. Not yet: system memory as a ring, games per user, the action buttons (open in File Browser, delete). Web
      simulation of the page: artifact "Storage manager sim".

- [ ] F.30 **From DBI 920 (read 2026-10-23, against DBI 912)** (user: take what is useful). Checked against the code; most of
      it is already in the Hub: the 32/36/32-no-alias/39-bit address space, four cores, screenshot and video capture for
      forwarders (`owo.hpp`, `app_settings.cpp`), the distribution-bit removal (`ignore_distribution_bit`, the same as
      `PatchDistributionBit`), save growing (`ExtendSaveDataChecked`), a "Save information" label, and the tickets of a game in
      its details. To do: (a) ~~research the "42 Bit" address space~~ done v0.14.232: libnx `CreateProcessFlagAddressSpace_64Bit42 = 4`,
      23.0.0+; `Bit42` added, "Automatic" = 42-bit on 23.0.0+ else 39-bit (`ForwarderAddressSpaceDefault`); (b) **NACP details
      page** in the game details (one page, read-only): the fields the Hub does not show yet, among them the accessible program
      index flags and the album export flag of DBI 920, rating ages, startup user account, screenshot/video capture, save sizes;
      labels in every language, a host test for the field table; (c) **forwarder check**: DBI 920 now reads and validates the
      forwarder's `main.npdm` (META, ACI0, ACID, "NPDM too small"): before the Hub installs a user-supplied forwarder, run the same
      checks and say which one failed instead of a bare install error (look at what `yati` does with a short NPDM first).
      Not taken: the L+left/right keys of the on-screen keyboard (the Hub uses swkbd), the rewritten FTP server (the Hub runs
      its own ftpsrv with the anonymous-root patch), the tickets screen (decided 2026-10-03).

- [ ] F.31 **Big mods over USB: layering, not merging** (user, 2026-10-29). A mod sent by DBI Backend Qt stays a tar of
      loose files in `romfs/`; Atmosphère reads `romfs/` before `romfs.bin`, so a new mod lays over an old packed one with
      no rewrite (a 2 GB, 40 000-file `romfs.bin` is never touched). **[USER]** console check: big `romfs.bin` plus a mod
      as loose files of the same game, the game must take the loose files. Later, low priority: "Pack into romfs.bin"
      stops skipping a title that has `romfs.bin` and merges the old image with the loose files (`ListImage` in
      `repack/romfs_image.cpp` reads the old one); free-space check must count old + new. Not planned: PC-side
      `romfs.bin`, a manifest next to it (revisit if a first install of a big mod is too slow). DBI Backend Qt v2.9.16
      fixed "Too many open files" on mods of 8000+ files.

- [ ] F.32 **Save backup to every source that takes files** (user, 2026-11-09). Today the upload after a backup goes to
      WebDAV only. Any source the Hub can write to (FTP, HTTP upload, WebDAV, network share, anything else the source list
      knows) must be a target for save backups, and a restore reads from the same sources. Check how the sources are
      listed in code (`save_backup_pub.cpp`, `settings_categories_items.cpp`) and reuse that list; no scheduled backup.
- [x] F.33 **Parental controls** (user, 2026-11-09). Today "Coming soon". Scope to agree with the user first (PIN set or
      cleared, restriction level, what DBI offers); user-first UI, no dead options.
- [ ] F.34 **Book and comic reader** (user, 2026-11-09). Many formats, not only FB2: text books (FB2, FB2 in zip, EPUB,
      TXT, later MOBI/PDF if a small library allows), and manga/comics (CBZ, and image folders or archives; CBR/CB7 via the
      archive code from F.9b). Open from the file browser. Text: reflowed pages, font size, remembered position.
      Comics: page view, fit width/height, right-to-left for manga, zoom, remembered page. Reader only, no library
      manager. Research first: the Hub has no reader code today (checked 2026-11-09); pick small libraries that already
      build with devkitPro, and cap memory for large images. Split into tasks when started: (a) shared page viewer and
      file-browser hook, (b) FB2/TXT, (c) EPUB, (d) CBZ and image archives, (e) the rest.
- [ ] F.35 **Add a file to the album** (user, 2026-11-09). Put a picture or video from the SD card into the console album
      (DBI "add to album"). Research the album storage and file format first; then the file browser action.

Not taken from DBI (decided 2026-10-03): tickets screen (users delete tickets by mistake), activity log, current
firmware dump, fake app records, DLC unlocker, "Convert to fake", clear error flag.
- [x] F.38 **Change a game's icon** (user, 2026-11-09). On an installed game: pick a new icon from SteamGridDB (the
      Hub already has the picker, crop and API key: `ui/steamgriddb_icon.hpp`) or from the file browser (any PNG/JPG).
      The icon is written into the game's control data, so the HOME menu shows it too (check how the Hub changes
      control data today: `F.11` patches the Control NCA; reuse that path). Easy undo: "Restore original icon".
- [x] F.39 **Change a game's name** (user, 2026-11-09). On an installed game: edit the title (per language or one
      name for all languages), written with the icon in the same control data patch (F.38). Easy undo too. Do both in
      one change so the Control NCA is patched once.
Nothing from DBI is dropped on 2026-11-09: scheduled save backup is back as F.37.
- [ ] F.37 **Scheduled save backup** (user, 2026-11-09; design open, "we will see"). Builds on F.32 (any source takes
      the backup). The Hub is a homebrew app: it runs only while open, so a true background timer does not exist.
      Options to decide with the user before coding: (a) on Hub start, if the last backup is older than N days, offer
      "Back up saves now?" with Yes / Later / Never; (b) the same while the Hub is open and the network is up;
      (c) a sysmodule or Atmosphère boot hook (heavy, probably not). Confirmation question: ask each time (a pop-up with
      the list of changed saves and the target), or let the user switch on "back up without asking" per source.
      Backup only saves that changed since the last one; show a result line (how many saves, where, size).
      First step: pick (a), no code until the user confirms.
- [ ] F.36 **SD card check** (user, 2026-11-09; reverses the first note, the check stays). Tools → SD card: a test like
      Hekate's SD test (read/write speed, capacity actually usable, fake-capacity detection) plus the card ID fields
      Hekate shows (manufacturer ID, OEM, product name, revision, serial, date) so the user can judge a fake from the
      IDs. Research how Hekate reads the CID (`sdmmc`) and what is reachable from a Hub NRO (fs: `fsDeviceOperator`
      GetSdCardCid) before choosing the approach. Result shown as a plain verdict plus the numbers.
- [ ] F.40 **Save sync between consoles, as SaveSync** (user, 2026-11-17): https://github.com/jgavrus/switch_save_sync.
      SaveSync = Python/FastAPI server on a home PC (Docker or systemd, web admin, per-game version history) + a
      sysmodule that syncs every minute + an overlay + an NRO. Per game: upload / download / conflict by the last
      synced version (`state.tsv`), never touches a running game, SHA-256 check before overwrite, local backup before
      each download. User saves only (no device saves, no BCAT); plain HTTP on the LAN with a token.
      The repo has **no licence**: ask the author before any code is copied. Decide with the user first:
      (a) Hub as a client of a SaveSync server (Hub settings write its `config.ini`, Hub page shows sync state,
      Updater installs the sysmodule + overlay), or (b) take only the sync rules into our backup (F.32 sources, F.37
      schedule; the sysmodule answers F.37 option c). Compare with the Hub auto backup (`save_backup_pub.cpp`) first.
      **[USER]** check with two consoles.

---

## Phase S — DocsDemo build: screenshots of every screen, any language (decided 2026-10-03)
Goal: every `<!-- shot -->` marker can be taken in Eden, in any UI language, by `tools/docs/shoot.ps1`, without a
console. A `DOCS_DEMO` build is the normal app plus fictional content: six meme games with covers, their saves,
network replies and frozen demo scenes. Data: `docs/site/fixtures/sdmc/config/kefir/demo/` (`titles.json`, `icons/`;
read at run time from `sdmc:/config/kefir/demo/`). Workflow: `.agents/skills/update-docs/SKILL.md` → Screenshots.
Rules for this phase:
- Release presets never contain demo code: `option(DOCS_DEMO OFF)`; demo sources are added to the target only when ON.
- Demo code lives in `sphaira/source/demo/` (+ `include/demo/`). In other modules only `#if DOCS_DEMO` hooks of a few
  lines that call into `demo::`. No behaviour change when OFF.
- Prefer link-time wrapping (`-Wl,--wrap=<libnx fn>`, `__wrap_`/`__real_` in `demo/demo_wrap.cpp`) over hooks: one
  wrapper covers every caller. Wrappers return real results plus the demo ones (`__real_` first), so Eden content stays.
- Demo data is fictional only: no real people, no real accounts, no third-party art. App Store / Themezer / Ownfoil /
  updater replies use the meme titles and simple generated images, not copies of real catalogues.
- Demo code never installs, deletes, writes saves, links accounts or touches NAND; actions on demo items may fail
  with the normal error. It only has to *look* right for the screenshot.
- Tasks that touch `sphaira/` follow the delivery ritual (version bump, CHANGELOG). Build checkpoint closes the phase.
- Shot status: `python docs/site/shotlist.py`. Each task lists the shot ids it unlocks; it is done when those shots
  are recorded (`Rec`) in English and their PNGs checked.

- [x] S.0 **Spike: build switch + one wrapper.** Add `option(DOCS_DEMO "docs screenshot build" OFF)` to
      `sphaira/CMakeLists.txt` (`target_compile_definitions(... DOCS_DEMO=$<BOOL:...>)`, demo sources and
      `target_link_options(sphaira PRIVATE -Wl,--wrap=nsListApplicationRecord)` only when ON) and a `DocsDemo`
      configure/build preset in `CMakePresets.json` (inherits ReleaseWithInstall, `DOCS_DEMO=ON`, output
      `build/DocsDemo/`, nro named `kefir-hub.nro`). `demo/demo_data.cpp`: parse `titles.json` (yyjson) once, cache.
      `demo/demo_wrap.cpp`: `__wrap_nsListApplicationRecord` = real records, then demo ids appended (offset-aware).
      Also check whether the normal build reaches the network in Eden (App Store loads?) and write the answer in
      the CHANGELOG line: it decides S.3. **Done when:** Games shows the six titles (no icons yet is fine);
      `strings build/ReleaseWithInstall/kefir-hub.nro | grep -c __wrap_` → 0.
- [x] S.0b **Focus-free input + every language on one screen** (decided 2026-10-03, after S.0). Eden ignores
      PostMessage keys while its window is not active, and Windows will not let a script activate it, so
      `eden.ps1`/`shoot.ps1` cannot drive the Hub unattended. (1) Input from a file: one `#if DOCS_DEMO` hook where
      `app_frame.cpp` polls the pad (`padGetButtonsDown`): each frame `demo::` reads queued commands from
      `sdmc:/config/kefir/demo/input.txt` (button names as in shots.json, `wait <s>`) and ORs the buttons into
      kdown/kheld; consumed lines are removed. `eden.ps1` `B`/`W` write there instead of PostMessage (`Rec` unchanged).
      (2) Language loop in one Eden launch: command `lang <code>` = `App::SetLanguage` without the restart prompt,
      rebuild the menu stack (labels are cached at construction), replay the current recipe's steps, then write
      `sdmc:/config/kefir/demo/ready` → the PC side takes `Shot` and sends the next `lang`. `shoot.ps1 -Lang uk,en`:
      per shot, open it once, loop all languages, go to the next shot (no Eden restart per language).
      Also: skip the old-forwarder notice in DOCS_DEMO (`NotifyUi`, it shows on every Eden launch, nothing is removed).
      **Done when:** with Eden in the background (user's window in front) `shoot.ps1 -Lang en,uk -Only <one shot>`
      produces both PNGs with correct labels in each language.
- [x] S.1 **Games: names, icons, contents.** Wrap what `title_info.cpp` and the game menu read for a demo id:
      `nsGetApplicationControlData` (NACP built from titles.json: name per language — fill every NACP language slot,
      `uk` name for Ukrainian, `en` for the rest; publisher, display version; JPEG from `icons/`),
      `nsListApplicationContentMetaStatus` (base + updates + `dlc` add-ons, storage from `storage`),
      and the size/occupied-size call used by Game Details. Make `LoadControlManual` skip demo ids (hook) so it does not
      walk ncm. Graph first: `graphify explain "ForEachApplicationRecord"`, `"GetMetaEntries"`, `"ThreadData::Get"`.
      Shots: `games-list`, `games-details`, `games-move-summary`, `cheats-select`, `cheats-files` (cheat .txt files go
      into fixtures `atmosphere/contents/<id>/cheats/`; Build ID: read how cheats_ops gets it and fake it the same way).
- [x] S.2 **Saves and users.** Wrap `fsOpenSaveDataInfoReader` / `fsSaveDataInfoReaderRead` / `...Close`: for
      `FsSaveDataSpaceId_User` append one `FsSaveDataInfo` per titles.json save (uid = Eden profile at `user` index via
      `accountListAllUsers`). Saved backups: write `tools/docs/make_demo_backups.py` that creates backup archives in
      the exact format and folder the Backups tab reads (`save_backup_pub.cpp`, `save_archive_metadata.cpp`) into
      fixtures, three dated backups for one game, two owners for another. `[USER]` once: three Eden profiles with
      fictional names (e.g. Pixel, Kotyk, Guest). Linked / Not linked on the Users grid: find its source
      (`graphify explain` on the users grid draw); wrap if it is one call, else mark `users-list` as `user`.
      Shots: `saves-list`, `saves-backup-options`, `saves-select-backup`, `saves-restore-confirm`, `saves-backup-group`,
      `users-list`, `users-delete-hold`.
- [x] S.3 **Network replies from fixtures.** (Skip parts S.0 found working in Eden.) Online state: wrap the
      `nifm` calls `net.cpp` uses so the header shows Wi-Fi connected with an IP. Download layer: in `download*.cpp`
      one `#if DOCS_DEMO` hook before curl: if `sdmc:/config/kefir/demo/http/<host>/<path>` (POST: `<path>.<fnv1a of
      body>`) exists, return it as the response (status 200, same callbacks), else fail like offline. Fixtures, all
      fictional, minimal JSON shaped after each parser: App Store repo (the meme apps + icons), Themezer list (a few
      generated previews), Kefir/firmware releases newer than current (Updater, changelog), Hub self-update, Ownfoil
      server (shop of the six meme games), translations list, About release notes. Saved Wi-Fi list for `system-tools-wifi`:
      wrap the nifm profile listing `wifi_menu.cpp` uses. Shots: `software-appstore-grid`, `software-appstore-entry`,
      `software-extract-options`, `themes-themezer-grid`, `updater-main`, `updater-changelog`, `updater-firmware-confirm`,
      `updater-downgrade-warning`, `updater-hub-update-prompt`, `cheats-select` (CheatSlips reply; Build ID from S.1), `network-ownfoil-servers`, `network-ownfoil-catalog`,
      `network-ownfoil-install-panel`, `kefir-settings-translate`, `settings-about`, `system-tools-wifi`.
      Never let a demo action download or install for real: Install buttons on demo items may stop at the first prompt.
- [x] S.4 **Demo scenes.** `[demo] scene=<name>` in config.ini (written by `shoot.ps1` from the recipe's `"scene"`).
      After the main menu is up, `demo::StartScene()` pushes the screen in a frozen state; no worker thread, no I/O.
      Install session: a `DemoSession` deriving `InstallSession` (`dbi_menu.hpp`) that fills `m_queue`, `m_log`,
      stats and state from a per-scene table (meme game file names) and never starts a transfer. Mode badges
      (USB 2.0, MTP, FTP): wrap `usbDsGetState` / the speed query where the header reads them. Scenes and shots:
      `install-sd-card-queue-review` (4 packages, one Analysis failed), `install-sd-card-queue-progress` (2 of 4,
      speed graph, log), `install-sd-card-minimized-badge`, `install-sd-card-screensaver`, `install-sd-card-summary`
      (3 installed, 1 failed), `install-mtp-progress`, `network-ftp-progress`, `install-usb-waiting`, `install-usb-queue`,
      `console-transfer-remote-list`, `console-transfer-te-confirm`, `software-extract-options` (ZipExtractBox on a fixture zip), `updater-firmware-confirm` (install prompt), `console-transfer-ip-entry` (keyboard: try Eden's
      software keyboard first). Game card row: wrap `fsDeviceOperatorIsGameCardInserted` and serve the
      `storage: gamecard` title as the card → `install-gamecard-games-row`. Second storage for `file-browser-split`,
      `file-browser-sources`, `settings-sources`: a demo mount named like a USB drive over `sdmc:/config/kefir/demo/usb/`.
- [x] S.5 **Validate fixtures** (host test, real data): `tests/test_demo_fixtures.py` — titles.json parses, ids are
      base ids (`...000`, unique), every icon exists and is a 256x256 JPEG, every `user` index < 3, every http fixture
      parses as JSON. Runs in `tests/run.sh`.
- [x] S.6 Build checkpoint (`ReleaseWithInstall` and `DocsDemo`), then record the recipes for all remaining markers in
      English, mark PC-side shots (`install-mtp-explorer`, `network-ftp-client`, `sharing-mtp-pc`) `user`, retake the
      49 old English shots from the DocsDemo build for one consistent look, then `shoot.ps1 -Lang uk,en`, check every
      PNG, `python tools/docs/sync_site_shots.py`, docs build, commit (docs: no bump). Report `[USER]` leftovers.

---

## Phase N — Nextendo built into Kefir (decided 2026-10-23, updated 2026-10-24)

- [x] Closed 2026-12-14: Nextendo shut down, OpenPak replaces it (v0.14.625, docs/dev/OPENPAK.md). Items below are history.
- [ ] **[USER]** console checks of OpenPak (docs/dev/OPENPAK.md, "Console checks").

Goal: a user who installs Kefir or Kefir Hub gets Nextendo online on emuMMC with no button press.
Source of truth: `NextendoNetwork/Prelude-Nextendo`, pinned to a release tag (latest checked: v4.0.11).
Never track `main`. Formats from that tag: `source/nextendo_hosts.h` (hosts template, `%s` = server IP,
last matching line wins, `add_defaults_to_dns_hosts = 0` in Nextendo mode), `source/nextendo_config.h` (server IPs),
`romfs/sd/atmosphere/**` (ExeFS/NRO patches, browser certs), `source/nextendo_update.h` (per-firmware patch notes).
License PolyForm Shield 1.0.0 (owner agreed): ship `LICENSE` text + `Required Notice: Copyright 2026 Nextendo Network`
in the Hub package and docs.

Facts from the tag (verified):
- Prelude writes `sysmmc.txt` and `emummc.txt` from one template. It never touches `blank_prodinfo_sysmmc`.
- Patches are per firmware build ID. Firmware 22.5.0 and 23.0.1 have their own `ssl`/`bcat` patch files.
- Account Link fallback is refused on HOS >= 23.0.0 (issue #42). This is a firmware guard, not a game guard.
- Prelude does not guarantee online play, and bans are not excluded (its own README says so).

Design rules:
- Hosts go to `atmosphere/hosts/emummc.txt` always. `sysmmc.txt` gets the template only when the sysNAND option is on.
- When Nextendo is switched off the Hub makes no network call for it (no IP refresh, no GitHub request).
- Server IP: embedded snapshot in the Hub; at Hub start try `nextendo_config.h` of the LATEST release (IP only; patches and
  firmware table stay on the pinned tag); on failure keep the snapshot. Prelude itself has no dynamic lookup: its IPs
  are compiled constants that change only with a new NRO, so this refresh copies what a Prelude update would do.
  Never block the UI on the network.
- Never overwrite a `default.txt`, `emummc.txt` or `sysmmc.txt` without our mark (user-owned): back it up to
  `switch/prelude_hosts_backup/` first.
- Patches and certs come from the Kefir build, not from the console network.
- `blank_prodinfo_emummc` is `0` only in Nextendo mode on emuMMC. Build default stays `1` until tested.

- [x] N.0 **Patch 0010 back into the Kefir build** (`Kefirosphere`: `utilities/build_config.json`, `patches/core/0010-*`).
      Was `"10, 14, 15"` in `exclude_patches.core`; now `"14, 15"`. Patch renamed to
      `0010-KEFIR-Block-Nintendo-servers-via-DNS-fallback.patch`. The fallback (`*nintendo*` -> `127.0.0.1`) runs when
      emuMMC is active, or when the selected hosts file carries the Nextendo mark (first line
      `NEXTENDO NETWORK - Atmosphere DNS-MITM`): no separate flag file. Hosts rules keep priority. Exceptions:
      `ctest.cdn.nintendo.net` and `*d4c.nintendo.net`. Prelude leaves d4c on the real DNS on purpose (nim keeps a
      persistent flag, a phantom "update required" popup, when it is blocked); this is the likely reason the old patch
      clashed with Prelude. The default telemetry block (`add_defaults_to_dns_hosts`) goes with the fallback: emuMMC or
      a Nextendo hosts file. Plain sysNAND (Semi-stock, official online) is left without it (decided 2026-10-27;
      known cost of the block elsewhere: the NSO applet profile-icon page can hang).
      **Done when:** the changed file compiles with the Atmosphere flags and `-Werror` in WSL (checked; a full
      `ams_mitm` link was not run). **[USER]** boot check on an old and on a current firmware;
      with `enable_dns_mitm_debug_log` look for Nintendo names that get blocked but should not.
- [x] N.1 **Pure rules** (`nextendo_hosts.hpp` + `tests/test_nextendo_hosts.cpp`): build hosts text from template + IP;
      detect our file by the mark; decide apply / up to date / user file (back up first); parse server IPs from
      `nextendo_config.h` text; fall back to the embedded snapshot. Use the real template from tag v4.0.11.
      **Done when:** host test covers own file, user file, empty file, bad IP, garbage config text.
      Done 2026-10-28: the template is extracted from `nextendo_hosts_build()` in `source/nextendo_apply.c` of the tag by
      `Kefirosphere/utilities/nextendo_extract.py` (placeholders `{IP}`, `{IP_NNCS2}`; byte-identical to the C output,
      checked by compiling the real function) into `sphaira/include/nextendo_snapshot.hpp`. Telemetry lines in the
      template go to the Nextendo sink, not to 127.0.0.1 (NSO applet waits for an answer). The Hub also keeps the mark
      Prelude uses, so both tools recognise each other's file.
- [x] N.2 **Apply at Hub start** (`nextendo_plan.hpp` pure steps + `nextendo_apply.cpp`, called in `app_startup.cpp`
      right after the emuMMC check): in the emuMMC write `emummc.txt` if stale, `blank_prodinfo_emummc=0`,
      `enable_dns_mitm=1`, `add_defaults_to_dns_hosts=0`. Off, or firmware outside the table: remove only our
      files, restore backups, `blank_prodinfo_emummc=1`, `add_defaults_to_dns_hosts=1`. A user file is backed up to
      `switch/prelude_hosts_backup/` first (same folder Prelude uses). `enable_device_cert_fallback` belongs to Account
      Link (N.6), NOT to the baseline: corrected 2026-10-28 after reading `nextendo_apply.c`.
      **Open (N.2d):** IP refresh from the latest release on a worker thread (touches the file only when the IP changed).
- [ ] N.2b **sysNAND option** (Semi-stock only). Visible in the Nextendo directory only when Semi-stock is active
      (emuMMC disabled and `/config/semistock/emummc.ini.bkp` exists). Default off. Enable: write `sysmmc.txt`
      from the template (its mark switches the dns_mitm fallback on, see N.0), ensure `blank_prodinfo_sysmmc=0` and
      `add_defaults_to_dns_hosts=0`, restart. Disable: remove our hosts, restore the user's backup. The Hub NEVER
      writes `blank_prodinfo_sysmmc=1`: Semi-stock owns that key (its package sets 0 when on, restores the backup when
      off), and writing 1 would break the official online. Leaving Semi-stock (back in the emuMMC) removes our
      `sysmmc.txt` and clears the setting. Shows a risk warning before enabling (no PRODINFO protection; eShop may
      stop). Done in code 2026-10-28 (plan steps + Nextendo page).
- [x] N.2c **Firmware guard.** Hub reads HOS version (libnx `hosversionGet`). Option is refused, and reset to off,
      when the firmware is not in the table shipped with the pinned tag (22.5.0, 23.0.1 at v4.0.11). Unknown
      firmware: refuse, do not guess. The guard applies to the emuMMC default too: on any other firmware Nextendo is
      switched off (`blank_prodinfo_emummc=1`, our hosts removed) and the directory shows: "Nextendo needs system
      firmware 22.5.0 or 23.0.1 until Kefir Hub is updated". Release rule: a new Prelude tag is checked by hand,
      its patches are added to the Kefir build, the firmware table is updated, then the pinned tag is raised.
      Done in code 2026-10-28: `kSupportedFirmware` in `nextendo_hosts.hpp`, used by `MakePlan` (inactive firmware =
      hosts removed, PRODINFO blanked again, patches stashed).
- [~] N.3 **Nextendo directory** in the Kefir settings (`settings_kefir.cpp`, folder item). Items mirror the
      standalone Nextendo app: mode status, emuMMC toggle (N.2), sysNAND toggle (N.2b, Semi-stock only),
      server IP and last refresh (no server choice: the alternative IP in Prelude is a hidden developer switch labelled
      "Local", do not expose it), news, games (N.4),
      firmware and version info, license notice, link to the wiki page.
      Warning on the directory screen: Nextendo needs the latest system software the pinned tag supports.
      Show that version (23.0.1 at v4.0.11) and the installed firmware; warn when they differ.
      Done 2026-10-28 (`settings_nextendo.cpp`): status, emuMMC toggle, sysNAND toggle (Semi-stock only), firmware,
      server, release and license notice. Left: games (N.4), news, wiki link.
- [ ] N.4 **Games screen** (inside the Nextendo directory). Data: game list and per-game patch build IDs from the pinned
      tag (`romfs/sd/atmosphere/exefs_patches/*`, README "Online games" section). Embedded snapshot + remote refresh,
      same rule as N.1. Per game show: supported, patch files present for the installed build, "game updated, wait
      for new Prelude". Do NOT show "online works": the console cannot prove it without a network test. Label the
      list "patches shipped in this build". Limit: per-game installers (MK8 flags, BCAT, SSBU mod) are not in this step.
- [x] N.5 **Kefir build** (`Kefirosphere/utilities/fetch_tools.py`, tag pinned in `tools_config.json`): fetch the
      source zip of the pinned tag, extract `romfs/sd/atmosphere/**` into the Kefir template, generate the baseline
      `emummc.txt`, add `LICENSE` + Required Notice. `update.te`: keep patches across updates, drop
      `bootloader/ini/atmostock.ini`. `blank_prodinfo_emummc` ships as `1`.
      Done 2026-10-28 in `Kefirosphere/utilities` (`fetch_tools.py` + `tools_config.json` + `nextendo_extract.py`): the baseline
      `emummc.txt` is generated from the pinned tag; the game patch folders get the prefix `nextendo_` (rule
      `prefix_dirs`) so Semi-stock can move them with one wildcard. `update.te` needs no change: it deletes `exefs_patches` and
      recopies the new release (which carries the patches); the Hub re-stashes them on start when Nextendo is off; `atmostock.ini`
      stays (hekate entry with the popup, N.5c).
      **Superseded 2026-10-29 by N.8:** the Kefir build no longer carries anything of Prelude; the Hub does.
- [x] N.5b **Semi-stock** (`switch/.packages/package.ini`, `config/sphaira/packages/package.ini` in `_kefir`,
      `config/semistock/restore.te`): on = move what Nextendo adds to `/config/semistock/nextendo/` (the game patch
      folders in `exefs_patches/`, `nextendo_bcat_signature`, `contents/0100000000000803`). Do NOT move
      `exefs_patches/disable_ca_verification` and `nro_patches/disable_browser_ca_verification`: Kefir already ships them
      for everyone (checked 2026-10-27: 29 of 30 files identical). Set the cert fallback to 0, leave the sysNAND option to the user. off or `restore.te` = move back and force N.2b off.
      Done 2026-10-28: both `package.ini` files in `_kefir` move `exefs_patches/nextendo_*` and
      `contents/0100000000000803` to `/config/semistock/nextendo/` (on) and back (off), using Ultrahand wildcard `move`.
      The Hub does the same on start (`StashPatches` / `UnstashPatches` steps): patches are live only while Nextendo
      is active, so the sysNAND option brings them back and a missed `restore.te` is repaired. `restore.te` itself
      is unchanged. **[USER]** check the wildcard move on a console.
- [x] N.5c **Hekate popup for the legacy Semi-stock entry** (`Kefirosphere/patches/hekate/0007-*`, Nyx GUI).
      New optional ini key (for example `popup=bootloader/res/semistock_moved.txt`). In `_launch_more_cfg_action`
      (`nyx/nyx_gui/frontend/gui.c`) show an `lv_mbox` with that text and one OK button, and do not boot. The text
      says where Semi-stock is now (Ultrahand / Sphaira, Semi-Stock Status) and how to switch it on. Set the key in
      `bootloader/ini/atmostock.ini`; keep the entry name. Text in English, short. **[USER]** check in Nyx on a console.
- [-] N.6 ~~Account Link~~ dropped 2026-10-29: the Prelude fallback (`network_mitm` 4200000000000666) only fixes 0x167B
      with a blank PRODINFO; Kefir uses the real PRODINFO in Nextendo mode, the binary aborts the boot on HOS >= 23.0.0
      (Prelude issue #42), and it is not built from source. Per-game installers stay out of scope.
- [x] N.8 **Prelude releases reach users with no human step** (decided 2026-10-29). The Hub carries the patch files
      in its romfs (`assets/romfs/nextendo/sd/`, list `kPatchFiles`) with every folder named `nextendo_*`, and writes
      or deletes them in `Reconcile` (`InstallPatches` / `RemovePatches` / `DropStash`). The firmware list is gone:
      the Hub reads the ssl build ID (pm:dmnt + ldr:dmnt) and looks for its IPS in `nextendo_disable_ca_verification`.
      `tools/nextendo/sync.py` (strict checks instead of a review) + `.github/workflows/prelude-sync.yml` (daily: sync,
      tests, NRO, commit, release, Telegram + issue mention). `update.te` keeps `nextendo_*`; Semi-stock also moves
      `nro_patches/nextendo_*`. Kefirosphere: the Prelude rule in `fetch_tools.py` is removed.
      **[USER]** repo secrets `TELEGRAM_BOT_TOKEN`, `TELEGRAM_CHAT_ID`; merge to master + push; one dry run.
      **[USER]** console: ssl build ID shown on the Nextendo page (ldr:dmnt allowed), patches written, `update.te` keeps them.
- [x] N.9 **Nextendo is off by default** (owner, 2026-10-31). `nextendo/emu_enabled` defaults to false: a fresh Hub writes nothing to the card; a choice the user stored is never overwritten. The tri-state switch and the status lamp are built in a separate Hub session.
- [ ] N.7 Build checkpoint, docs per `update-docs` skill (EN + UK wiki, license notice, firmware table), `[USER]` leftovers.

[USER] checks (hardware):
- emuMMC: Nextendo on, one game online (e.g. Mario Kart 8 Deluxe), account login.
- Semi-stock: sysNAND option on/off, eShop and official online state before and after.
- Restore: Semi-stock off, emuMMC returns to Nextendo, files restored.
- Kefir update: patches still present afterwards.
- Traffic (router or Pi-hole): in Nextendo mode no calls to `*.nintendo.net` except the `ctest` and `d4c` exceptions.

---

## Phase E — emulator tools and console-to-console games (decided 2026-10-29)
- [x] E.1 **Download BIOS** from https://github.com/Abdess/retrobios/tree/main/bios. Scraping (box art) is not
      needed: Tico and RetroArch have it. The Hub finds which emulators are installed (RetroArch and its cores,
      Tico, standalone emulators from the Homebrew App Store that need a BIOS: list them first). Buttons:
      on the Tico page, the RetroArch page and each standalone emulator page: "Download BIOS"; in Tools: one
      line per installed emulator, "Download BIOS for RetroArch", "Download BIOS for Tico", ... On press ask:
      all BIOS files this emulator can use, or only those for the installed cores. Files go where that
      emulator looks for them. Check the repo licence/terms before shipping; list the BIOS paths per emulator.
- [ ] E.2 **Games console to console by cable, with no setup.** Connect two consoles with a USB cable; on one
      choose a game and "Send"; on the other a popup asks "Receive this game?" (name, size, components) with
      Accept / Decline, without opening any menu first. First check what works today (Console Transfer, USB
      Switch-to-Switch) and list the steps the user has to make now; then remove them. **[USER]** test with two consoles.
- [x] E.3 **ROM library downloader** (as HaulNX, https://github.com/digdat0/HaulNX, added 2026-10-30): the user
      gives archive.org item IDs (and optional archive.org keys); the Hub downloads the files per console into
      `sd:/roms/<console>/`, extracts archives, verifies MD5, resumes after Wi-Fi drops, skips files already on SD,
      shows size + free space before the download. No ROM sources shipped in the Hub. Reuse the existing download
      queue and the App Store page style; the HaulNX 53-console folder names are the library layout.

---

## Phase Z — compressed games through the hacBrewPackLZ engine (decided 2026-11-06, resumed 2026-11-30)
Engine pinned to v1.5.6 (`5e0fcdc5a9`, `sphaira/cmake/hbp`) since v0.14.468; author agreed to relicense.
Design + thread findings: https://claude.ai/artifact/6ZyH6sWnYzsr37qZxkptMk
Phase-2 code (setting, `compress_policy.hpp`, `yati_compress.cpp`, test) is parked in `scratch/hbp-phase2/`.
- [x] Z.1 **Compress game** in Game Actions: estimate (size now / after / saved), confirm with the update warning, replace.
- [x] Z.2 Re-pin the engine (1.5.6) + pre-checks: firmware 12+, prod.keys (dump offer), free space (v0.14.468).
- [ ] Z.3 **Several games at once**: multi-select in the games list, compressed one after another, one summary at the end.
- [ ] Z.4 After a compress, run the patch launch-version reset (`ResetPatchLaunchRequiredVersion`, as yati does after a
      patch): the "update required" prompt is most likely the game asking for its update (some languages say "system").
- [ ] Z.5 **Compress on install** setting (Off default / Only merged repacks / Everything, asks first), compressing ONCE at
      session end: file queue end, DBI backend last file, MTP screen left or "Compress now"; pending list on SD.
- [ ] Z.6 An update for a base compressed by us (decided 2026-11-30; replaces "block + pick the original").
      Engine 1.5 merges an update into the game when the game is compressed again (port app-level
      `judgeUpdateOver` + `rebuiltHere` from the engine's app_help.cpp first). On the console, one question:
      "This game is compressed; this update does not go on it as it is":
      (1) **Send it with the original game**: base + update installed, compressed again at session end;
      (2) **Rebuild the game with the update**: needs ~game now + update + 2% (greyed out with "free N" when short);
      (3) **Skip this update**. No (2) for a pre-1.5 copy or a game its makers compressed.
      MTP: refuse the file on the first write (title id from the NSP's first bytes), show the question, remember the
      answer for this title for the session; the next send of the same update is then accepted (2, put on the
      "merge after session" list on SD, the Z.5 list) or refused quietly with a notice (3). Pausing the USB transfer while
      asking is not used: Windows' patience with a stalled transfer is unknown (test later if the resend is a bother).
      File queue / DBI backend: ask before the install. If a merge fails, delete the update (the game starts again) and
      say it needs the original. Fix the old warning "Official updates do not install over a compressed game".
- [ ] Z.7 Thread fixes: keys-too-old text, < 5 % gain warning (Back default; auto modes skip), temp space shown and checked.
- [ ] Z.8 **[USER]** console check: game without update, base + update, frequent-save game, game with DLC, power cut.

## Phase M — ModKitNX built into Kefir Hub (planned 2026-11-10, NOT STARTED: decide before M1)
Source: https://github.com/qret/ModKitNX (GPL-3.0-or-later; game module nxredirect GPL-2.0, shipped as romfs files).
Runs a game made for a newer firmware on the console's firmware: sdk swap + nxredirect module + main.npdm rights.
Design, UX mockups, risks: https://claude.ai/artifact/MH7JWqCfMtUhsQZn9GEMj7 (`scratch/modkitnx/modkitnx-plan.html`).
UX rule: Hub decides what ModKitNX asks (sdk choice, plan, debug toggle); the user sees one sentence and one button.
Decided: no ZBIC unpack writes (Kefir firmware/AMS reads ZBIC); title mode is fine; mods without LayeredFS later (M5);
the code is a pinned copy of the ModKitNX repository; nothing to undo or ask after a firmware update.
Open: after install, ask with one box vs adapt silently with a notice.
- [ ] M0 Check with the author: `plan_install` forces `zbic_fix` when the sdk is swapped (`core/src/install.cpp:344`).
      Is the unpacked main needed with a swapped sdk on AMS ≥ 1.12? The answer decides whether M1 can drop the unpack.
- [ ] M1 Core in Hub, no UI: pinned copy of `core/` + `romfs/modules/`, nlohmann/json, core host tests in `tests/run.sh`.
      ZBIC stays readable in memory (NSO symbols, sdk harvest); only the unpack writes go (if M0 allows).
- [ ] M2 One free function: game state (needed / done / stale after a game update / not needed) and adapt / remove.
      Exefs read without prod.keys (ModKitNX `platform/exefs_raw`, compare with `title_info.cpp`). sdk picked
      automatically: SD → harvest from installed games → download from our sdk repository (M2a).
      `decideGameActions` ported to a header with a host test.
- [ ] M2a sdk repository: a list (version → URL + sha256) that Hub reads; Hub downloads only the sdk the core recommends
      for this firmware, checks sha256 and saves it next to the found ones. Repository host and contents: decide first.
- [ ] M3 Touch points: install end (replace the "update firmware" box), `LaunchEntry` check, games-list badge
      (cached state), "Firmware" row on Game Details. i18n in `en.json`; docs per `update-docs`.
- [ ] M4 "Game does not start?": debug module → one launch → plain-words report → zip → plain module back.
      After a firmware update Hub does nothing and asks nothing: an older sdk keeps working on a newer firmware.
      The core verdict `swapped_unneeded` is not shown to the user.
- [ ] M5 Mods without LayeredFS (decide later).
- [ ] M6 **[USER]** console check: SiN Reloaded, Well Dweller, a game update after adapting, an adapted game still
      starts after a firmware update.

## Phase MI — install an unpacked archive as a mod (decided 2026-12-04, NOT STARTED)
Report: a 2.7 GB TOTK mod zip (TKMM export: `exefs/` + `RomfsLiteEX/TKMM001..013`, no TID folder). Design notes:
`side-session-notes/.../kefir-hub-mod-manager.md` (session of 2026-12-04). Switch 1 first; Switch 2 kaiHEN later.
- [ ] MI1 After Extract: detect a mod layout (`exefs/`, `romfs/`, `RomfsLiteEX/`, `<TID>/`, `atmosphere/contents/<TID>/`).
      TID from `exefs/main.npdm`: META, ACI0 offset/size at 0x70, program id u64 at ACI0+0x10 (checked on the
      report archive: 0100F2C0115B6000). Pure parser in a header + host test.
- [ ] MI2 No TID found: list of installed games to pick from. After the pick or the auto-detect, always a second box:
      "Are you sure you want to install this mod for <game>?" (owner: guard against a random tap).
- [ ] MI3 A mod is already there: offer to disable it, never delete: rename `atmosphere/contents/<TID>` to
      `<TID>_disabled` (taken: `_disabled_2`, `_3` ...). Check in Atmosphère source that a suffixed folder is ignored
      (contents lookup by exact id, boot2 takes 16-hex names only).
- [ ] MI4 Install = rename the extracted folder into `atmosphere/contents/<TID>/` (same card: instant); write
      `kefir-mod.ini` there (name = archive stem, source archive, date) so a later mod manager can list and re-enable mods.
- [ ] MI5 Later: mod manager (library, enable/disable, conflicts by file lists), Switch 2 `sdmc:/kaihen/layeredfs/<TID>/`.
- [ ] MI6 **[USER]** console check: the TOTK pack, a pack with a TID folder, a second mod over an installed one.
- [x] MI7 (owner, 2026-12-29, v0.14.871) Switch 2: tick list of mod places (kaiHEN, NX2 Flow, N Launcher, NX2
      Relink, BreRun), releases packed for the loaders, folder sync entries for the chosen places.
      **[USER]** console check of each place.

---

## Phase MV — a mod must match the game version (owner, 2026-12-14, NOT STARTED)
Case: a TOTK pack merged for 1.2.x, game 1.4.3. 19 of its 21 `.Product.NNN` files have names the game never reads
(RSDB and ResourceSizeTable 121 vs 143, GameDataList 110 vs 140). The clean game starts, with the pack it crashes.
The number is not always the version without periods, so compare against the game's real file names.
- [ ] MV1 Pure check: mod file list + game romfs file list → `<stem>.Product.NNN.<ext>` files whose stem the game
      has under another number. Header + host test.
- [ ] MV2 Read the installed game's romfs file names on the console. Run MV1 when a mod is installed or enabled and
      after a game update; warn in plain words, naming both versions.
- [ ] MV3 `kefir-mod.ini` (MI4): keep the game version at install and the version the mod was made for; show both.
- [ ] MV4 **[USER]** console check.

No mod merging or rebuilding in the Hub (owner, 2026-12-14): it works for TOTK only, and TKMM already does it on a PC
and on the Switch (TKMM-NX).

---

## Phase FP — port Fire (upstream sphaira) 1.1.2–1.1.4 (owner, 2026-12-17)
Port the function, not upstream's code; keep ours where ours is better. Analysis: scratchpad `fire/1-6*.md`,
summary in the "Fire 1.1.4 port" artifact. Each step: grep that every upstream symbol it uses exists here.
Batch 1 — safe fixes (no owner decision):
- [x] FP1 Forwarder romfs with 3+ files (9a554f29); meta NCA size (84f3197b) at all reader sites.
- [x] FP2 Key generations 0x15–0x17 (ff53f91e); title language entry first (ada9b9d7); display version in NSP names (988efb79).
- [x] FP3 Install: NCZ zstd OOM result + applet hint (63266afe, ac8a6dfd); install not failed once installed (674b8ab2);
      install to NAND without microSD (c08a581d); error hints for signatures/tickets/microSD (1fb42f9d), in `ShouldShowIssue`.
- [x] FP4 libhaze: BigFile on the SendObjectInfo path (ec909022) as one `haze_patch_once` step; SMB mount name buffer (65d49f6a);
      en.json "Create nested folder".
- [x] FP5 Build checkpoint (`test-build`).
- [x] FP6 Ownfoil queue: one key per file (d91289f4); WebDAV getlastmodified dates (ff880e14); lazy theme list (fb7050e1).
- [x] FP7 Text viewer: in-file search, mixed line breaks, extensions jsonc/diz/cht/pchtxt/ssa (1efe385d).
- [x] FP8 nanovg: one uniform upload per frame + uniform size bug; clear to theme background (f75dd5a1 A, B).
- [x] FP9 Build checkpoint.
Batch 2 — features (owner decisions 2026-12-17):
- [x] FP10 libhaze: object heap grows on demand (~28 000 objects limit), folder rename fix — new `haze_patch_once` steps.
- [x] FP11 Idle 30 fps after 500 ms without input (always on); free-function module + host test (f75dd5a1 D).
- [x] FP12 Keep awake while a job runs: every long job (extract, install, copy, dump, download) holds an
      `App::SetAutoSleepDisabled` reference; menus let the console sleep. No menu option (owner).
- [x] FP13 i18n zstd-compressed in romfs + build-time language index; start reads one language (15d53ead).
- [x] FP14 Switch 2 style cursor (option, off by default) + built-in Switch 2 Dark/Light themes (3ac3bb48, 795c157a).
- [ ] FP15 Build checkpoint (Switch 1 + Switch 2).
- [ ] FP16 Collections: our homebrew folders also hold installed games (title ids), covers kept.
- [ ] FP17 hbl32 full: blob + 32-bit forwarders, launch over a game (R) and from the Hub icon programs, update offer,
      save forwarder as NSP, exefs32 cleanup, faster homebrew scan. Not on Switch 2 / Album. Build checkpoint.
- [ ] FP18 Media player built into the NRO on both consoles (owner, 2026-12-17: no plugin file, no loader, no
      host_symbols ABI). Take upstream's plugin core (demux, decode, libass subtitles, tracks, chapters, speed,
      thumbnails) as ordinary sources linked statically. Switch 1: nvtegra hardware decode, deko3d draw as upstream.
      Switch 2: CPU decode, frames through nanovg/GLES. Our player UI (≤600-line files), resume position.
      Replaces video_menu.cpp; KaiPlayer stays for music only if the core cannot play a format it plays.
      Measure NRO size and applet free memory before/after (code is resident all the time).
      Owner test on Switch 2, v0.14.670 (2026-12-17): FLAC/MP3 play; AVI (MPEG-4 ASP 1280x720 / SP 800x600, mp3)
      and a MOV lag although MPEG-4 is cheap on CPU, so the cause is our pipeline (one thread reads, decodes,
      sws-converts to RGBA and feeds audio), not missing hardware decode. Needs: separate demux/decode/audio threads,
      YUV textures + shader instead of RGBA sws, frame drop when late; probe NVDEC under kaiHEN on Switch 2.
      UI: on-screen controls (pause, seek bar, +-10 s, tracks, info). File browser: Properties shows codec,
      resolution, bitrate, duration, audio; hide "Play with NX-MP" on Switch 2 (and when NX-MP is absent);
      group the video file options. (Done v0.14.693–694, Properties on Switch 2 only.)
      Measured v0.14.695 (AVI, Switch 2): decode 4 ms/s, sws 12 ms/s, read 7 ms/s, audio wait ~1000 ms/s; per second
      3 frames shown, 22 dropped as late. Cause: one thread; the AVI stores sound ~0.5 s ahead of the picture, the
      thread blocks on the audio buffer, the picture arrives late and is dropped. Fix = upstream core (demux queue,
      separate audio and video threads), not hardware decode.
      Owner controls (2026-12-17), mobile-player style: a tap / A on the video shows an overlay (top: title, back;
      bottom: seek bar with times, play/pause, audio track, subtitles, aspect, settings), hides by itself.
      D-pad left/right: seek 5 s, repeats while held. Left stick: smooth scrub, speed by tilt. X / Y: audio track /
      subtitles. D-pad up/down: volume. Right stick up/down: screen brightness. Resume from the last position.
      Switch 2 base (owner, 2026-12-17): KaiVideo (github.com/mizuiroame/kaivideo, MIT, v1.18) — hardware
      H.264/VP9/AV1/VP8 through libounce videoDecoder*, CPU for the rest, separate threads, tracks, styled
      subtitles, resume, speed, Playback list. Its own browser lists only mp4/m4v/mkv/webm/ts (owner saw AVI, MOV,
      WMV missing): ours opens every container our FFmpeg reads. Take its engine + copy its player UI in nanovg,
      owner's controls win where they differ (its up/down = Playback list / stats). No network/Jellyfin/Plex/IPTV.
      Switch 1 keeps the Fire core plan (nvtegra) with the same UI.
      Owner, later the same day: engine port ON HOLD (its gain on the problem files is unproven). Fix OUR player
      (audio in its own thread, packet queues), copy KaiVideo's player UI, plus: a watched-progress strip under
      the file name in the file browser (as KaiVideo's Files list), and playback from network folders (SMB,
      WebDAV, FTP, NFS that the file browser already mounts).
- [ ] FP19 Media library with TMDb (our key baked into the NRO), SMB reconnect + read-ahead. Build checkpoint.
- [ ] FP21 From 1.0.9..1.1.2 (verify pass): [DONE v0.14.690] Ownfoil "Installing/Waiting" badge on catalog cards (6056a425, on top of FP6);
      [SEEDED v0.14.691, 598 keys; run the tool, then add hu to languages.json and the test count] Hungarian UI language via tools/i18n-translate (fdc723b4, upstream hu.json only as a seed);
      Switch 2 CPU boost as a free-function module, only after a Switch 2 test (e7a95f6c; our app.hpp comment says the opposite).
- [ ] FP20 **[USER]** console checks for FP1–FP21.

## Phase FQ — port Fire 1.1.5–1.1.6 (NaGaa95/sphaira) and the two-pane file manager (owner, 2026-12-24)
Function, not code. Budget: 4 batches, at most 5 commits each, one `test-build` for both consoles per batch.
Skipped on purpose: Xenosphere Low39 (Kefir's kernel patches give the low window only to Autorun's own program ID), applet prompt for 32-bit homebrew (we have it), WebDAV pause fix
(our callbacks block, they do not pause), Fire's media library / SteamGridDB / games mount details, FRCA/ES419/PTBR (we have them),
save backup closes, swkbdClose, usb aligned deleter (ours are right already).
Batch 1 — a failed copy must not look like a success (data loss):
- [x] FQ1 [DONE v0.14.767] `fs::File::Close` returns the error; `CopyFile` and the unzip path return it. A transfer whose source ends early is an
      error, and its threads always wake up.
- [x] FQ2 [DONE v0.14.769] Paste: same file / folder into itself is refused, rename errors are shown, Replace never deletes the only copy.
- [x] FQ3 [DONE v0.14.769] Zip: free name instead of overwrite, zip64, close errors, a failed zip is deleted, the zip never holds itself.
- [x] FQ4 [DONE v0.14.769] List position after delete/rename/zip; the selection of the other panel is kept.
Batch 2 — network:
- [x] FQ5 [DONE v0.14.770] Upload to WebDAV/FTP/HTTP: the tail is sent, the size is known, errors reach the user; empty files; resume offset; url port.
- [x] FQ6 [DONE v0.14.771] No login or api key in the log (one place: the log writer).
Batch 3 — file manager:
- [x] FQ7 [DONE v0.14.773] The source list is built in one function (no behaviour change).
- [x] FQ8 [DONE v0.14.773] Sources panel, a quarter of the screen: name (scrolls), free/total. Only with a source besides the microSD card.
- [x] FQ9 [DONE v0.14.773] Two panels: copy/move goes straight to the other panel; the sources open on demand; a button gives both panels one address.
Batch 4 — the rest:
- [x] FQ10 [DONE v0.14.774] Title cache is refreshed after install and delete.
- [x] FQ11 [DONE v0.14.774] Install works without the eticket device key; `ncm::DeleteKey` when the content is already gone.
- [x] FQ12 [DONE v0.14.774] Small: gamecard "Next" range, appstore `info.json` last, nxlink accept, low-speed timeout, recursive delete for stdio.
- [x] FQ13 [DONE v0.14.789] Switch 2: usb:hs stays closed, as in Fire ("every later program then hangs until a reboot", its CMakeLists.txt). The older note "USB storage works on Switch 2 since v0.14.481" had no log behind it.
- [x] FQ14 [DONE v0.14.775] nanovg out-of-memory: no abort, failed uploads are retried. Own commit.
- [x] FQ15 [DONE v0.14.776] hbl32 0.5.3 blob from Fire 1.1.5. Own commit.
- [x] FQ17 [DONE v0.14.778] Xenosphere layouts for 32-bit homebrew (`vita32`, `ctr32`, `big32`): the NRO's "XEN0" record picks the NPDM name; Kefirosphere core 0029–0036 has the kernel side.
- [x] FQ18 [DONE v0.14.779] The error box closes with B and by touch; a launch path or argument line longer than the loader's buffer is an error.
- [x] FQ19 [DONE v0.14.784] Themezer asks for a failed page again, a video in the browser can be moved (HTTP Range), a ZIP entry larger than memory is streamed. FTP already retried a busy port (v0.14.526).
- [ ] FQ16 **[USER]** console checks for FQ1–FQ15, FQ17–FQ19.

## Phase FR — port Fire 1.1.7 (NaGaa95/sphaira, 2026-12-29)
Function, not code. Budget: 2 commits, one build of both consoles.
Skipped on purpose: delete saves (ours makes a copy first), kaiHEN reload itself (since v0.14.579), Spanish texts (we have our own), plugins, the Switch 2 start-up
guard for USB drives (v0.14.789 removed the cause of that hang), "show system files" and "ignore hibernation" options.
- [x] FR1 USB drives: Fire's libusbhsfs fixes (unplug during a copy, partitions after the first on GPT, NTFS), our fix for the hang on exit, one place for the mount flags.
- [x] FR2 Video: a jump in .ts, .m2ts, .mpg and .vob starts at a key frame.
- [x] FR3 Switch 2: the player threads use every core, right colours, turned phone videos; HOME is blocked during a kaiHEN reload, with a time limit.
- [x] FR4 [DONE v0.14.873] NAND partitions over MTP and FTP, read-only, off by default.
- [x] FR5 [DONE v0.14.874] Hardware video decoding on Switch 2: H.264, VP8, VP9 to 1080p60, AV1 to 4K; else the CPU as before.
- [x] FR6 [DONE v0.14.875] Switch 2 USB drives: transfers of 256 KB, recovery after an error, up to four drives.
- [ ] FR7 **[USER]** console checks for FR1–FR6.

## Phase FS — 3DS, GameCube, Wii and Vita games from the Hub (2026-12-30)
- [x] FS1 [DONE v0.14.892] Associations: Toronja (3DS), Cachalote (GameCube, Wii).
- [ ] FS2 Cachalote as a module: offered even when absent; asks, downloads the release zip, installs, starts the game; Updater keeps it current; no Homebrew tile.
- [ ] FS3 PS Vita list from `/switch/vista/vita/ux0/app/`: mockup first. Vista RC13 takes the title ID from `.launch_request`, not from argv.
- [ ] FS4 **[USER]** console checks for FS1.

---

## Not to do (from audit)
- No refactor of `App`; no new abstractions, registries, interfaces with one implementation.
- No file splits for their own sake; the 600-line cap is already met.
- No line cap on i18n JSON, tables, embedded HTML.
- No `git push`, no `--force`, no worktrees. Deleting junk is fine.
