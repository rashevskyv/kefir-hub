# CHANGELOG

Newest first. One heading per version; add 1-3 lines per delivery (see AGENTS.md).

## v0.15.004 — Translation page: no update request for an old game
"Request an update" is gone when the game is older than a version the translation is made for (report #108, Hogwarts v0: the build without an update number made the check pass).
host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending.

## v0.15.003 — Translation page: "update the game", update number on its own line
An older game now reads "Update the game to the required version." The "(vN)" number of both game versions is on a second line and no longer cut off.
host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending.

## v0.15.002 — Game translations: download all, update all, install queue
+ menu: "Download all translations", "Update all translations", "Install queue". Translations wait in the queue instead of "Another transfer is in progress". "Request an update" also shows for "Your game has another version" and for a game between two archives.
host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending.

## v0.15.001 — Console Transfer: saves go with the game, mods and saves also over the USB cable
Saves are parts of a game in "What to send": alone or with the game, over Wi-Fi and over the cable; the cable also carries mods now. The receiver asks once per user who gets the saves, asks before it replaces a save (the old one goes to the backups), and shows one summary; a save with no place stays in the backups. Both consoles need this version for mods and saves over the cable.
host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending (send only a save; a game with mods and saves over Wi-Fi and the cable, both receivers; replace and keep; pull the cable in the middle; cable speed with read-ahead; a game update by cable to Switch 2)

## v0.15.000 — Back: closing the keyboard, "Choose what to send" and "Install to selected" keep their menu
Closing the keyboard opened from a + menu row leaves the menu open on that row; B on the game's parts list returns to Options; on Switch 2, B on the game list after "Install to selected" returns to the ticks. Lists that are rebuilt (sort, folders) jump to the cursor as before, they do not slide.
host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending (+ → Rename → close the keyboard; Console Transfer → + → Choose what to send → B)

## v0.14.999 — Back returns to the menu you came from; the list scrolls smoothly after X
Back from anything opened in a + menu (Dump, Tools, a dialog, a page) returns to that menu, on the same row; using it still closes the menus. X at the bottom of a list, a header passed over in a side menu and L/R in Settings now scroll instead of jumping.
host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending (+ menus: Back from Dump, Tools, dialogs; X at the bottom of a list)

## v0.14.998 — Send game update works over a USB cable, also from a Switch 1 to a Switch 2
Send game update and Receive game update ask for Wi-Fi or USB cable. On Switch 2 the update is read straight from the cable by the system installer: one question, then a progress bar. The game must be installed there and the console must be on a network.
host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending (update of an installed game over the cable: speed, cancel, cable pulled out)

## v0.14.997 — Console Transfer: a clearer Send menu, no address to type, read-ahead on the USB cable
Send installed games: A or X marks a game, Y marks all, + opens the menu (send, or choose what to send). In the list of parts A or X marks a part and the Send row at the bottom sends. Receive over Wi-Fi finds the other console by itself (games, files, game update); an address is the last resort.
The USB sender reads the next 4 MiB from the card while the cable works.
host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending (marks and parts list; receive without an address; speed of a large game over the cable)

## v0.14.996 — the lists of translations are read again only after a change; the games list sees mods from MTP
No more 5 minutes: the Hub keeps the lists of EmuRadar and SWUK until something is installed (game, add-on, port, app, mod) or a computer writes to the card (MTP, FTP, web). Tools › Games reads the games, mods and files again on screen, a second after the copy or install box closes (not while games are ticked).
Game translations has Options (+): Update translations and Refresh the list.
host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending (copy a mod over MTP with the games list open; Refresh the list and Update translations)

## v0.14.995 — the lists of translations are kept for 5 minutes
Every opening of a translations page asked EmuRadar and SWUK again. One run of the Hub now keeps their lists for 5 minutes; the installed games are still read each time. A site that did not answer is asked again. X Refresh in the Apps tab, Check for a new version and a failed download of a translation ask both at once.
A game's folder in /atmosphere/contents is no module's: a lock there keeps the old message (0.14.994 named modules).
host tests: pass (quick) · nro: built (Switch 1 and Switch 2) · switch: pending (open Game translations twice: the second time has no download)

## v0.14.994 — OpenPak v0.8.2, and reports 98, 101, 34, 14
OpenPak v0.8.2 is built in (new patch: Grounded multiplayer lobby). The OpenPak robot failed on its host tests: its container had no zlib headers.
98: the Emulators page listed a ROM that the file browser had deleted; delete showed "Delete failed!". A file that is already gone now counts as deleted (a name the console cannot open still fails), and a system reads its folder again when it opens.
101, 34: /atmosphere/contents stays locked while modules and mods run. Delete, rename and move now say so (FsHeldByModules, not auto-reported); "restart the console" did not help there.
14: a bad SHA-256 of a direct download now goes to errors.txt with the size. 101's log also shows a forwarder that ns refuses (Fs 2002-4058): the Hub now logs whether the stored NCAs differ from what it wrote.
host tests: pass (quick) · nro: built (Switch 1) · switch: pending (delete under /atmosphere/contents; delete a ROM already removed in the file browser)

## v0.14.993 — the translation for the installed game version
SWUK lists one build per game version and writes "2.01" where the console says "2.0.1". The Hub did not match them and offered the build with the latest date: a game at 2.0.1 got the translation for 1.41. It now compares the number of the update where the catalog labels it ("2.01 (v851968)", 181 of 423 builds), else reads "x.yz" as "x.y.z". Without a matching build it takes the one for the newest game, not the latest date.
host tests: pass (quick) · nro: built (Switch 1) · switch: pending (Sonic Racing: CrossWorlds at 2.0.1 must offer 1.6, no red warning; the page shows the version with its number)

## v0.14.992 — an archive sent to the install drive asks nothing
The Hub saves a .zip/.7z/.rar as a copy in /_install, unpacks it, and asked "Delete the installed file?" about its own copy. It now deletes the copy, also after a failed unpack (before: retried at the next start). A split RAR keeps the old behaviour and still asks, and a .kefir-sd.zip bundle still waits for the next start. Refused files of a plain archive are a notice, as for a tar.
host tests: pass (quick) · nro: built (Switch 1) · switch: pending (send a translation .zip to the install drive)

## v0.14.991 — no upload to SMB or NFS (report 51)
The Hub reads SMB and NFS and cannot write them, but offered both as an upload and dump target: curl answered "Unsupported protocol" and the Hub said only "Failed to upload files". Both now say so; an SMB folder is read-only like NFS. errors.txt names the scheme of a failed upload, and a failed network dump now logs its cause. A read-only folder (SMB, NFS, a locked USB drive) no longer offers extract or compress into itself.
host tests: pass (quick, i18n contract) · nro: built (Switch 1) · switch: pending (upload and dump to an SMB location)

## v0.14.990 — a cancel cannot break a package mod; a mod failure is not called a lost source
A cancel now waits while the old mod is replaced (before: half of it was deleted, and a retry said success with the mod off). A cancelled unpack of a package mod cleans its folder. An MTP/FTP package that fails on its mod says "Install failed", not that the source stopped.
host tests: pass (full) · nro: built (Switch 1 and Switch 2) · switch: pending (package from card and MTP: cancel during the mod; a large mod followed by a second file in one copy)

## v0.14.989 — the mod of a package installs as part of the package
A mod inside an NSP/NSZ installs and turns on within the package's own install and progress, with no question; the package succeeds only after it. It asks "turn it on?" only on a conflict (other game version, another mod on). Report links to swuk.com.ua are no longer scrubbed.
host tests: not run (i18n contract: pass) · nro: not built · switch: pending (package from card, MTP, FTP: progress, mod on; with another mod on: question)

## v0.14.988 — the Hub says when Wi-Fi is off
A failed download, upload or network location now shows "Wi-Fi is turned off." when that is the reason (flight mode or Wi-Fi off, no LAN adapter). The offline lines and the "no connection" box say it too. When the Hub turns Wi-Fi on by itself, it says so. At exit the network threads stop before the translations are freed.
host tests: pass (quick) · nro: built (Switch 1 and Switch 2) · switch: pending (Wi-Fi off: start the Hub, open the Updater, a network location, the web server)

## v0.14.987 — game translations tell their news and update together; a USB folder that cannot be read is an error
Translations (Ukrainian interface): once per start, the Hub says when a translation the user asked to update is ready, and when an installed game got a translation. "Game translations" has **Y** "Update all"; the Updater's Apps tab has a row for each installed translation with a newer build. The check at the start does not install translations. host tests: pass (quick) · nro: built (Switch 1 and Switch 2) · switch: pending

Reports 79, 91, 90, 43. A failed `readdir` on a USB drive or a network mount looked like the end of the folder: the folder showed short or empty, a copy left files out, and a move then could not delete the source folder. Now it is an error, with errno and path in the log. A failed create, delete or rename there logs errno; a folder that is not empty gets its own message where the driver says so (NTFS; not FAT). The drive list logs the file system type and mount flags. A name that the card lists but cannot open gets its own rename message. A locked file during an unzip now runs the short rename test too. A subfolder that cannot be listed keeps its ".." row and shows a message; a folder upload stops on it instead of leaving it out; a save that cannot be read is an error. Not changed: the NTFS driver of libusbhsfs can still end a listing early without an error. host tests: pass (quick) · nro: built (Switch 1 and Switch 2) · switch: pending

## v0.14.986 — Switch 2: a program started from the Hub no longer fails at random
About half of the exits of the Hub ended with a GPU error inside `eglTerminate`; the system then closed the process, so the launched program (or the Hub after an nxlink send) did not start and the console showed an error without a crash report. Cause: ZCULL, which OunceVK switched on between 20261117.1 and 20261123.1. The Hub now refuses the driver's query for the ZCULL context buffer (`--wrap=nvIoctl`, app_gles.cpp), so ZCULL stays off; a 2D screen does not need it. Test builds with ZCULL on: 6 of 13 exits failed; the same code with ZCULL off: 16 of 16 good. This clean build: 10 of 10 nxlink restarts in one process. Other programs with this driver can still fail at their own exit. Versions 0.14.974–985 were test builds and are not in git. host tests: pass (quick) · nro: built (Switch 1 and Switch 2) · switch: verified on Switch 2 (nxlink restarts; 6 of 6 starts of Castlevania, each with a clean exit of the Hub)

## v0.14.973 — FTP: a file that another session writes is not taken for a missing one
The mark of v0.14.972 did not work in its most likely case. A client that lost Wi-Fi comes back before the server sees that its first connection is dead; `<name>.hubtmp` is still open then, Horizon refuses to open it for its size (TargetLocked, EBUSY), and the code took that for "no mark" and let the resume go onto the old file. Now only ENOENT means that a file is not there: APPE and REST + STOR get 550, and a new STOR goes to the temporary file. host tests: pass (quick; test_patch_ftpsrv.sh now has the lock of Horizon, on a patched and on a clean source tree) · nro: built (Switch 1 and Switch 2) · switch: pending

## v0.14.972 — a resumed FTP upload cannot damage the file that a cut overwrite left
After a cut overwrite the card has the old file, and a client that resumes takes its size for the part that was sent: APPE put the end of the new file onto it, REST + STOR emptied it first. `<name>.hubtmp` now stays, empty, as the mark of the cut (also after a Hub restart or a power loss), and both commands get 550 until the whole file is sent. REST + STOR on other files now appends, and only at the end of the file: before, it emptied the file and then wrote at the offset, so a resume never worked. An upload to the file itself (new file, APPE) also answers 451 when the last block does not reach the card; v0.14.970 did that only for an overwrite. The install folder and `saves:` are unchanged. host tests: pass (quick, and test_patch_ftpsrv.sh on a patched and on a clean source tree) · nro: built (Switch 1 and Switch 2) · switch: pending

## v0.14.971 — a cut web upload of a .nro leaves the old file
Both web uploads (one request, and in parts, which the page uses by default) deleted the old `.nro` before the new one arrived. The new file now goes to `<name>.nro.hubtmp` and replaces the old one (through `.hubbak`, with a rollback) only after all bytes are written and the file is closed; any other end deletes the temporary file. The page gets an error when the replacement fails (before: "ok"). Other files and the FTP code are as before. Limit: a replacement needs space for both files. host tests: pass (quick, and test_patch_ftpsrv.sh) · nro: built (Switch 1 and Switch 2) · switch: pending

## v0.14.970 — a cut FTP upload leaves the old file
STOR over an existing file writes to `<name>.hubtmp` and replaces the old file only after the data connection ended normally, the last write and the close worked and the size is right; every other end (ABOR, lost connection, Hub exit, full card) deletes the temporary file. The FTP server now also answers 451 when the last block does not reach the card (the error was ignored). APPE, REST, new files, the install folder and `saves:` write as before. Limits: an overwrite needs space for both files; FTP sends no length, so a client that closes only the data connection in the middle still looks finished; after a cut overwrite the card has the old file, so the client must overwrite, not resume (REST + STOR still empties the file before it writes at the offset, as before). host tests: pass (quick, and test_patch_ftpsrv.sh: the real library with cut uploads) · nro: built (Switch 1 and Switch 2) · switch: pending

## v0.14.968 — Games opens at once; the game files are listed in the background
Games waited for the donor's main.npdm and for every game file to be read before it showed. Both are now read on a thread; the Files tab says "Loading..." meanwhile. The translation cache got a mutex (worker threads translate too). host tests: pass (quick) · nro: built (Switch 1 and Switch 2) · switch: verified on Switch 2 (page up in 3 ms, 11 game files listed in about 0.2 s, no visible lag)

## v0.14.966 — a delete that cannot open a folder names it; the rename test covers /switch
Report 59: a folder that the console could not list ended the delete before it started ("path not found", no path, no log line). The count now skips it, and the delete logs and names it (items before it are deleted); delete errors on USB and network sources are logged and named too. Report 34: a file under /switch stays locked after a reboot, so the rename test now covers /switch files. host tests: pass (quick) · nro: built · switch: pending

## v0.14.965 — Updater warns before it puts an older kaiHEN
Choosing a build that is older than the card's kaiHEN (the user's own 20261219.1 over the fork's 20261208.1) now says so, and Back is the default.
host tests: not run · nro: not built · switch: pending

## v0.14.964 — cable transfer strings in all languages
Nine new keys translated into 24 languages. Host tests: i18n parity pass; nro: not built; switch: pending.

## v0.14.963 — a file that stays locked: advise the Read-only attribute; log whether anyone holds it
Report 57: a homebrew app could not be deleted (0xE02) after a reboot, and the Hub held no handle. The error now adds "clear the file's Read-only attribute on a PC"; a failed .nro delete writes `[FS] rename test` to errors.txt. Cause not proven. host tests: pass (quick) · nro: built · switch: pending

## v0.14.962 — cable transfer: a cancel is not shown as a failure
A wrong-screen or stream sender now gets the exit command; cancel of the send popup removes the packed files. Host tests: pass; nro: built; switch: pending.

## v0.14.961 — files over a USB cable; fix the cable send that waited forever
Send files / Receive files offer Wi-Fi or USB cable (Switch 1 sends). The USB host dropped the other console on a stale state-change event, never retried, kept a timed-out write queued, and sent the list header in one transfer that the console receiver cannot read. Host tests: pass; nro: built; switch: pending.

## v0.14.960 — receive games over a USB cable on Switch 2

Switch 2 'Receive games' offered only Wi-Fi while Switch 1 offered to send by cable. It now asks Wi-Fi or USB cable and saves the NSPs into the chosen games folder (nothing is installed). A stream-mode sender gets a message instead of a failed file; a pending auto-MTP no longer starts while usb:ds is open. Host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending.

## v0.14.959 — a failed download names its cause; advice when the console refuses a profile link
- Reports 29, 86: the cheats pack, translation and Hub update downloads show the cause (no server address, no answer) and errors.txt records it (an upload: no address). B during a file upload is no error. A refused OpenPak link also suggests a new console profile.
- host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending

## v0.14.958 — console transfer: the send window closes by itself
- The receiving console reports `GET /received` when it has everything; Send files and Send installed games close their window and show "Sending completed". Send files also deletes its packed copy. Both consoles need this version. Game updates received after game files keep the window open.
- host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending

## v0.14.957 — faster card writes on a file-based emuMMC with the sleeping SD driver
- A network install writes at the normal FS priority when the driver on the card carries `KEFIR:SDSLEEP1` (Kefirosphere patch 0046, still in `patches/archive`); without it nothing changes. Synthetic test: 60 instead of 37 MB/s, network alive.
- host tests: pass · nro: built (Switch 1) · switch: pending (real install not measured)

## v0.14.956 — the game language a translation names is set also when it is switched on
- Mods tab: switching a translation on sets Force language from its `translation.json`; the "Forced:" label updates at once (Switch 1).
- An update from a catalog that names no game language keeps the one of the archive; a package without its own `translation.json` writes it.
- host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending

## v0.14.955 — game translations: a full translation page, two catalogs, a button to ask for an update
- Game tools → Game translations reads the EmuRadar and the SWUK catalog, joins the copies of one translation and shows a full page: pictures, facts, the source (X), links with QR codes. Mods tab → Check for a new version opens the same page.
- [Request an update] (+) sends a note through the error-report relay when the game is newer than every copy. Hub decodes lossy WebP (new build dependency `switch-libwebp`).
- Docs: new page `translation-format.md` (EN, UK) for translation authors: the NSP/NSZ with a mod, `translation.json`, `kefir_pack.json`, `kefir_lang.json`, the catalog. Its passport and manifest examples pass the Hub's parsers. The README holds a copy of the EN page; `tests/test_readme_page_contract.py` keeps it current.
- host tests: pass · nro: built (Switch 1, Switch 2, DocsDemo) · Eden: list, page, install and replace pass; enabling a mod fails there (Eden cannot rename across folders) · switch: pending

## v0.14.954 — reports 45, 66, 87, 88: folders merge on a move, clearer messages, unlink for a leftover account link
- Cut and paste of a folder onto a folder of the same name on the microSD card or the console memory merges them by renames (`move_merge.hpp`), it failed with 0x402 before (report 87). A WebDAV move no longer overwrites what is at the destination (`Overwrite: F`). An extract into a protected folder names the "Ignore read only" switch (88). A game without an icon file saves name and version, the icon is skipped with a notice (66).
- OpenPak link: error 2124-0130 offers [Unlink and reboot] also when the console reports no Nintendo Account on the profile (45). The link state and the unlink result go to `errors.txt`.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending

## unreleased
- Design: `docs/dev/TRANSLATION-SOURCES.md` — translation sources GameShelf, EmuRadar, SWUK: search order (approved), one translation on several sites, version conflicts, update rules. Hub code: v0.14.955.
- The EmuRadar catalog of translations works: `translations/index.json` in `rashevskyv/emuradar-store`, 7 translations, built every hour. The Hub reads it since v0.14.955.

## v0.14.953 — network installs: several connections at once, and the server's own Wi-Fi network
- HTTP and WebDAV sources in the home network: a big file comes over 4 connections at once, each with its own part. On a file-based emuMMC the card writes of a network install run at a low priority, so they leave time for the Wi-Fi.
- Direct network (`direct_link.cpp`): for files of 512 MB and more the Hub asks the server `GET /.hub/direct`. When the server offers its own Wi-Fi network, the Hub joins it with a temporary profile, installs over it and goes home 10 s after the last file. A failed join or a lost network goes on over the router. No released PC program offers this yet (prototype: `tools/dev/ldn-probe/direct_net.py`).
- Fixed: the mDNS thread of the Web Server ran without a pause after the network went away, up to 30 s. It took the whole system core: card writes stood still for up to 16 s.
- Fixed: the FTP and Web servers open their sockets again when the console's network changed without a sleep.
- Measured on Switch 1 (23.6.0, 5 GHz, a 2.6 GB game): 16.3 MB/s over the network of a Linux PC, 10.6 MB/s over the router, same build. 9 cold joins of 9 good, 13-18 s each. At 2.4 GHz 5 MB/s.
- host tests: pass (quick) · nro: built (Switch 1, Switch 2) · switch: Switch 1 verified (join, full install, way home, network cut in the middle of an install, SHA-256 of every NCA valid after the cut); Switch 2 and the offer from a Windows PC pending.

## v0.14.952 — translations with `translation.json` (the SWUK catalog)
- Install as mod: a translation archive with a passport shows one dialog with the game version it is made for and the installed one, and warns when they differ. The same translation is replaced, another one of the game is turned off, the game language is forced with it.
- Game Details, Mods, Mod Actions: "Check for a new version" finds the translation in its catalog, downloads the new archive, checks SHA-256 and replaces the mod. The old name `kefir_translation.json` still works.
- New page Game Tools, Game translations (only with the Ukrainian interface): installed games with a translation in the SWUK catalog, marks Update / Installed / Other version, install from the catalog, choice between several translations. The Mods tab marks a translation with a newer version.
- host tests: pass · nro: built (Switch 1, Switch 2, demo build, on 0.14.949 with this change) · Eden: list, marks, dialogs and a fresh install checked · switch: pending.

## v0.14.951 — a locked file: the log now says what ran before it
- errors.txt, and so the error report, gets the last starts and exits of games, HOME Menu icons and the Album, and the last sleeps, once per run (report 43: something outside the Hub held a file). The report now names which titles ran and when.
- host tests: pass (quick) · nro: built (Switch 1 and 2, on 0.14.947 with this change) · switch: pending (the lines appear only when a file is locked).

## v0.14.949 — folder sync: files already on the card are not downloaded; a stopped sync goes on
- The first sync after a translation ZIP was unpacked downloaded every file again. A file without a line in the manifest, or with another one, is now compared with the repository first (size, then the git blob SHA-1, with progress). An equal file is only written into the manifest.
- A cancelled or failed sync keeps its finished files in the manifest, without the commit: the row still offers the update and the next run fetches the rest. After a crash the finished files are found by their hash.
- host tests: pass · nro: built (Switch 1 and 2) · switch: Switch 1 verified with 0.14.953 and the BioShock folder `files-media` (40 files, 927 MB). All files on the card, no manifest: checked in 16 s, no download. Stopped in the download of file 14: the manifest kept 13 files without the commit, the next run started at file 14, downloaded only that one and checked the rest. CRC32 of all 40 files equals the repository.

## v0.14.947 — a store server that is down is no longer shown as a problem with your connection
- A 502, 503 or 504 answer that stays after the retries (report 26: a 504 for JCToolbox.zip) now says that the download server did not respond in time, and sends no error report.
- host tests: pass (quick) · nro: built (Switch 1) · switch: pending.

## v0.14.946 — Fire 1.1.8: kaiHEN settings and plugins, game files on Switch 2
- Switch 2, Updater options (kaiHEN 1.0.0): "kaiHEN settings" and "kaiHEN plugins" (start, stop, restart, start with kaiHEN).
- Switch 2, game card, Content: "Open in file browser" shows ExeFS and RomFS. The game the Hub runs in the place of also gives its update RomFS (browser and dump).
- host tests: pass · nro: built (Switch 1 and 2) · switch: pending.

## v0.14.945 — review fixes for v0.14.942 and v0.14.943
- Switch 2 build: `bootstrap.bin` was compared as a char array, which C++26 rejects.
- A file in place of a folder is now named on the extraction paths too (report 83).
- A kaiHEN swap cut short puts the only copy back at the next install. The fork zip is downloaded before kaiHEN changes.
- A folder restore that cannot fit a new save no longer leaves an empty save behind.
- host tests: pass (quick); nro: not built; switch: pending.

## v0.14.944 — the Kazakh line about the GitHub request limit is in Latin script
- v0.14.942 added it in Cyrillic, which the translation contract test rejects.
- host tests: i18n contract test pass; nro: not built; switch: pending.

## v0.14.943 — Switch 2: kaiHEN 1.0.0 installs and reloads; a failed kaiHEN install changes nothing (Fire 1.1.8)
- kaiHEN 1.0.0 was never offered: its zip is `kaihen_1_0_0.zip`, not `kaiHEN-<tag>.zip`. The download is now checked against GitHub's own SHA-256 of the file.
- "Reload kaiHEN" was hidden on the official 1.0.0, whose system.json has no `hen_reload`.
- The files are unpacked beside kaiHEN first and then swapped in. A failed swap puts the earlier files back. A bootstrap.bin already on the card is updated.
- A short value in prod.keys was read past its end. On Switch 2 a missing prod.keys now has a clear message instead of code 0x1.
- host tests: pass (quick) · nro: not built · switch: pending (Switch 2: install 1.0.0 over 20261201.1, reload on 1.0.0, install the nx2-flow fork)

## v0.14.942 — four error reports: restore from a folder, GitHub limit, file in place of a folder
- Restore of a save from a JKSV or Checkpoint folder into a new save failed with "path not found" (report 84). The metadata is now needed only when the save is sized from it or the folder is empty. errors.txt names the failed check: identity, size or missing metadata.
- GitHub allows 60 anonymous requests an hour. The Hub showed it as a connection problem (report 85). It now has its own message and sends no report.
- An archive could not make a folder because a file had its name (report 83). The box now names that file, errors.txt too, and no report is sent. The Hub deletes nothing.
- host tests: pass (quick) · nro: not built · switch: pending (restore a JKSV folder to a user with no save of the game)

## v0.14.941 — an install or a copy from a PC over the network is about twice as fast
- The first receive window of every connection is 512 KiB, not 64 KiB. The console did not grow it for a Windows PC, so the PC waited for an answer after every 64 KiB. Measured on Switch 1 through the router, same game, 30 s runs: 3.7 MB/s before, 7.6–7.8 after (earlier the same morning 4.2–4.7 and 9.3–9.5). Full memory mode only; the applet mode keeps 64 KiB. The web page has its own 1 MiB buffer and does not change. 0.14.939 and 0.14.940 were test builds.
- host tests: pass (quick) · nro: built · switch: speed through the router verified with the test build; pending: a full install with this build, FTP receive, the Hub speed test (the server refused the second run)

## v0.14.938 — "Delete" is no longer offered for the whole /Nintendo folder
- A delete of /Nintendo started, stopped half way at the protected Contents, and sent a report (report 82). The folder is now read-only like /switch: Delete, Cut and Rename are grey unless "Ignore read only" is on. As in /switch, Paste and Create Folder directly inside it are grey too. MTP, FTP and the web page do not use this protection.
- host tests: not run (one entry in a list) · nro: not built · switch: pending (file browser, card root: Delete on /Nintendo is grey)

## v0.14.937 — the words SD and NAND sit 1 px lower in their badges
- v0.14.901 moved the whole capsule under a cover. The word inside it stayed. Now the word moves down too, in every list and theme.
- host tests: not run (one drawing value) · nro: not built · switch: pending (Games: the SD / NAND badge of an installed game)

## v0.14.936 — Switch 2, games from files: one row per game, NSZ unpacked to NSP
- A Switch 1 game, its update and DLC in one folder are one row; "Combine into one game" moves ticked files together. "Unpack NSZ to NSP" (+ menu, loader list, file browser) deletes the NSZ only when every checksum matches. A delete of an NSP never takes its own NSZ or a split copy beside it. An incomplete game file does not start.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending (nothing of this ran on a console; try an NSZ you have a copy of first)

## v0.14.935 — a file that stays locked: the error says to restart the console
- A delete failed with "locked" and the advice to wait for a screenshot (report 34). The log shows a reader outside the Hub: the lock outlived a restart of the Hub. The message now adds "If it stays locked, restart the console." in 26 languages.
- host tests: i18n contract pass, full suite not run · nro: not built (text only) · switch: pending

## v0.14.934 — opening an SMB source no longer removes the SD card; /input keeps a space
- Opening an SMB source crashed the Hub. The share was looked up without the colon (`smb2`), newlib answered with the SD card, so the share was never registered and closing it removed the card. The test of an SMB source always failed: it looked for the login inside the address; now it uses the saved login, and a failure is written to the log. The SMB listing code is corrected, not yet run against a real share. The /input page removed a space typed at the end of a line.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: verified (SMB works, user report). A wrong password still shows "Could not reach the server".

## v0.14.933 — a game without user saves says so
- "Create save slot" for a title that declares no user save (a homebrew icon) showed "sizing is invalid or unaligned" and sent a report. It is a plain notice now, and one such title no longer stops the creation for several games.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending (create a save for a homebrew icon: a notice, no error box)

## v0.14.932 — the App Store no longer starts a deleted app; a failed copy names its step
- The app card decided "installed" from the store's record even when the .nro was gone, and offered Launch (reports: 0x202 on start). errors.txt now names the failed step of a copy and of an MTP (phone) read; the "Failed to read or write" message no longer blames the console's storage for a phone or a network share.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending (delete a store app on the Apps page, open its App Store card: Install, not Launch)

## v0.14.931 — games bought in the eShop can be dumped, sent and repacked
- Hub reads the personalized ticket from the `es` save on the SYSTEM partition (read only) and converts it to a common one; this needs prod.keys of the same console. Any ticket failure of the base game now stops the copy of that game.
- host tests: pass (quick; the readers on a synthetic FAT32 image and save) · nro: built (Switch 1 and Switch 2) · switch: pending (dump an eShop game, install the NSP; never run on a real save)

## v0.14.930 — a 3DS .cia of a game starts from the list
- **A** on a .cia takes the game out into a .cxi beside it and starts it in Toronja: no "Install Titles" by hand. The list then shows one entry. An update or add-on still goes through Toronja's menu.
- Fixed: the message of 0.14.927 said that an encrypted .cia needs `aes_keys.txt`. Toronja does not decrypt, so the message now asks for a decrypted copy.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: verified on Switch 1 with 0.14.931 (a decrypted game .cia: Toronja download, game starts, second start without unpacking, one entry in the list)

## v0.14.929 — a dump no longer fails with 0xF601 on a game with an eShop ticket (reports #76–#78)
- The dump asked `es` for a personalized ticket with commands 15 and 17, gone since firmware 5.0.0: `es` closed the session and every later ticket failed. Those calls are removed. A base game without a common ticket is refused with a message; an update or DLC without one is left out. A damaged save is not reported any more, and its backup error names the save.
- host tests: pass (quick) · nro: built (Switch 1 and Switch 2) · switch: pending (dump an eShop game: the message; dump its update alone)

## v0.14.928 — 120 frames a second on Switch 2, the row under the cursor darkens smoothly
- Switch 2 asks the display for 120 Hz (handheld screen). Animations that counted frames (long text, notifications, peek, tiles, switches, image and text viewers, held scroll) keep their speed.
- The darker fill of the item under the cursor now fades in (all themes, list items) instead of appearing in one frame.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending (120 fps in the `[frame]` log line on Switch 2 handheld, fade in each theme)

## v0.14.927 — 3DS game icons, collection folders, long names, .cia message
- A 3DS game tile shows the icon from the game file (before a cover). A collection shows its folders as folders; inside, only file names. A long name under the cursor takes two lines (Onyx), and the preview title wraps.
- **A** on a .cia now says that Toronja must install it and offers to open Toronja, instead of "No emulator found".
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending (3DS grid icon, a collection with folders, a long name, A on a .cia)

## v0.14.926 — a store program with a broken path installs where it shows
- A store package built from a Windows zip (`switch/x/switch\y\y.nro`) now installs as `switch/x/y.nro`. 0.14.925 put it in a nested folder the Homebrew list does not read (#71). No store change is needed.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending (install rechan-switch from the store, find it in Homebrew)

## unreleased
- Report relay: an issue keeps the first log of each new Hub version, not only the first 5 logs (#22). `node --test` pass · relay: not deployed.

## v0.14.925 — fixes from error reports #20, #27, #46, #59 and #70–#75
- Saves: offer to remove a record without data (#73); a damaged save says so (#74, #75). Deleting the game the Hub runs in is refused (#46). Forwarder install: sigpatch message and step log (#72). Store zips with backslash paths unpack (#71). Archived games are not "installed" (#70). Download errors name the cause (#20, #27). SD folder log (#59).
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending (restore of a record without data, delete of the host game, a damaged save, shop lists with an archived game)

## v0.14.924 — Rows fit two lines, the cursor is not seen twice, FTP folders show in Arke
- Settings pages: a two-line description no longer spills out of its row. The rows grow to it, as the OpenPak pages already did (an Onyx card is lower than its row).
- Cursor: it reaches the next item in about 9 frames instead of 5 and barely overshoots. The Hub already drew 60 frames a second.
- FTP: a folder has no time on the Switch, and the zone shift made it 31.12.1969, which Arke drops. It is 01.01.1980 now.
- host tests: pass · nro: built (Switch 2 and Switch 1) · switch: pending

## v0.14.923 — Switch 2: receiving games asks where to save
- After "Receive" a list asks for the folder: the launcher's, your own game folders, or "Choose folder...". It replaces the prefilled "Save to" row, which was easy to miss.
- host tests: not run · nro: built (Switch 2) · switch: pending

## v0.14.922 — Switch 2: the game folders page lists a folder once
- A folder that N Launcher or the user also names is no longer shown a second time under "ALWAYS SEARCHED".
- host tests: pass · nro: built (Switch 2 and Switch 1) · switch: verified (Switch 2, owner: the page works)

## v0.14.921 — Switch 2: a page for the game folders
- Games from files → + → "Game folders": add a folder with the folder picker, change it, remove it or open it. The standard folders that exist on the card are listed too. The list of games is read again after a change.
- The cursor on this page and on the OpenPak pages steps over section headings.
- host tests: pass · nro: built (Switch 2 and Switch 1) · switch: verified (with v0.14.922)

## v0.14.920 — Switch 2: your own folders of games; a clearer message about Switch 1 games
- File Browser → + → "Search for games here": "Games from files" also lists that folder and its subfolders. The list of added folders is in Games from files → +, where one can be removed.
- The message for missing Switch 1 modules now says to restart the Hub from a Switch 1 game. The reason is also written to errors.txt. Folders that differ only in case no longer list a game twice.
- v0.14.919 on the console: the Hub took the modules over a Switch 1 title and started a Switch 1 game. Return to the Hub, icons and the NX2 Flow download are pending.
- host tests: pass · nro: built (Switch 2 and Switch 1) · switch: pending

## v0.14.919 — Switch 2: one press starts a game; game icons in the file manager
- A on a game starts it with NX2 Flow at once: the Hub downloads NX2 Flow when it is missing and takes the Switch 1 modules itself when it runs over a Switch 1 game. "Details" and "Start with" moved to Options.
- The file manager shows the icon of NSP / NSZ / XCI / XCZ / NUP files (both consoles, needs /switch/prod.keys). Reading game files moved to source/game_file.cpp.
- The module files are a zstd frame without compression: the Hub's zstd has no compressor.
- host tests: pass · nro: built (Switch 1, Switch 2) · switch: pending (the Hub takes the modules over a Switch 1 title; a Switch 1 game starts from the Hub and closing it returns to the Hub; NX2 Flow download on a card without it; icons of game files on the card and on USB)

## unreleased
- docs: Switch 2 page draft: the first hold of **R** on a game can start the game itself; do it a second time.
- docs: on the Switch 2 page the "Copy to a launcher" section stands after the paragraph about the list of games, not inside it.

## v0.14.918 — error report #69: the text editor waits for a locked file
- Saving a text file retries a locked file for up to a second, also when it puts the original back. If it still fails, errors.txt names the file, the files open in the Hub and the running programs. Who held the file in the report is not known.
- host tests: pass (quick) · nro: built (Switch 1) · switch: pending (save a text file while another program holds it)

## v0.14.917 — Switch 2: a Switch 1 game file goes to a launcher, not to the installer
- File Browser: A (or Options → "Copy to a launcher") on NSP/NSZ/XCI/XCZ or a split `.xci.001` asks for NX2 Flow, NX2 BreRun or N Launcher and copies the game (split parts and `.update.nsp` too) into that launcher's folder. An NSP update can still be installed from the same list. Games from files also offers "Open N Launcher" for a Switch 1 game. Console Transfer reads NX2 Flow's `games=` folder.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending (the launcher list, a copy, a start through NX2 Flow after its one-time module setup, whether `.nxbrerun` folders show in NX2 Flow)

## v0.14.916 — error reports #63–#68: a stuck web upload, zips with backslashes, logs that name the file
- An unfinished browser upload no longer keeps its file open (and FTP off) after the server stops or 2 minutes without requests. A zip with `\` between folders extracts. Extract opens `.001` (7z) and `.r00` (rar) sets; a split file of another kind gives an error, not a partial copy. Cancelling shows no error box.
- The log now names the file or the failed check: save restore, game edit (NCA), archive extraction, NRO launch, download and move "put in place".
- host tests: pass · nro: built · switch: pending (abandoned web upload then download of the same file; zip with `\`; .7z.001 extract)

## v0.14.915 — Console Transfer: games grid, single parts and layered mods
- "Send installed games" is a grid with icons and badges. X marks a whole game, A chooses base, update, DLC and mods, + sends. Installed mods now travel over Wi-Fi between Switch 1 and Switch 2 in both directions; USB cable sends no mods. A mark no longer hides under the cursor in choice lists.
- host tests: pass · nro: built (Switch 1 and Switch 2) · switch: pending (the grid, the parts panel, a transfer with DLC and mods between two consoles, a disabled mod stays disabled)

## v0.14.914 — own icons for folders, pictures of videos and songs
- Any folder can have its own icon: in the file browser (SD, USB, network), a system or a subfolder in Emulators. + → "Change icon" / "Remove icon". It is kept in `/config/kefir/folder_icons/`, goes along with a rename or a move in the Hub and away with a delete.
- An icon comes from a picture, an NRO, a frame of a video (the player opens paused near 10 %, A takes the frame), the cover of a song or SteamGridDB, always through the crop screen. The forwarder editor and the Homebrew folders use the same choice; its file window also offers USB and network folders. B on "Choose Icon Source" now goes back; it used to open the file window.
- Videos show their cover or the frame near 10 %, songs their cover: in the file lists, the icon view, the previews of folders and the file window. Not on network folders. The music player shows the cover. The crop screen is readable in light themes.
- host tests: pass (the frame and cover test ran in WSL: the boards have no FFmpeg for the host) · nro: built (Switch 1 and Switch 2, together with the then uncommitted v0.14.915) · switch: pending (hardware decoding of a frame, a moved folder keeps its icon, a folder on USB and on the network, speed of a folder with many videos)

## v0.14.913 — Emulators: a delete of a folder says what it deletes
- A subfolder of a system (`/roms/nes/Hacks/`) looked like one game and its options said "The saves stay", but a delete removes everything in it. The tile now says "folder", that text is gone for folders, and the question shows the path (or the number of folders).
- "About the game" shows no size for a folder.
- host tests: pass · nro: built (Switch 1, Switch 2), Eden: the tile and both questions checked · switch: pending

## v0.14.912 — Emulators: every system is a folder with its games
- Game Tools → Emulators has two tabs, "On the card" and "Collections". Each shows one folder per system (icon, number of games, size); a folder opens the games with their covers, in List, Icon or Grid. A disc of several files (cue + bin, gdi, m3u) is one game.
- The BIOS downloads and the folder for games moved from the page to its options (+). Covers load in the background and are ready when a folder opens; "About the game" shows the cover and the facts.
- New icons for a download and for information. "Delete the marked files" and "Delete all shown" are gone: mark with X / Y, then Delete.
- host tests: pass · nro: built (Switch 1, Switch 2), Eden: checked in the Onyx, white and default themes · switch: pending (start of a game, covers from the network, a card with many games)

## v0.14.911 — the unpacked Wii U game help text is translated
- "Start this unpacked Wii U game (folders code, content and meta) in Cachalote." was translated only to Ukrainian; the other 25 languages have it now.
- host tests: i18n contract pass · nro: not built · switch: pending

## v0.14.910 — fixes and logs for the error reports
- Upload DNS/refused-connection errors have their own messages and a broken TLS handshake is retried. A removed USB drive, a zip that does not open, a missing share folder and the sysMMC icon refusal no longer show a wrong error; a damaged firmware folder says what to do.
- Where a report did not name the cause (delete, copy, save, firmware, save size, sign-in, package action, sync, translations), errors.txt now does.
- host tests: quick pass (Opus reviewed) · nro: built · switch: pending

## v0.14.909 — Emulators: the own folder row is translated
- The list "Where should the games go?" showed "Own folder..." in English in every language. The folder rows no longer show the raw `<console>` word.
- host tests: quick pass · nro: not built · switch: pending

## v0.14.908 — Switch 2: a USB drive answers a control transfer before it is used
- After a cancelled control transfer, bulk transfers can stand still until another one completes, also after a new acquire. The driver now sends GET_STATUS after opening the endpoints, and never cancels it.
- host tests: quick pass · nro: built (Switch2, clean clone) · switch: pending. Simulation of the driver: 22 scenarios in 3 builds pass; 2 timing-dependent ones failed once under load and pass alone.

## v0.14.907 — an unpacked Wii U game starts from the folder's menu
A folder with `code/cos.xml` and `content` has [[Launch game]] in its file browser menu: it starts in Cachalote (downloaded first if absent).
Verified: host tests: quick pass; nro: built (Switch 1); switch: pending (one unpacked game).

## v0.14.906 — Saves and backups grid: up and down keep the column across sections

- Past the empty row of a section label the cursor went to the first tile, or to the first tile of the next section. It now stays in its column, or takes the last tile of a short row.
- host tests: pass · nro: built · switch: pending

## v0.14.905 — Firmware tiles: up and down reach a short row

- Down from the 2nd or 3rd column skipped a shorter row below and went to the first tile. It now takes the last tile of that row, as the other grids do.
- host tests: pass · nro: built · switch: pending

## v0.14.904 — Both titles cross-fade in the slide; firmware tiles keep the column too

- The header showed almost nothing for two frames mid-slide: both titles now fade into each other. Up and Down in the firmware tile grid come round in the same column.
- host tests: pass · nro: built · switch: slide and titles verified by the owner on 0.14.906; firmware tiles pending

## v0.14.903 — Smooth slide back to Homebrew; the title fades with the page; D-pad wrap keeps the column

- The 5 s check of the homebrew folders runs on its own thread and waits for the slide to end; a long frame no longer makes the page jump.
- The header title fades between Homebrew and Tools with the slide. In a grid, Down on the bottom row goes to the top of the same column, Up to the bottom.
- host tests: pass · nro: built · switch: slide verified by the owner on 0.14.906; grid wrap pending

## v0.14.902 — The header title block is drawn by MenuBase::DrawTitle (menu_base_title.cpp)

- Code move only, no change on screen. Needed before the title can follow the page slide.
- host tests: not run · nro: not built · switch: pending

## v0.14.901 — Save-type badges look like the game badges; a shortcut without saves opens its card
Saves (grid and list) draws Acc, Cache, BCAT and the others as the standard capsules; SD/NAND capsules and the DLC / LayeredFS labels sit 1 px lower. + → Saves on a forwarder shortcut without save data opens its card, which says there are none.
Tools is drawn once off the screen at start, so the first Homebrew → Tools slide does not jump (that first draw took 27 ms).
Verified: host tests (quick): pass; nro: built (Switch 1); switch: badges and the shortcut card checked on Switch 1 in Onyx; slide: a probe build drew Tools in 2.1 ms from the first frame, the owner's eye is pending. Added with the docs: nro: built (Switch 2, not on the console); Eden: Backups list checked in the light, dark and standard themes; docs: games draft, saves-backup-group retaken, guide pictures refreshed.

## v0.14.900 — Switch 2 USB: a late control report no longer costs a drive
A halt clear without a report in time left the interface refusing every later request, so a live drive was closed until replug. The leftover report is now read before the next request (`usbhs_sw2.cpp`); it helps only when the report comes before the drive is released.
Verified: PC simulation only (the late report case fails before, passes now; 18 scenarios pass plain/asan/tsan); host tests: not run; nro: not built for this version; switch: pending.

## v0.14.899 — Games and Saves are one tile; a launch closes the Hub so the game can start
Switch 1: one tile, Games and Saves, with Installed Games (the whole Games menu), Deleted Games, Backups; + → Saves on the games list has the save actions (`games_saves_menu.cpp`). Switch 2 keeps Games and Saves apart.
A launch now closes the Hub; the base game row's menu has Launch game. Under Onyx Shell the game starts only with the Shell fix for applet message 50 (onyxshell branch `app-launch-request`); stock HOME not tested.
Also: the DocsDemo `lang` command closes the open pages before it changes the language (a screenshot run crashed in the page glass); `tools/docs/eden.ps1` waits through a locked input file.
Verified: host tests: pass; nro: built (Switch 1, Switch 2); switch: menu verified on Switch 1, launch pending the Shell; docs shots: retaken.

## v0.14.898 — Saves / Installed Games: A opens the game card on its Saves tab
One screen for a game, from Games and from Saves. With games marked, A still opens the save actions; Deleted Games and Backups do not change (`save_menu_actions.cpp`, `game_menu.cpp`).
Also: the A hint follows the marks; "No launcher on this console keeps such a save for this game." retranslated (it means the launchers do not store this kind of save).
Verified: host tests: pass (full run); nro: built (both); switch: pending.

## v0.14.897 — translations for the new save and game strings
i18n: 14 keys of v0.14.889/891 in 24 languages, 13 in Ukrainian. The full host tests stopped on them since v0.14.889.
Verified: i18n deployment contract: pass; nro: built with v0.14.898; switch: not needed.

## unreleased — demo input: a button is released before the next press
demo build only: with frames longer than ~60 ms the next press of `input.txt` ate the release of the one before, so a quick **A**, **B** became **B** alone and closed the Hub (`demo_input.cpp`). A real pad always reports the release.
Verified: Eden: 20 quick folder opens and closes; not in the release NROs.

## v0.14.896 — Games: size and Title ID on each installed game, new badges; the header always shows free / total
Games (Switch 1) and "Installed Games" (Switch 2): the foot of a cover has the SD / NAND / GC badges, the size and (Icon layout) the Title ID; in the list the Title ID is under the badges, and it left the header. The size counts the mods folder, measured in the background; the count stops when another screen opens. The badges have the look of the MTP / FTP capsules of the header (`ui/badge_capsule.hpp`, `game/game_badges.cpp`). On a cover each badge is as wide as its own text and has its own line; only GC and Base share a line. All menus: the header shows free / total; its counter is one row up, except on screens that write a path or a name there. Switch 2 "All games" gets the size and the Title ID in its list only.
Verified: host tests: quick pass; nro: built (ReleaseWithInstall and Switch 2, on v0.14.895 plus these files); Eden: list, icons and grid in Onyx, default, white and black; switch: pending.

## v0.14.895 — the glass blurs the wallpaper too and ends with round corners; file browser folders open without it
ui: the glass now blurs all that is behind it: the wallpaper (a colour, a picture or the lines of the Onyx theme) as well as the level under it. Before, the wallpaper stayed sharp through it. The blurred picture is made once per transition, so moving lines stand still under the glass (`ui/pages.cpp`).
ui: the glass, its side and its shadow end 4 px short of the header and the footer, with round corners on the left; the bright edge goes around the corners and dies out, the frost and the level beside it fade at both ends. Nothing of it, also in the flight, goes over the header and the footer (the look was chosen with Astra).
file browser: a folder opens at once, without glass and flight, as before v0.14.887; the footer shows the A, B, X, Y hints of the files or the sources again: they were taken away before the footer was drawn (`filebrowser.cpp`).
homebrew: in an open folder the **R** Tools hint and the page strip are off, and a sideways drag does nothing: only **B** goes back. **R** turns the pages of a long list there. The Kefir Updater tile in a folder opens the updater at once.
header: the inactive MTP, FTP and WEB marks take a paler text colour of the theme; on the light themes they were grey on grey and could not be read (`menu_base_draw.cpp`).
Verified: Eden: the screens at rest in five themes (Onyx, white, Switch 2 light, black, default), the flight in and out (Onyx), a Homebrew folder opened and closed 31 times (20 of them with 120 ms between A and B), quick A, B on a Tools page and in the file browser; host tests: quick pass, the full run fails only on 14 keys of v0.14.880/889/891/894 without a translation (13 of them also without a Ukrainian one); nro: built (Switch 1 and Switch 2, this commit alone); switch: pending (smooth flight, no freeze after many folder opens on Switch 1).

## v0.14.894 — Cachalote and Toronja are downloaded on demand; Wii U games open too
A GameCube, Wii, Wii U (`.wua`, `.wux`, `.wud`) or 3DS game whose program is not on the card offers to download it, then starts. Updater → Apps updates both. The forwarder editor offers the download too.
Verified: host tests: quick pass; nro: built (Switch 1 and Switch 2, this commit alone); switch: pending (download of each program, one game per console, an update from the Updater).

## v0.14.893 — Console Transfer: Switch 2 receives Switch 1 games as NSP files; a single file is sent without a copy
Switch 2 [[Receive games]] downloads base, update and DLC into a launcher's folder (one folder per game); an installed game takes its update. Receive games and Receive files each fall back to what the other console really offers.
[[Send a folder]] takes a file too; a file is served from its place (no "pack this folder", no SD copy). Received files of 4 GiB and more are created as big files.
Verified: host tests: quick pass (full run stops at i18n: 13 keys of v0.14.889/891 are not translated); nro: built (Switch 1 and Switch 2, on the shared tree with unfinished work of other sessions); switch: pending (game from S1 to S2 and start it; NX2 Flow with a per-game folder; a file over 4 GiB; a single file both ways).

## v0.14.892 — 3DS games open in Toronja, GameCube and Wii games in Cachalote
When `toronja.nro` or `cachalote.nro` is on the card, the file browser and ROMS start a game from a `3ds`, `gc` or `wii` folder in it (two files in `assets/romfs/assoc`). The Hub does not download the programs yet.
Verified: host tests: not run (no code); nro: not built; switch: pending (start one game of each, from the file browser and from ROMS).

## v0.14.891 — Switch 2: contents of Switch 1 file games; Backups restores to the loader's folder
The card of a game from a Switch 1 file (NSP / NSZ / XCI) lists the base game, updates and DLC: from that file and the other files of the game beside it. Needs `/switch/prod.keys`. It was always empty.
[[Restore]] on the Backups tab for a game that only runs from a file goes to a launcher's folder, not to a new console save that no launcher reads. A folder that all users share holds account and device saves: restoring one replaces all of it (an ordinary backup of the folder is made first).
Verified: host tests: quick pass; nro: built (Switch 1 and Switch 2, on the shared tree with unfinished work of other sessions); switch: pending (an NSP with a separate update, an XCI, and a restore from Backups).

## v0.14.889 — Switch 2 Saves: backup, restore and delete for games that run from files
A on a "File" tile opens Save Action: Create backup, Restore, Delete, Details. The save is a folder of NX2 Flow, N Launcher or BreRun on the card; its backup is the usual archive in the usual place (`/dumps/<game>/<date>/`, with the console's save data: owner, sizes, user), so it goes to the installed game, also on a Switch 1, and a backup made there goes to the launcher's folder. A restore unpacks and checks beside the folder, then swaps the two; the replaced save gets a backup first. Delete moves the folder to the Trash. A folder that BreRun is working on is refused (`save_file_backup.*`, `nup_saves.hpp`).
The card of a game from a file lists the save folders of every launcher, with the slot, LayeredFS and the user; before, it missed the BreRun and LayeredFS ones.
Verified: host tests: quick pass; nro: built (Switch 1 and Switch 2, on the shared tree with unfinished work of other sessions); switch: pending (the three actions with each launcher; a backup moved to a Switch 1 and back; a restore from the "Backups" tab still goes to a console save only).

## v0.14.888 — WebDAV save sync uploads again; a download with a gateway error is retried
The upload to an existing WebDAV folder failed with "Unsupported protocol": the folder check left its answer unread on the connection and the upload read it (rashevskyv/kefir issue 179, libcurl 7.69.1). HTTP 502, 503 and 504 are retried (reports issue 26). A failed game delete logs the application that runs (reports issue 46).
Verified: host tests: quick pass; nro: built (Switch 1, on top of v0.14.885); switch: pending (no upload to a WebDAV server tried).

## v0.14.887 — a screen or a folder flies in on thick glass over the one before it
ui: a screen opened from Tools, a Homebrew folder and a folder in the file browser (not in split screen, not at the border of a zip) come from the right on a sheet of frosted glass and lie over the level before it; its left side stays in sight, darker, past the edge of the glass. **B** sends the glass back. It replaces the flat sheet with a frame of 0.14.878. The blur is made once per opening, from a picture of the lower level, by NanoVG into textures (`ui/offscreen.*`, step 5 of `patch_nanovg.cmake`), not live by the 2D engine as in 0.14.816 (`ui/pages.*`, `ui/page_pose.hpp`, host test).
homebrew: an open folder takes the whole screen: the same icon size and places as on the top level, in place of the small panel. The title is the folder, the line above it is the way back.
Verified: Eden: the flight in and out (Onyx; Homebrew folder, Game tools, Games, a folder in the file browser, a quick **B**) and the screens at rest (Onyx, white, black, default). host tests: pass, but for the 4 keys of v0.14.880 that no language has yet ("Game from a file", "Games from files first", "Installed games first", "View and launch games: …"); nro: built (Switch 1 and Switch 2); switch: pending (smoothness, and that the glass does not stop the GPU of Switch 1).

## v0.14.885 — Link to OpenPak: a refused link no longer says that the sign-in did not open
When the sign-in screen ran and the console then refuses the link, the box says "Failed to link Nintendo Account." with the code. The log holds the profile's link state before the register and after the failure (reports issue 45; why 0x1047C comes on a profile without a Nintendo link is not known).
Verified: host tests: quick pass; nro: built (Switch 1); switch: pending.

## v0.14.884 — Switch 2 Updater: the kaiHEN on the card is the first row
The build that the Hub marks "On the card" is at the top of the kaiHEN list, and the cursor starts on it. The other builds keep their order.
Verified: host tests: quick pass; nro: built (Switch 2); switch: pending.

## v0.14.883 — USB drives: a slow or silent drive no longer stops the screen
The screen asks libusbhsfs for its drives in every frame and waited while the library talked to a drive: up to 30 seconds when the drive did not answer. The library now keeps a ready list for the screen (`patches/libusbhsfs-screen.patch`, both consoles) and tells about removed drives before it opens new ones. Leaving the Hub or switching "USB storage" off while a drive is silent can still take up to a minute.
Verified: host tests: pass on top of v0.14.877 (`tests/test_libusbhsfs.sh` checks these calls); on top of v0.14.880 only the two i18n checks fail, because four of its new texts are in en.json alone; 16 scenarios with the real Switch 2 driver and library on a made-up drive (memory and thread checks clean; the drive loop of Switch 1 has the host test only); nro: built (Switch 1 and Switch 2); switch: pending for this version. The owner confirmed v0.14.875 on 2026-12-29: a 954 GB exFAT drive opens, a video plays from it, it can be pulled out, nothing hangs.

## v0.14.880 — Switch 2 Games: three tabs, and saves of games from files are tiles
Games has the tabs "Games from files", "Installed Games" and "All games" (both kinds in one list, sorted files first or installed first); every tab bar keeps its place when the tab changes. The card of a game from a file shows no donor saves, and a long save list stays in its frame. Saves / "Installed Games" has one tile per game that runs from a file (badge "File", A opens its card).
Verified: host tests: quick pass; nro: built (Switch 1 and Switch 2, on the shared tree with unfinished work of other sessions; the committed files compile by themselves); switch: pending.

## v0.14.878 — a screen lies over the one before it, folders open and close, icons are ready before they show
ui: a screen opened from Tools is a sheet of frosted glass over the screen before it, whose edges stay in sight; the line above the title is the way back ("Tools › Game tools ›") in place of the version. A screen comes forward when it opens and goes back when it closes; a Homebrew folder grows out of its tile and goes back into it (`ui/pages.*`, `ui/page_pose.hpp`, host test). Plain drawing, no blur pass.
ui: grids (games, saves, cheats, Homebrew and its folders) load the icons of the next rows before you scroll to them, one per frame and never during a movement; an open folder uses the pictures of the top level (`List::Preload`, host test). While a cover loads, a plain tile holds its place, not the default picture.
homebrew: folders, sort and order that another program (Kefir Shell) changes on the card show within 5 seconds, and the Hub reads the folder file again before each change of its own, so neither program loses what the other wrote.
Verified: host tests: pass and nro: built, both on the shared tree with unfinished work of other sessions in it (a build of this commit alone was still in the queue); Eden: Homebrew folder, Game tools, Games and a game card in the Onyx, white, black and default themes; switch: pending (smooth movement, a second page of a large game list, folders changed in Kefir Shell). The glass sheet of a page is a first version: the next one takes over the glass of Kefir Shell. Docs drafts EN and UK; the pictures of the docs are to be taken again.

## unreleased
i18n: the Kazakh "Install to selected" is in Latin script, as the rest of the file (the host tests failed on it since v0.14.877).
ui: every list keeps one row in sight past the cursor, at the top and at the bottom: it moves when the cursor goes to the row before the last one (`ui/list_scroll.hpp`, host test). Before, only the file browser and the install queue did this.
ui: the main screen / Tools page dots are now the Onyx Shell page strip (the accent part moves with the page).
tooling: the SpannerCG session hook works from Git Bash (`MSYS_NO_PATHCONV=1`; the `/mnt/...` paths were rewritten).
docs: new settings menu screenshots (EN and UK, v0.14.859 in Eden), fixed picture texts and the FTP and MTP table row order. `file-browser-remote-input` keeps the old picture: the web server did not start in the emulator.

## v0.14.877 — Switch 2 mods: the row under the tick list is "Install to selected"
It was "Install" and did not read as the button that applies the ticks.
Verified: nro: the changed file compiles on the board; host tests: quick pass; switch: pending.

## v0.14.876 — Switch 2: a loader set that cannot be switched on no longer stops the install
A mod that goes into a loader's `mods/` folder is copied first and then reported as off, instead of "Install failed" (`mod_install_targets.cpp`).
Verified: nro: the changed file compiles on the board; host tests: quick pass; switch: pending.

## v0.14.875 — Switch 2 USB drives: large transfers, recovery, up to four drives
One transfer is now up to 256 KB (before: four of 4 KB). A drive that stops answering is reset and comes back by itself (three times in a minute at most) instead of "unplug it and plug it in again". Up to four drives work at once, a hub included. The interface to `usb:hs` stays the new one (`usbhs_sw2_wire.hpp`), so a game started after the Hub does not hang. Idea from Fire 1.1.7, own code.
Verified: host tests: pass (`test_usbhs_sw2`); nro: built (Switch 1 and Switch 2); switch: pending (copy speed, unplug during a copy, two drives through a hub, exit from the Hub, a game after it).

## v0.14.874 — Switch 2: the console's own decoder plays videos
H.264, VP8 and VP9 up to 1920x1088 and AV1 up to 3840x2160 (8-bit) go through the hardware decoder of libounce, and the GPU draws the picture at its full size. Before, the CPU decoded everything and the picture was cut down to 1280x720. HEVC, 10-bit, interlaced and larger files stay on the CPU; when the decoder refuses a file, the CPU goes on from the same place. The log names the way: "hardware" or "software, <reason>". Idea from Fire 1.1.7. Switch 1 already used its hardware.
Verified: host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending (colours and orientation, 1080p60, AV1 4K, jumps, sleep, several files in a row, files on the CPU).

## v0.14.873 — the partitions of the internal memory over MTP and FTP, read-only
New switch "NAND backup (read-only)", off by default, in Settings → PC access → FTP (folder `bis`) and MTP (drive "NAND backup"): one file for each partition, for a backup without a payload. A write, a delete and a rename are refused. Idea from Fire 1.1.7, own code (`nand_read.hpp`: aligned reads, host test).
Verified: host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending (list of partitions, UserDataRoot.bin over 4 GB by MTP, FTP resume, emuMMC, PRODINFO on Switch 2).

## v0.14.872 — error reports name the file and its holder; Kefir Shell is its own app
A file operation that fails now logs its step, the file, what is at that path, who holds it and which programs run (`fs_diag`, `[FS]` lines): unzip, copy, move, delete, app start, record delete (reports 43, 22, 28, 21, 24). A locked file gets one second of retries. An app folder is deleted entry by entry (28); 0x410 on deleting a game record means "already gone" (21). A clean shutdown no longer fills the reports.
A `.7z` of an app update (RetroArch nightly) is unpacked as a stream with `archive::Extract` and logs its reason; PhysFS, which failed on it, is gone (44).
Our Onyx Shell fork is "Kefir Shell" in Updater, Apps: the newest version comes from `rashevskyv/onyxshell`, and the App Store does not offer the original as its update (it did: the store has 1.0.386 of the author). Installing the original over it asks first.
Verified: host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending (no false Onyx Shell update; delete an app with its folder; update an app that runs; update RetroArch).

## v0.14.871 — Switch 2: tick the places of a mod, NX2 Relink, releases for loaders
"Where to install the mod?" is a tick list: kaiHEN, NX2 Flow, N Launcher, NX2 Relink, BreRun; any number of them. A release packed for the loaders (`nx2-flow/<id>/mods/`, `switch/n-launcher/<id>/mods/`, e.g. Splatoon Raiders UA) is now recognised and copied into the game's `mods/` folder of each ticked place, `/nx2-relink/<folder>/mods/` included; its folder sync entries go to Updater, Apps for those places only. Before, "Install as mod" found no mod files in such an archive.
Verified: host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending.

## v0.14.867 — settings: "Do not send error reports" is now "Send error reports"
The row says what happens: On (the default) sends the report, Off sends nothing. The `[report] disabled` key and the behaviour do not change. Docs: the two About Hub screenshots and the EN/UK texts; docs shots keep the default.
Verified: host tests: quick pass; nro: built (DocsDemo, Switch 1); switch: pending.

## v0.14.866 — FTP: a file does not stay busy after a lost transfer
Three cases kept a file open ("Device or resource busy": no delete, rename or upload). 1) An aborted download whose client kept the session: Horizon's poll reports the dropped data connection as an error alone, and the loop waited for IN or OUT only; now it goes on and `send()` returns the error (`patch_ftpsrv.cmake`, block 9). 2) A second RETR/STOR/APPE/LIST/NLST in one session during a transfer wrote over the open file handle of the first: now the answer is 450 (same block). 3) A client that vanished without closing the connection (PC asleep, Wi-Fi lost): now the session ends after 60 s of silence (keepalive in `HubFtpBsdAccept`, the BSD default is 2 hours). The web server's `/download` already freed the file.
Verified: host tests: pass (new `tests/test_ftpsrv_busy.c` runs the real library); nro: 0.14.878, the first build with all three; switch: 474 aborted downloads, 0 busy files (before: 6 of 10), 19 abort cases good, a vanished client's file free after 63 s (measured on 0.14.871).

## v0.14.864 — USB drives: a big drive opens at once, "USB storage" off is a full off
Hub stood still for ever when a drive was opened (v0.14.840 log): the free space thread and the file browser waited for each other inside libusbhsfs. The Fire 1.1.7 fixes of v0.14.861 removed that; the free space count still held the drive for 2000 commands (1 TB exFAT), now it reads 64 KB at a time (17 commands). New host test with the real library code (`tests/test_libusbhsfs.sh`): the old library hangs in it, the new one opens the folder. With "USB storage" off no code path starts the drive stack (before: `GetStdio()` and the end of MTP did); an MTP session that the cable started no longer leaves "USB storage" off for the next start. The log has the time of the free space count and of a folder scan.
Verified: host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending on both consoles.

## v0.14.863 — an NSP / NSZ can carry a translation as a mod
`kefir_pack.json` + `kefir_mod*.zip` next to clean titles: after the install (card, MTP, FTP, USB) Hub asks once and installs the mod with its name, version and forced game language. File browser row "Install the mod from this package". Packages with the translation inside the titles work as before. SWUK Shop NX 0.5.53 builds both kinds (`patch-mod`, `bundle-mod`). Format: `docs/dev/NSP-EXTRAS-DESIGN.md`. Saves in a package: design only.
Verified: host tests: pass; nro: built (Switch 1 and Switch 2, before v0.14.862 was committed); switch: pending, with DBI and Fire too.

## v0.14.862 — video: right jumps in .ts/.mpg, Switch 2 colours and turned videos (ideas from Fire 1.1.7)
A jump in .ts, .m2ts, .mpg and .vob starts at a key frame. The sound and picture from before a jump no longer set the clock, so a jump while paused shows the new picture (all formats). Switch 2: right colours for HD, phone videos upright, player threads on every core. kaiHEN reload: HOME is blocked, time limit of 2 minutes when the new HEN answers. plan.md phase FR.
Verified: host tests: pass (video jumps in WSL, the boards have no FFmpeg); nro: built (Switch 1 and Switch 2); switch: pending.

## v0.14.861 — USB drives: fixes from Fire 1.1.7, one place for the mount options
Switch 1. From NaGaa95/sphaira 6382839e: pulling a drive out during a copy does not hang, every partition of a GPT drive mounts, a write to a read-only NTFS drive is an error, right sizes over 2 TB. Ours: closing Hub does not hang when a drive goes away at that moment; hidden files and the NTFS journal replay stay on after the read-only switch (nine places set the options, now one).
Verified: host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending.

## v0.14.860 — settings: positive names, one "Send to server" choice
"Skip ..." switches are now "install / verify" switches (stored config unchanged), with the same names in Settings, the queue panel and Install Options. "Auto-sync after backup" + "Upload auto backups" are one choice "Send to server": Nothing / Auto backups / All new backups. 25 languages, docs, videos' texts.
Verified: host tests: pass; nro: built (Switch 1 and Switch 2); switch: pending.

## v0.14.859 — file browser: the unused side fades, sources rows have gaps
No grey sheet over the unused side or split pane: its content fades. The cursor ring no longer covers the next source. Narrow sources fit long names; free size only when "free / total" has no room.
Verified: host tests quick: pass; DocsDemo nro: built; Eden: onyx, default, white, switch2 dark seen; switch: pending. Doc screenshots: file browser set retaken (9 screens, en + uk).

## v0.14.858 — Settings menu: new categories and folders
General, Appearance (Screensaver, Screen during long work), Games, Saves, Homebrew, PC access (FTP, Web server, MTP with a server lamp), Sources, About Hub. 3 duplicate rows and 2 dead toggles removed, reserve free space rows added, the screensaver can be turned off on Switch 2. Docs, video scripts and UI names follow; screenshots are not retaken yet.
host tests: pass | nro: built (Switch and Switch 2, bc250-2; the tree also had another session's file browser work) | switch: pending (walk every category; lamps on folder rows in Onyx and one other theme)

## v0.14.857 — Forwarder address space and screen off timeout fixes
Settings → Homebrew → Forwarders no longer reads past its list when 42-bit is stored; the queue panel knows the 3 min screen off timeout.
host tests: pass | nro: not built alone (built with the next version) | switch: pending

## unreleased
docs: EN and UK drafts for the paste name collision and for DNS or timeout failures that offer no report (v0.14.856).

## v0.14.856 — Error reports: saves, store, paste, network errors
A save record without data no longer stops a backup (report #40). A paste of two names that become one Latin card name stops instead of overwriting. DNS and timeout failures show as connection problems with no report (#20, #41, #42). A failed store extract or unreadable uninstall list is an error. LAN probes and NTP no longer delay screens or exit.
host tests: pass (quick) | nro: built (Switch and Switch 2, bc250-2) | switch: pending (back up all saves with empty records; install a store app with DNS broken; paste "má" and "mạ" together)

## v0.14.855 — Settings sources split by section (no behaviour change)
The two settings files over 600 lines are split: builders for FTP/MTP, Saves and the screen settings have their own files.
host tests: pass (quick) | nro: not built | switch: pending

## v0.14.854 — File Browser: the narrowing no longer clips the left edge of the files
The list view (clip and touch area) moves with the rows; opening the File Browser no longer replays the shade from the start.
host tests: pass | nro: see v0.14.853 entry | switch: pending (touch on the file icons and on the narrow sources)

## v0.14.853 — File Browser: no pane frame, the unused side is shaded, sources narrow with an animation
The rectangle around the active pane is gone (also in the split screen). With the sources docked, the side without the cursor is shaded, and the sources are 80 px narrower while the files are used.
host tests: pass | nro: built | switch: pending (all themes: LEFT/RIGHT both ways, list and grid, split screen, sources list opened over a pane)

## v0.14.852 — Unpack FW 21+ compressed NACP titles on Switch 1 and 2
Unpack `titles_data_format == 1` raw-DEFLATE title blocks in place before reading NACP names in the Games list, cheats scanner, profile export, installer, and forwarder check; remove the Switch-2-only guard and broken 0x3215 offset fallback.
host tests: pass | nro: not built | switch: pending (verify Zelda BotW & TotK names and publisher in Games list)

## v0.14.851.1 — OpenPak v0.7.0 (robot)
Patch folders +0/-0, 89 files.
host tests: pass (quick) | nro: built (CI) | switch: pending

## v0.14.851 — Integrate report fixes
Merge the report fixes with the current development branch. host tests: pass | nro: not built | switch: pending

## v0.14.850 — Preserve conflicting SGB folders
Offer to move existing SGB folders to unique backups before downloading bsnes BIOS files. host tests: pass | nro: not built | switch: pending

## v0.14.849 — Prefer Switch bsnes BIOS paths
Select flat Super Game Boy BIOS files for RetroArch and include them when the installed bsnes core is selected. host tests: pass | nro: not built | switch: pending

## v0.14.848 — Continue past download path conflicts
Skip and explain file-versus-folder collisions without stopping the rest of a download queue. host tests: pass (quick) | nro: not built | switch: pending

## v0.14.847 — Explain the open-file limit
Explain FAT filesystem open-file limit errors and suggest closing apps or restarting. host tests: pass (i18n) | nro: not built | switch: pending

## v0.14.846 — Show the path of failed homebrew deletion
Show and log the file or folder that could not be removed; cancellation no longer opens an error. host tests: pass (quick) | nro: not built | switch: pending

## v0.14.845 — Retry timed-out app downloads
Retry interrupted HTTP GETs to memory and explain an app download timeout. host tests: pass | nro: not built | switch: pending

## v0.14.844 — Respect canceled downloads
Cancel theme, Themezer screenshot and cheats-pack downloads without reporting a network error. host tests: pass (quick) | nro: not built | switch: pending

## v0.14.843 — Remove stale app store records
Finish uninstall when the app NRO is already absent and report failures removing package metadata. host tests: pass (quick) | nro: not built | switch: pending

## v0.14.842 — Explain missing game records
Explain Ns title-not-found errors and log the failed game deletion stage. host tests: pass (quick) | nro: not built | switch: pending

## v0.14.841 — Explain app download DNS failures
Distinguish an unresolved download server from other connection errors and suggest DNS checks or retrying later. host tests: pass | nro: not built | switch: pending
## v0.14.840.8 — Build fix for v0.14.840.7
v0.14.840.7 did not build: `nro.cpp` lacked the include of `sd_name.hpp`.
host tests: pass (quick) | nro: not built | switch: pending (as v0.14.840.7)

## v0.14.840.7 — Names in any language reach the card; Themezer folders are Latin, short and one per pack
Report #38 (KH-DB3G2, a theme by "trường-bùi", 0xD401): for a non-Latin path `sd_name.cpp` gave libnx a pointer into a `std::string`, but the kernel sends 769 bytes from it, so the call failed whenever the memory behind the string could not be sent. It could hit any non-Latin path to the card since v0.14.788, depending on what lay in memory. Every path now goes from a buffer of the full size.
`sd_name.hpp`: Vietnamese, Romanian and wide letters become plain Latin (other scripts still their code, `u65e5`), broken UTF-8 can no longer turn into "/" or a zero byte, names over 120 characters are cut between letters with a hash. What v0.14.788-840 left on the card is still found. Themezer: paths under 240 characters, the pack id in the folder when the name or author had to change; NXThemes Installer and other programs get the name that is on the card. Web upload drops dots and spaces at the end of a name. Known limit: outside Themezer two names with the same spelling ("мій", "мії") in one folder are still one file.
host tests: pass (quick; new test_sd_name_wrap runs sd_name.cpp under the address sanitizer and fails on the old code) | nro: not built | switch: pending (Themezer: download and install a pack whose author has non-Latin letters; unzip and upload Cyrillic and Japanese names)

## v0.14.840.6 — Themes: Uninstall theme is back and removes the whole theme
The row is back (its removal in v0.14.840.2 was a misreading). It now removes what NXThemes Installer writes: `romfs/lyt` of the HOME menu, the user page and the player select, and the font of a theme, which used to stay. All or nothing: a part that cannot move puts the others back and is named in the error. The console restarts at once, there is no Later: Atmosphère keeps the old file list until a restart and aborts when the HOME menu reads a removed file. Translations stay. Logic in `theme_files.hpp`.
host tests: pass (quick with the new test_theme_files, i18n, doc labels, docs drafts) | nro: not built | switch: pending (install a theme and a font, Uninstall theme, check the default look after the restart; the same with a system translation installed)

## v0.14.840.5 — Translations and NXThemesInstaller download without the GitHub API
Report #32 (KH-J7AHF, KH-FJBKX): api.github.com answered 403 (60 requests an hour per internet address), so the translation list did not load. When the release list fails, the zip addresses are now built from the tag (checked against all 7 releases). Themezer downloads NXThemesInstaller.nro from its direct address and then offers to install the themes that were just downloaded.
host tests: pass (quick) | nro: not built | switch: pending (Translate Interface after the limit; Themezer without NXThemesInstaller on the card)

## v0.14.840.4 — Clear messages for long paths and small saves; cancel is not an error
Extracting to a path over ~255 characters (report #37) says what the limit is and what to do; the old text named a wrong limit of 768. Restoring a backup larger than the console save (report #35) returns `SaveTooSmall` and points to Increase save size. Pressing B while the translation list loads (likely report #32) no longer shows a failed download. The first two no longer send reports.
host tests: pass (full except network) | nro: not built | switch: pending (the three messages)

## v0.14.840.3 — Delete files whose path is too long for the console
File Browser, mods: a folder with files over the ~255 character path limit (0x2EE602, report #36) moves to a short name in the card root and is deleted there; on an error or cancel what is left goes back. A file that the system holds for a moment (0xE02, report #34) is tried again for up to a second.
host tests: pass (quick; the header also against an in-memory card with a 255 character limit, not committed) | nro: not built | switch: pending (delete a folder made on a PC with paths over 255 characters; cancel in the middle)

## v0.14.840.2 — Themes: the row Uninstall theme is gone
Removed the row, its code and its five strings in every language (owner, 2026-12-28). NXThemes Installer removes themes. Docs EN/UK and README follow; the `themes-list` screenshot still shows the row and must be retaken.
Undone in v0.14.840.6: the owner asked for a row that works, not for its removal.
host tests: pass (quick, i18n, doc labels) | nro: not built | switch: pending (Tools → Themes opens, no such row)

## v0.14.840.1 — Close every JPEG after loading it
`ImageLoadFromFile` opened JPEG files through `nj::Image{path}`, which never closes them. Each Themezer thumbnail, Ownfoil picture and JPEG preview kept one file handle, until the card refused to create or open files (reports #18 / KH-NRT1H; likely #31). The file is now read and closed by the Hub, and decoded from memory.
host tests: pass (quick) | nro: not built | switch: pending (Themezer: browse 10+ pages, then download a pack and start a homebrew app)

## v0.14.833.2 — OpenPak v0.6.3 (robot)
Patch folders +0/-0, 89 files.
host tests: pass (quick) | nro: built (CI) | switch: pending

## v0.14.840 — Align Game Details header and four-column saves table
Move Languages and Mods hints inside their focus frames, align the six right-hand stats, and lay out Saves in four columns with full monospace save IDs. host tests: pass (quick + i18n) | nro: built (Switch 1 + Switch 2 via bc250-2) | switch: pending

## v0.14.839 — Explain homebrew launch failures
Show the NRO path on launch failure and explain missing or invalid files. host tests: pass (quick) | nro: not built | switch: pending

## v0.14.838 — Explain Themezer storage failures
Report Themezer download storage errors, clean temporary files and update cached validators only after a successful replacement. host tests: pass | nro: not built | switch: pending

## v0.14.837 — Fix Ukrainian language name
Capitalise British English in Ukrainian. host tests: pass (i18n) | nro: not built | switch: pending

## v0.14.836 — Refresh the HOME icon from Album
On Switch 1 emuMMC, recreate an existing Hub forwarder after an applet launch. host tests: pass | nro: not built | switch: pending

## v0.14.835 — Group game installers
NXLoad, TorrentShopNX, pipensx and other game installers sort into Installers; DBI goes into Tools. Animated focus moves between game tabs and file-browser panels.
host tests: pass | nro: not built | switch: pending

## v0.14.833.1 — OpenPak v0.6.2 (robot)
Patch folders +0/-0, 89 files.
host tests: pass (quick) | nro: built (CI) | switch: pending

## unreleased
- Agent tooling uses the local SpannerCG index and syncs it at session start; `/graphify` remains a compatibility entry point.

## v0.14.834 — A translation names its mod
- Game Details → Mods shows `translation.name` from `kefir_translation.json` instead of the folder name. Host tests: quick pass; NRO: pending; Switch: pending.

## v0.14.833 — Fix Switch 2 game-transfer compilation
- Mark the Switch 1 receive picker as intentionally unused on Switch 2. Host tests: full pass; NRO: pending; Switch: pending.

## v0.14.832 — Fix game-share update ID formatting
- Match the format specifiers to the unsigned long long returned by `strtoull` in the ShareBridge response and log. Host tests: full pass; NRO: pending; Switch: pending.

## v0.14.831 — Animate selection in confirmation dialogs
- The focus outline now moves between buttons in option dialogs. Host tests: full pass; NRO: pending; Switch: pending.

## v0.14.830 — Animate focus in custom menu controls
- Extended the moving focus outline to game detail counters, App Store actions, Storage Manager rows, and Ownfoil title screenshots and add-ons. Host tests: full pass; NRO: pending; Switch: pending.

## v0.14.829 — Auto-switch Switch 1 HTTP game share to ShareBridge when Switch 2 pulls an update
- Added `sphaira/include/update_share_handoff.hpp` (unit tests in `tests/test_update_share_handoff.cpp`) with pure helpers for the HTTP `/games` → ShareBridge (TCP `55555`) handoff. Switch 1's `/games` JSON now includes `update_version` and exposes `GET /games/share-update?id=<16 hex>`, which closes the non-background HTTP box and starts `updates_transfer::Send(app_id, name)` on the main thread (debounced 3 s). `update_share::Connect()` now closes `s.fd` cleanly on retry/failure. On Switch 2, both `Receive game update` (fallback probe when port `55555` is closed) and `Receive games → Wi-Fi` now trigger `/games/share-update` and retry connecting to ShareBridge automatically (direct confirm for a single game, `PopupList` when multiple games have updates); Switch 1 → Switch 1 HTTP game sharing is unchanged.
- host tests: full pass (`tests/run.sh`); nro: not built; switch: pending (Switch 1 HTTP → ShareBridge auto-handoff to Switch 2).

## v0.14.828 — Animate focus between list and grid items
- The selection outline follows an Onyx-style spring between items in shared lists and grids, including File Browser. Host tests: full pass; NRO: not built (changed UI translation units compiled); Switch: pending, including scrolling, split view, folders and rapid navigation.

## v0.14.827 — Fix curl cache race, add default connect timeout, and harden Themezer catalog loading
- Guarded `Cache::get()` with `m_mutex` and checked `m_root`/`m_json` in `download_cache.cpp` to eliminate concurrent races across the 4 startup download threads. Set a default 15 s `CURLOPT_CONNECTTIMEOUT` in `download_curl_transfer.cpp` so stalled hosts cannot block the 4-thread pool for libcurl's 300 s default. `Themezer::PackListDownload()` now drops `Flag_Cache` on GraphQL POST (`Cache-Control: no-store`), uses `Priority::High` with `Timeout{10, 30}`, handles a failed `ToFileAsync()` queue result, and logs the HTTP status on failure.
- host tests: quick pass (`tests/run.sh --quick`, `test_motion` flaked once and passed on rerun); nro: not built; switch: pending (Themezer catalog load after reboot).

## v0.14.826 — Fix Themezer double-slash path and report online download/FS errors to tracker
- Added `sphaira/include/themezer_path.hpp` (tested in `tests/test_themezer_path.cpp`) to strip trailing slashes on `THEME_FOLDER` (no more `//` paths rejected by `sdmc:` rename) and trim leading spaces and trailing dots/spaces on segments; `themezer_ops.cpp` logs failed Themezer downloads with URL, path, and HTTP code; `download_curl_transfer.cpp` logs `CreateDirectoryRecursivelyWithPath` and `safe_swap::Swap` failures with `errno`. Routed the two codeless `ErrorBox` calls in `cheat_download_menu.cpp` through `App::PushErrorBox(Result_FsUnknownStdioError, ...)`, updated `report.cpp` to retry after transient `State::Failed` sends instead of caching failures for the session, and removed 19 online download and FS error codes from `ShouldShowIssue()` exclusions (genuine offline errors are still intercepted by `net::IsOfflineError`).
- host tests: full pass (`tests/run.sh`); nro: not built; switch: pending (Themezer download, online error reporting).

## v0.14.825 — Guard Switch 2 update receive, add Send game update to Games actions, and clarify transfer hints
- `CheckOffer` now rejects patch keys with `version == 0` or `install_type != 0` (unit tests added in `tests/test_update_share.cpp`). `InstalledUpdate` checks application records when `GetMetaEntries` returns empty so unknown games fail with `Result_UpdateGameUnknown` on Switch 2 as well. Added diagnostic logs for `nsGetRequestServerStopper` failures, `RequestReceive` key fields, and local `installed`/`not_advised` state, plus `NsError_InvalidArgument` (`2016-0830` / `0x67C10`) name and description while keeping auto-reports enabled for Issue #17 diagnostics. Added `"Send game update"` directly to `Games → Actions` and game details when a single game has an installed update, and clarified USB/Wi-Fi transfer hints (all 27 i18n files updated).
- host tests: full pass (`tests/run.sh`); nro: not built; switch: pending (Issue #17 retest on Switch 2 with DBI backend qt / Switch 1 → Switch 2 `Send game update`).

## v0.14.824 — Classify FS MMC I/O errors and reject invalid cheat imports cleanly
- `error_box_codes.cpp` maps Horizon OS FS description range `3500..3999` (`0x1BA602` / `2002-3539`) to `FsError_MmcAccessFailed` with storage-check advice and suppresses auto-reports. `ImportManualCheatFile` returns `Result_FsInvalidType`/`Result_FsEmpty` instead of bare `1`; `CheatGameSelectMenu` shows an `OptionBox` for invalid cheat files; `cheat_download_writer.cpp` returns `Result_FsEmpty` and propagates the real write error.
- host tests: quick pass (`tests/run.sh --quick`); nro: built (`ReleaseWithInstall` and `Switch2`); switch: pending (manual import of a non-cheat `.txt` file).

## v0.14.823 — Last entry wins on duplicate keys in supported_firmware
- `fwguard::SupportedByList` and `fwguard::InstalledSupported` now let the last valid entry win when `nx-links.json` contains duplicate Kefir release keys (regression from the Kefir 947 regex overwrite).
- host tests: quick pass (`tests/run.sh --quick`); nro: not built; switch: pending.

## v0.14.822 — Propagate forwarder error and classify download/archive errors
- `InstallKefirHubForwarder` and `PointHubForwarderAtHbmenu` now return `Result` instead of `bool`, so icon-update and Hub-copy-deletion failures surface the real `ns`/`owo` code instead of `Result_FsInvalidType`. Added `Result_GameUpdatesListDownload` to `net::IsOfflineError`, added `SphairaError_GameUpdatesListDownload`/`Parse` labels, descriptions for download/checksum/archive/empty-NSP errors, and suppressed auto-reports for `Result_GameUpdatesListDownload`, `Result_AppstoreFailedMd5`, and `Result_UnzOpen2_64`.
- host tests: full pass (`tests/run.sh`); nro: built (`ReleaseWithInstall` and `Switch2`); switch: pending (replace-hbmenu icon error path, offline game-updates check, App Store checksum/archive failure messages).

## v0.14.821 — Fix ams:su session retry, firmware cancel, and NCM 210 handling
- `_amssuInitialize` retries `sm::OutOfSessions` (`0x615`) briefly while a prior `ams:su` session closes; `amssuSetupUpdate` returns `2016-0290` when the transfer memory buffer is still held from an earlier attempt in this boot (instead of `0xD401`). `InstallFirmware` reuses the already-validated `use_exfat` flag (skipping a redundant `ValidateFirmware` pass) and ignores `Result_TransferCancelled`. Added `Module_Sm`, `NcmError_SystemUpdateNotFoundInPackage`, and `SmError_OutOfSessions` labels/descriptions (`NCM 210` no longer files auto-reports).
- host tests: not run; nro: not built; switch: pending (firmware update, cancel during prepare and retry, invalid firmware folder).

## v0.14.820 — Fix cheat BID filter, USB dump cancel, orphan save delete, and NSP storage guard
- Cheats ignore non-BID `.txt` files (e.g. `toggles.txt`) and validate BID before rename; USB S2S dump cancellation returns `Result_TransferCancelled` instead of `0xFFFF` and suppresses the error box; save deletion skips pre-delete backup for orphan USER records missing with `FsError_TargetNotFound`; `BuildContentEntry` rejects invalid/inactive NCM storage IDs before querying metadata.
- host tests: not run; nro: not built; switch: pending (cheat files with `toggles.txt`, cancel USB S2S dump, delete orphan save record, dump forwarder/unmounted title).

## v0.14.819 — Split error code tables into error_box_codes.cpp
- Pure file split: moved module/code names, descriptions, `FormatResult`, and `ShouldShowIssue` from `error_box.cpp` to `error_box_codes.cpp` (no behavior change).
- host tests: not run; nro: not built; switch: pending.

## v0.14.818 — Fix the CI build: memalign instead of std::aligned_alloc
- `FileServer::Start()` in `update_share_server.hpp` uses `memalign` (`<malloc.h>`) instead of `std::aligned_alloc`, which is missing from the CI `devkitpro/devkita64:20250728` image.
- host tests: quick pass (`tests/run.sh --quick`); nro: built (`ReleaseWithInstall` and `Switch2`); switch: pending (not needed for CI build fix).

## v0.14.817 — Bypass folder blur while investigating a hang
- The folder keeps its compact panel with a cool tint and without GPU blur while an open-folder freeze is investigated. Network-storage connection progress now uses translated text; RM/SR badges in the games list sit one pixel lower.
- Numbered NUP, NSP, NSZ and XCI parts show their total size and read available icons. Host tests: full pass; nro: rebuilt for Switch 1 and Switch 2 pending; Switch: pending for this exact revision.

## v0.14.816 — An open Homebrew folder is a compact frosted-glass panel
- A smaller centred panel over the dimmed top level, with smaller rows, tiles and cards. The glass is blurred by the deko3d 2D engine (the framebuffers got `Usage2DEngine`, nanovg is flushed once per frame while a folder is open). Switch 2 has no blur: the panel is almost opaque.
- host tests: not run; nro: built; switch: failed (Switch 1 freezes when opening a folder with blur enabled).

## v0.14.815 — An open Homebrew folder uses the layout of the menu
- The folder is a large panel and shows its apps as list, icons or detailed cards, like the menu. The dimmed rows behind it (stripes under the mini icons, lost "Folder" text) are gone. List rows of all menus are centred vertically.
- The HB Menu layout is removed from every menu, together with the sideways list mode. A saved HB Menu choice becomes the card layout.
- host tests: quick pass; nro: built; switch: pending (every layout, root and folder; touch; a list in another menu; a console that had HB Menu selected).

## unreleased — finished docs and all screenshots in the new Onyx look
- docs: the drafts are finished text now (EN and UK), and the pages agree with the code. `file-browser.md` keeps its drafts on `dev`: another session edits it; branch `docs` has its finished text (merge it with `git merge-file`, base 439e7f6d).
- docs: 105 screens retaken in English and Ukrainian with demo build 0.14.785 (new Onyx), saved with 256 colours (80 MB → 18 MB). Recipes and fixtures follow the current menus. No picture shows the owner's network name or address any more.
- docs: three recipes are marked `user`, because a normal run gives a wrong picture: `file-browser-network-list` needs an FTP server, `users-launch-reminder` needs emuMMC, `system-tools-fan-curve` needs the services `tc` and `fan`. The last two were taken with a patched copy of the demo build.
- tools: the shooting script waits for the first frame of Eden and turns off hints, the auto backup card and auto-update.

## v0.14.814 — Repair the MTP patch test fixture
- Include the heap and database sources required by the current libhaze patch chain in its test fixture. Host tests: full suite passes; nro: not built; switch: pending.

## v0.14.813 — Return safely from downgrade fix on Mariko
- After restoring Hekate to payload.bin, the downgrade-fix script performs the same full Mariko restart as the other TegraExplorer scripts. Host contract and interpreter simulation: pass; nro: not built; switch: pending.

## v0.14.812 — Show split NUP metadata and icons
- Games from files reads numbered NUP parts together for the icon, title and memory badges. host tests: NUP pass; full suite fails existing Tegra and MTP contracts; Switch 2 syntax: pass; nro: not built; switch: pending.

## v0.14.811 — Folder panel follows the approved layout
- Homebrew folder panels adapt to their contents, scroll larger lists, keep the background icons, and use the Hub's controller glyphs. The options sidebar keeps the folder and selection in place.
- host tests: quick fails on existing Tegra script contract; Switch 1/2 syntax: pass; nro: not built; switch: pending.

## v0.14.810 — Folder panel and EmuRadar categories
- Homebrew folders open in an animated panel over the main list; folder removal and permanent app deletion are separate. Game installers have their own category, and EmuRadar package directories improve matching and reclassification.
- host tests: Homebrew pass; quick suite fails on existing Tegra script contract; nro: not built; Switch: pending.

## v0.14.809 — Update bundled TegraExplorer
- Include the locally updated TegraExplorer binary. Its changes and console behavior are unverified; host tests: failed (Tegra contract and MTP patch fixture); nro: not built; switch: pending.

## v0.14.808 — Restart Mariko after TegraExplorer operations
- Restore Hekate before a full reset on Mariko; update the Tegra script contract. Host tests: failed (downgrade_fix.te contract and MTP patch fixture); nro: not built; switch: pending.

## v0.14.807 — The sort by category is a flight: icons move into their folders
- Homebrew: when the sort moves apps, their icons fly in an arc into the folder, one after the other. The other rows slide to their new places, a new folder fades in, and the folder bumps; its picture and its app count change when an icon lands. "Put everything back" plays it backwards. The first tidy is slow and high ("Show"), every other move is quick. A button, a scroll or a touch ends the flight at once.
- Homebrew: a new app on the card fades in and is seen on the top level for a moment before it moves.
- Homebrew: a new list keeps the pictures that are loaded. Before, each new app on the card made every icon blink through the default picture.
- "Keep the folders" no longer turns "Sort new apps automatically" on. "Put everything back" also forgets the category of a folder of yours that the sort only reused. When the folders file cannot be read, a manual folder action no longer saves over it. A folder change that cannot be saved no longer shows on the screen.
- host tests: failed (Tegra script contract and MTP patch fixture); nro: not built; switch: pending.

## v0.14.806 — The background keeps the colour of the theme under a progress window
- When a progress window (check of the saves, copy, install) was fully open, the page under it was no longer drawn and the bare teal clear colour showed. It was the same in every theme, so the screen changed colour with one jump. Now the background of the current theme stays.
- The flashes from 0.14.799 are checked in the emulator with 12 saves (Onyx): before about 14 jumps of brightness in one check, now one smooth change.
- host tests: pass (quick); nro: demo built, console build pending; switch: pending.

## v0.14.804 — File browser: the size of a storage is never cut
- Two large sizes ("888.88 GB / 888.88 GB") get a slightly smaller text. After 0.14.803 they had half a pixel of room under Onyx. Only the saves start lower under their tabs, the games of Switch 2 stay where they were.
- The new margins of 0.14.803 apply to every theme, the overlaps were seen under Onyx. The module manager now says "Running: 0 / 4" in the language of the user.
- host tests: pass (quick); nro: changed files compile, full build pending; switch: pending.

## v0.14.803 — More room around the texts of buttons, no text over text or under a frame (Onyx)
- Dialogs: two buttons share their row so that both texts have the same margins. "Cancel | Link and reboot" in Ukrainian has 49 px on each side, the tightest Ukrainian pair 32 px (before: 11 and less).
- All 108 Ukrainian screenshots looked through. The frame of a selected row is no longer cut left and right in the four cheat lists and in the module manager, where the right text was cut too. The firmware downgrade warning gets as high as its text. "Sysmodule RAM" no longer lies under its numbers. A long description in Console Transfer scrolls. The name of the first backup group stands under the tabs, not behind them. The size of a storage, the owner of a backup and the heads of the fan curve list have margins.
- host tests: pass (quick; button pairs and the downgrade warning measured in 27 languages with the font of Onyx); nro: changed files compile, full build pending; switch: pending.

## v0.14.802 — Shop: the "New" tag of a found server is as wide as its text
- The tag had 70 px in every language, the French text needs 84. The same rule as the "Installed" tag next to it.
- host tests: pass (quick); nro: changed file compiles, full build pending; switch: pending.

## v0.14.801 — Dialog buttons: a long text no longer runs over the frame (all themes)
- Two buttons in one row shared it in half. "Link and reboot" in Ukrainian was wider than its frame, next to a nearly empty "Later". Now the long button takes the room that its neighbour does not use, and the text keeps a margin of at least 16 px inside the frame. The same for the dialogs with three or four buttons and for the downgrade warning.
- The "Hold A..." button is wider: the text left its frame in Kazakh, Spanish and Polish.
- host tests: pass (quick, new `test_button_row`; the fixed button texts of the dialogs measured in 27 languages with the font of Onyx); nro: changed files compile, full build pending; switch: pending.

## v0.14.799 — No flashes while saves are checked before a bulk restore (all themes)
- Each save without a slot on the console got a new "Checking backups..." box. The page under it went away at once, but the shade faded in, so a bright empty screen flashed for every save. Now the page stays until the box is fully open, and a box that follows another one goes on without an animation. The "Screen off" hint no longer blinks between the boxes.
- host tests: pass (quick); nro: changed files compile, full build pending; switch: pending (restore several saves that are not on the console: the box must stay still).

## v0.14.797 — Switch 2: a USB drive works again, without the message that hangs the next game
- Switch 2: `source/usb/usbhs_sw2.cpp` takes the place of libounce's `usbhs.c`. It opens `usb:hs` the way firmware 23 wants it: with a filter for USB drives. The old message (a bare process handle) is what hung the next game; the linker no longer takes that code at all. The facts about the service come from usbtool-ns2 and the usbms fork for Switch 2, the code is our own.
- Switch 2: libusbhsfs gets a drive loop that sees a drive come and go, flushes the write cache a second after a write and before the release, and no longer reports a refused read or write as good.
- Limits: one drive at a time, the first slot of a card reader; after a read or write error the drive must be plugged in again; a phone by cable stays off.
- host tests: quick pass (new `test_usbhs_sw2`); nro: Switch 2 built, no old `usb:hs` code in the ELF, Switch 1 built (both before two last fixes in Switch 2-only code); switch: pending (see the drive, copy both ways, then close the Hub and start a game, 3 times; the same with HOME while the drive is in).

## v0.14.796 — a new version or commit compiles one file, not the whole Hub
- build: the version and the commit hash are compiled only in `app_version.cpp` (made from `sphaira/source/app_version.cpp.in`). Before, they were compiler flags, so each bump compiled about 500 files. Use `app_version.hpp` for them and do not put them in a header or a flag again.
- build: a new configure no longer touches the sources of ftpsrv, libhaze, libsmb2, libnxtc, libnfs and libusbhsfs. An existing build folder compiles in full one last time.
- host tests: quick pass; nro: built, a bump and a new commit compile 1 file each (0.14.788 code), the version texts and the NACP are the same as before; switch: pending.

## v0.14.795 — homebrew goes into folders by category
- Homebrew: apps go into folders by category (ports, recompilations, decompilations, emulators, games, tools). The first time Kefir Hub asks if you want to keep it, and once more after the next restart of the console; "Put everything back" undoes it. The folders are virtual: no file moves. Apps that you placed yourself and starred apps stay.
- New apps are sorted by themselves (you can turn this off), and Options has "Sort by category" for everything on the top level or for the marked apps.
- `homebrew_folders.txt` is now replaced as a whole, so a full card or a cut does not lose your folders. "Ports" and "Games" had a wrong word in several languages.
- host tests: quick pass (new `test_homebrew_autosort`); nro: DocsDemo built, no full release build yet; Eden: the first tidy, both questions, "put back", a new app, the menu with and without marks and a failed write are checked; switch: pending.

## v0.14.794 — an update keeps the theme, only a new install starts with Onyx
- The one-time move from the theme Default to Onyx (0.14.765, never released) is gone (owner, 2026-12-25). Every exit writes the theme to the config, so a console that had Default keeps it. A new install still starts with Onyx.
- host tests: quick pass, the file compiles; nro: not built; switch: pending (a config with `theme=romfs:/themes/default_theme.ini` and no `onyx_default_done` starts with Default).

## v0.14.792 — the folder icon stands in the middle of its row
- The own folder icon was centred together with its tab, so its body stood 3 px too low in the file lists. The body is in the middle now, in every place that draws this icon; the connection mark of the sources panel moved with it. Themes with their own folder picture are unchanged.
- host tests: quick pass, both files compile; nro: not built; switch: pending (look at the file browser and the sources panel).

## v0.14.791 — a plain message for a folder that only a PC can delete
- File browser: a folder that looks empty but cannot be deleted holds a name that the console cannot read (older Hubs could create one, see 0.14.788). Delete now says this and what to do, in a normal box instead of the red error box with a code. New text in all 27 languages.
- host tests: quick pass; nro: built; switch: pending (delete such a folder).

## v0.14.789 — Switch 2: the Hub never opens the USB host service
- Switch 2 only. The next game hung the whole console after the Hub closed. Test copies on the console (2026-12-25): the menu plus one call, opening `usb:hs`, hung at once; everything but this call was clean 2 times. The open fails there, and the Hub tried again every second to look for a phone. Fire keeps `usb:hs` off there for the same result ("every later program then hangs until a reboot").
- The open is stopped at the linker (`--wrap=usbHsInitialize`, `main.cpp`), so the phone search, libusbhsfs and the USB cable transfer cannot reach the service. USB drives and phones on a cable are therefore not available on Switch 2; no saved log shows one that worked. The MTP server uses `usb:ds` and stays.
- host tests: quick pass; nro: Switch 2 built (the real `usbHsInitialize` is not in the ELF), Switch 1 not built (all changes are under `NINTENDO_SWITCH2` / `__SWITCH2__`); switch: test copy clean 2 times; pending: this version (open, close, start a game, 3 times).

## v0.14.788 — Latin names on the SD card
- The console refuses, loses or hides a file or folder whose name has other than ASCII letters (0x202 for `enabled_Українізація`). Every path to the SD card now gets Latin letters: `Українізація` → `Ukrainizatsiia` (official table), `Pokémon` → `Pokemon`, `日` → `u65e5` (`sd_name.hpp`). A name that is already on the card stays as it is.
- The change is at the linker (`--wrap` of the `fsFs*` calls, `sd_name.cpp`), so copy, unzip, downloads, MTP, FTP and the web page all get it. It follows every open SD card file system, because the FTP server opens its own.
- host tests: quick pass (new `test_sd_name`); nro: built; switch: FTP on 23.6.0: create, write, read, list and rename with Ukrainian names; pending: MTP, unzip, the web page, the mod manager

## v0.14.787 — the download tiles, seen on a screen
- HB Menu layout: the big panel shows the caption of a tile as a text. It said "Author: -" and "Version: Downloading... 45%" (also for the Kefir Updater tile). List: the percent shows once. Grid: the megabytes have their own line.
- Texts: a shorter caption of NXLoad in both French languages (it left the card); the Kefir Updater tile in Latin American Spanish had the text of another message; two Hungarian captions were missing.
- docs: picture `homebrew-download-tiles` (EN, UK). A demo build can keep a download at a fixed progress (`<fixture>.progress`) and is always online. The shooting script stops only the Eden that it started, and does not start while another one runs.
- host tests: pass; nro: built (Switch 1, DocsDemo); all four layouts, Onyx, classic and white themes, cancel, remove, failure, notification and start checked in Eden with demo replies; switch: pending.

## v0.14.786 — download tiles for NXLoad, TorrentShopNX and pipensx in the Homebrew tab
- The three apps leave the Kefir package. When the card does not have one, the Homebrew tab shows its grey icon with a caption: **A** downloads the newest release from GitHub in the background, the icon fills with colour from the bottom up, and the app starts by itself. If another screen or a window is open by then, a message says that it is ready. **A** during the download asks before it cancels, "Remove" in the options hides the tile for good, and a deleted app gets its tile back. One download at a time; Switch 1 only.
- A file that is not a whole NRO (an error page, a cut download) is never installed. The two torrent apps are also in Tools → Software.
- host tests: pass; nro: built (Switch 1); switch: pending.

## v0.14.785 — no header and footer lines over the side menu
- The lines of the page are drawn after its widgets, so they crossed over an open side menu in every theme but Onyx. They end at its edge now, and the menu draws no lines of its own.
- host tests: pass; nro: built (Switch 1, Switch 2, DocsDemo), black, white and Onyx themes checked in Eden; switch: pending.

## v0.14.784 — Themezer asks again, a video in the browser can be moved, big files in a ZIP open
- Themezer (Fire 1.1.6, NaGaa95/sphaira): a page that failed to load is asked for again with **A** ("Try again") and when the menu comes back on top; it stayed failed until the menu was opened again. A new search forgets the old number of pages: **R** before the first page arrived read past the list and could close the app.
- Web page of the console (Fire 1.1.6, NaGaa95/sphaira): `/view` and `/download` answer a `Range` request (206) and an mp4 goes as `video/mp4`, so a video of the album can be moved to any moment (an iPhone plays nothing without both; not checked on a phone). One sender in place of two; the range parser of the games page is now a header with a host test.
- ZIP opened as a folder (our own fix): an entry over 64 MiB is decompressed while it is read. It went to memory whole, so a big one closed the app on copy, install and MTP. A damaged or cut entry gives "archive damaged"; it was copied short without a message.
- A copy that fails or is stopped deletes its unfinished file on the console's own storage; the file had its full size from the start and looked whole.
- host tests: pass; nro: built (Switch 1, Switch 2, DocsDemo); a 4.5 GB and a damaged ZIP entry, Range with a video in Chrome and Themezer checked in Eden; switch: pending.

## v0.14.783 — the Onyx theme looks and moves like Onyx Shell
- Onyx: the font (Onest), edges, row distances, corner radii and see-through cards of Onyx Shell; small texts are larger (Switch Lite); switches instead of on/off words; side menu and dialogs lie over the page without header and footer lines. Motion: rows fade at the list edge, the scroll bar shows only while the list moves, pictures fade in, the selected tile rises, closed dialogs and panels fade out, the hints on the main screen and Tools go away after 3.5 s. Other themes draw as before.
- New icons for folders, files, the tiles of Tools and Game Tools and the App Store marks, in every theme (files: except "Black alt-icons-SP"). They are drawn as shapes (`ui/vector_icon`), so they are sharp in the dock; 24 PNG files are gone. Pictures named by a theme of the user still work. A title id folder without a known name shows its id once; the id came back as the "name" when the control data has no readable name.
- host tests: quick pass | nro: built (DocsDemo, Switch 1), frames checked in Eden | switch: pending (frame rate with see-through cards, motion, text size on a Lite, the look on Switch 2)

## v0.14.782 — the Switch 2 build calls kaiHEN only, never Atmosphère
- Switch 2 only, the owner's rule: Atmosphère calls stay in the Switch 1 build. Gone from the Switch 2 build: the Exosphère config items (`splGetConfig` 65000 and up), the Atmosphère service check that libusbhsfs did at every start, the `dmnt:cht` cheat service, the emuMMC, Kefir and OpenPak checks at start, and hekate autoboot. The build has no `splGetConfig` left.
- paths: mods copied from a PC, mods of Nintendo Switch Online and mod archives go to `/kaihen/contents` (`/kaihen/exefs_patches` for archives), not `/atmosphere`. The FTP root no longer shows `atmosphere_contents`. The Switch 1 build did not change.
- this follows the rule; it is not yet proven that it ends the freeze of the next game after Kefir Hub.
- host tests: pass | nro: built for Switch 2, the changed files compile for Switch 1 | switch: pending: start the Hub, close it, start another game, several times; copy a mod over MTP and check that the game loads it

## unreleased — a docs page for Nintendo Switch 2
- docs: new page `switch-2` (EN and UK): what differs, what is not there, install, kaiHEN and apps, game updates, older versions, dumps, games from files, mods, saves, PC, problems. Facts are drafts; the prose comes at publish time. Three console shots are for the owner.
- docs: drafts for shipped features that no page named (EN and UK): archive.org downloads that go on after a restart, sort options, split archives; restore the required version of a DLC; a mod with the same name; idle screensaver; stop the auto backup; boot quarantine in the Trash; one-question firmware update; error 0x24410; 32-bit homebrew; a phone that only gives power; base games first in the queue.
- docs: the emulators page no longer shows draft notes as text (a draft inside a draft closed the comment too early).

## unreleased — the docs site builds again
- docs: five labels per language that are not in `en.json` are corrected (a renamed dialog, a removed BreRun entry, a text with line breaks, the WEB badge, the B button).
- tests: the demo fixture contract reads an archive.org archive list as HTML, the format `rom::ParseArchiveListing` reads; it expected JSON.

## unreleased — screenshots of the new file manager
- docs: File Browser shots retaken in English and Ukrainian (sources on the left, split screen, Sources over a pane, list, options, folder picker, image viewer, text editor, theme creator, Mount over). Five old recipes in `docs/site/shots.json` led to other screens and are corrected. Coverage rows for v0.14.778 and v0.14.779.

## v0.14.781 — a game without readable code is not hashed again on every start (Switch 2)
- Switch 2 only, follow-up of v0.14.780: when Kefir Hub runs inside a game whose code the system still refuses, the NUP collector keeps the older result. It read the whole game data again on each start.
- docs draft: the system can refuse the license also for a dump; the sure way is to start Kefir Hub from that game
- host tests: not run again (no host-tested code changed) | nro: the changed file compiles for Switch 2 | switch: pending (see v0.14.780)

## v0.14.780 — Kefir Hub asks for a game license only when you copy a game (Switch 2)
- Switch 2 only: at start the NUP collector no longer asks the system (es) for game licenses, and no license stays open until Kefir Hub closes. A dump or an MTP copy asks once per part and gives the license back at the end. This is one of two suspects for "the next game freezes after Kefir Hub"; the freeze is not proven fixed.
- A part the system refused is not tried again on every start (a game card and the game Kefir Hub runs inside are). A digital game appears on the MTP Games drive after one NUP dump, or when Kefir Hub was started from it.
- The license is asked before the ExeFS too: a dump of a digital game came out without its code. A game that an older version prepared without code is not on the drive until a new NUP dump.
- host tests: quick pass; full run: 3 contract tests fail, all outside this change (libhaze cancel patch fixture, an archive.org fixture, 10 doc labels) | nro: both changed files compile for Switch 2 | switch: pending (log at start: no `license` lines; start a game after Kefir Hub; dump a digital game as NUP: it has `exefs`)

## v0.14.779 — the error box closes with B and by touch
- The error box closes with B and with a tap on OK, not only with A. A launch path or argument line that is longer than the buffer of the loader is an error ("Failed to launch"); it was copied past the end of the buffer (NX-Link accepts any length). From Fire 1.1.6 (NaGaa95).
- host tests: pass (known failure: the http fixture) | nro: built (Switch 1 and 2) | switch: pending (close an error box with B and by touch)

## v0.14.778 — 3DS and PS Vita emulators get their memory layout (Switch 1)
- A 32-bit app that asks for the memory layout of a Nintendo 3DS, a PS Vita or one big heap (a "XEN0" record in the NRO) gets it, from Kefir Hub and from a new forwarder. The kernel patches of Kefir (Xenosphere series, Kefirosphere core 0029-0036) pick the layout by the NPDM name, and the Hub always gave the plain one. 3DS and PS Vita emulators get 4 CPU cores by default. From Fire 1.1.5 (both repositories), own implementation; the 64-bit Low39 layout is left out, because these kernel patches do not have it.
- host tests: pass (known failure: the http fixture) | nro: built (Switch 1 and 2) | switch: pending (start a 3DS or PS Vita emulator from the Hub and from a new forwarder; start a plain 32-bit app)

## v0.14.776 — the loader of 32-bit homebrew is hbl32 0.5.3 (Switch 1)
- Switch 1 only: hbl32 0.5.3 from Fire 1.1.5 (both repositories). The loader of 32-bit homebrew has a corrected exception handler, starts when memory is short, and keeps an app inside the memory layout it was started with.
- host tests: quick pass | nro: built (Switch 1) | switch: pending (start a 32-bit homebrew app)

## v0.14.775 — Kefir Hub does not close when the graphics memory is full (Switch 1)
- Switch 1 only (deko3d): nanovg gives an error when there is no graphics memory left, and Kefir Hub goes on. deko3d used to abort the app. A picture that does not fit is not drawn, and letters that did not reach the GPU are sent again with the next text.
- `assets/patches/nanovg-oom.patch` holds the nanovg-oom and nanovg-texture-recovery changes of Fire 1.1.5 (both repositories). `patch_nanovg.cmake` applies it as step 4.
- host tests: quick pass, Fire's nanovg out-of-memory test passes with the patch and fails without it (run by hand) | nro: built (Switch 1) | switch: pending (scroll long lists with covers: all text and pictures are there)

## v0.14.774 — a game shows its new name and icon after an update
- After an install the game list reads the name and icon of the game again, past the title caches. An update used to keep the old ones. From Fire 1.1.5 (both repositories), own implementation.
- An install no longer needs the eticket device key of the console: only a personalised ticket asks for it. Deleting a title whose content is already gone is no error.
- Game card: "Next" stops at the last title. App Store: an app shows as installed only after its last file. nxlink: a search from the PC no longer blocks the server. A download from a server that sends nothing for 60 seconds is an error. From Fire 1.1.6 (NaGaa95/sphaira), own implementation.
- host tests: quick pass | nro: built (Switch 1 and 2) | switch: pending (install an update with a new name or icon; install a game; "Next" on a game card)

## v0.14.773 — the File Browser shows its sources on the left, and two panels copy straight across
- With a source besides the microSD card (USB drive, phone, network, album storages in God Mode) the File Browser shows the list of sources on the left, about a quarter of the screen: name (a long one scrolls), free / total space, a bar of the used space, a connection dot for a network source. Left and Right, or a tap, go between the list and the files. With the card alone the screen is as before. The old "System Root" page and the Mount picker are gone.
- Two panels: the list is hidden, L opens it over the active panel. "Copy to the other panel" and "Move to the other panel" take the place of Copy and Cut: one press, no Paste. R ("Same folder") opens the address of the active panel in the other one.
- Copied files keep their own open file system, so the panel can go to another source before the paste. The one SMB share stays open while anybody uses it: opening an archive on it no longer closes it.
- host tests: pass (`test_source_label`; the full run fails only in the http demo fixture and 10 old doc labels, as before) | nro: built (Switch 1 and 2) | switch: pending (USB drive + network source: the list, its sizes, copy and move between two panels, Same folder; an archive on SMB; the card alone)

## v0.14.772 — an install puts the Kefir Hub icon first on the HOME Menu again
- Owner: the icon stayed at the end. The Hub called `nsTouchApplication` after an install: that only records a "touched" event, and only when the Hub was started from its icon. Now every pushed application record (install, forwarder, move, edited icon) is followed by a push of the Hub icon's own record (`ns::PushApplicationRecord`), from the Album too.
- PC Install, the list of errors: the two lines of a row have the same space above and below (it was 6 and 11 px).
- host tests: quick pass | nro: built (Switch 1) | switch: pending (install anything, close the Hub: its icon is the first one)

## v0.14.771 — the log no longer holds logins
- The log hides `user:password@` in every address and the value of `api_key=`, `apikey=`, `token=` and `password=`. The log writer does it (`log_redact.hpp`), so no caller can forget. From Fire 1.1.6 (NaGaa95/sphaira), own implementation.
- host tests: quick pass (`test_log_redact`) | nro: built (Switch 1 and 2) | switch: pending (open a source with a password in its address, look at the log)

## v0.14.770 — a network upload that failed is an error, not a success
- An upload to WebDAV, FTP or HTTP that ends early, or that the server refuses, is an error now. The server gets the file size up front, and closing the file returns the server's answer. Append over HTTP reports "not supported" and no longer replaces the file. Empty files are created.
- The next requests keep the login type that the server offered, the default port no longer replaces the port of the address, and a read can start past 2 GB. From Fire 1.1.5 (both repositories) and 1.1.6 (NaGaa95/sphaira), own implementation.
- host tests: quick pass | nro: built (Switch 1 and 2) | switch: pending (copy a big and an empty file to WebDAV and FTP; stop the server in the middle: an error)

## v0.14.769 — a paste cannot delete its own source, and a zip that failed is an error
- Paste has one entry with all its guards (`FsView::Paste`, new `filebrowser_ops_paste.cpp`). It refuses the source folder and a folder inside it: Replace used to delete the only copy there. Errors of renames and new folders are shown.
- "Compress to zip" takes a free name, writes archives over 4 GB, leaves itself out, and deletes a zip that failed. Both panels are refreshed after an operation, and the list keeps its position. From Fire 1.1.6 (NaGaa95/sphaira), own implementation.
- host tests: quick pass | nro: built (Switch 1 and 2) | switch: pending (paste into the same folder with Replace; zip a folder that holds the zip; zip to a full card)

## v0.14.768 — a translation archive keeps its auto-update registration
- A plain archive (.zip, .7z, .rar, .tar) dropped into the install drive or `/_install/` may write into `/config/kefir/folder_sync.d/` too. Before, the Hub left that JSON out, so the translation was installed but never showed up in Updater → Apps. Other files of `/config/` are refused as before. Bundles from DBI Backend Qt were never limited here.
- host tests: quick pass | nro: not built | switch: pending (copy the Tears of the Kingdom translation zip over MTP: the mod and its row in Updater → Apps are there)

## v0.14.767 — a copy that is cut short is an error, not a success
- A copy, dump or extraction whose source ends before its size said is an error now ("The file or transfer ended early…"), not a success. Before, one thread mode ended it silently and the other waited for ever. The threads look at the state again every 100 ms, so a missed wake-up cannot hang them, and a thread's result is stored before it counts as finished.
- `fs::File::Close` returns the error of the last write and of the commit. A copy, an extraction and a dump return it, so a move no longer deletes the source of a file that was not saved.
- `/backups` is no longer read-only because of `/backup`; a folder on a USB drive or network place can be deleted over MTP (was 0xFFFF). From Fire 1.1.6 (39973eb5), own implementation.
- host tests: quick pass | nro: not built | switch: pending (copy, move, dump, extract; pull the USB drive during a copy: an error, no hang)

## v0.14.766 — a game with two records of its update can be read and dumped again
- An installer can leave the record of the old update next to the new one (Tears of the Kingdom, 1.4.3 and 1.5.0 from Tinfoil). The Hub wanted exactly one record: Details showed "Partial metadata read (0x59F9)", and the update was missing in Dump and in the MTP drive. Now the record of the version that ns has in use is taken (`ncm::FindKey`), in the dump, the content browser, the backup and the move between storages. The move used to take the first record, which could be the old one.
- host tests: quick pass | nro: built (Switch 1) | switch: pending (Details → Content lists the update 1.5.0, MTP shows its [UPD] file)

## v0.14.765 — Onyx is the default theme
A new install starts with Onyx. A console that still has the old default ("Default", written to the config at every exit) moves to Onyx once; a theme picked later stays.
host tests: pass (quick) | nro: built | switch: pending (first start shows Onyx; choose Default, restart: Default stays)

## v0.14.764 — OpenPak: the rules of the server are accepted again
- The Hub took `version` of openpak.org's network profile for a format number and accepted only 1. It is a counter of content changes: it became 2 on 2026-12-23, so OpenPak could not be switched on for the first time, and consoles that had it kept their old rules. The check is gone; the signature of the families, the server address and the filter by family stay.
- OpenPak Switch Patcher v0.6.0 is still the newest and its patch files are in since v0.14.745.1. The rest of v0.6.0 (setup wizard, HOME icons, client certificate) needs its own Atmosphere package. It dropped firmware 22.5.0; the Hub keeps it, the patches for it are still in the release.
- host tests: quick pass, OpenPak sync contract pass, the parser run on the live answers of openpak.org (before: rejected, now: 121 rules), the rest pass except the three checks named in v0.14.763; nro: built (Switch 1 and Switch 2, from a clean copy); switch: pending (emuMMC without `/config/kefir/openpak`: OpenPak switches on; no "[openpak] profile rejected" in the log).

## v0.14.763 — Updater → Apps knows new versions of Wind Waker HD
- `/switch/wwhd/wwhd.nro` is compared with the newest release of centollOS/SwitchWakerHD (1.2.2 → 1.3.0). Its releases have no nro, because each user builds the game on a PC from their own dump. So the row says "New version", A shows how to update and the address, and "Update all" and the check at the start leave it out (`GithubApp::built_on_pc`).
- host tests: pass except the three contract checks that fail on dev too (http fixture, 10 doc labels, test_mtp_cancellation_contract); nro: built with v0.14.764; switch: pending (the row of Wind Waker HD 1.2.2 says "New version", A opens the box, Y does not touch the game).

## v0.14.762 — Mods tab shows the version of a translation
- Game Details → Mods reads `kefir_translation.json` from the mod's enabled_ / disabled_ folder and shows `translation.version` after the reader ("kaiHEN · v9"). The file is not a mod part. A missing or broken file changes nothing.
- host tests: test_mod_plan pass; quick run: only test_nand_archive_contract fails (CRLF scripts in a worktree); nro: built on the v0.14.622 base (Switch 1 and 2), not released; switch: pending (Zelda OoT, "Українізація": version shown, disable and enable keep it).

## v0.14.761 — the Onyx theme, merged into dev (branch claude/onyx-look-c38a30)
The four entries below are the branch versions 0.14.746-749. Their numbers are not the 0.14.746-749 of dev.

Branch v0.14.749: the Onyx theme uses the Switch 2 colour ring
- The focus ring of the Onyx theme is the turning four colour wheel of the Switch 2 cursor, the same as in Onyx Shell and Ultrahand. It has no glow, keeps the dark gap and the pop, and no longer follows the accent colour. The corners go through the colours, so circles look right.
- host tests: pass except the same two checks as in v0.14.748 and test_mtp_cancellation_contract (its list of libhaze files lacks ptp_object_heap.hpp since v0.14.682; it runs only next to a Release build); nro: built (DocsDemo, ReleaseWithInstall, Switch 2); switch: pending

Branch v0.14.748: the animated background of Onyx Shell
- With the Onyx theme slow topographic lines move behind the menus, from the first frame. Option "Animated background (Onyx)" in Appearance, on by default. Off screen (video, a running install, the screensaver) nothing is computed. Applet mode and Switch 2 get a simple version without textures of its own. The settings rows, the option hint and the corner badge of a job take the round corners of the theme.
- host tests: pass except two checks that fail on dev too (an http fixture, 10 doc labels); nro: built (DocsDemo, ReleaseWithInstall, Switch 2); switch: pending

Branch v0.14.747: the animations of Onyx Shell in every theme
- The focus ring pops when the cursor lands, a pressed item dips, a list scrolls instead of jumping, pages rise, dialogs grow, panels slide in. All of it, the fling and the slide of the home screen included, now runs by time and not by frames. No animation on closing.
- host tests: pass (new test_motion); nro: built at v0.14.748; switch: pending

Branch v0.14.746: an Onyx theme: the look of Onyx Shell
- New theme "Onyx": round cards, dialogs and panels, the shimmering focus ring, the accent colour from Onyx Shell's theme.ini. Shapes go through nvg_onyx.hpp, so every other theme draws as before. One tab bar instead of two copies; one colour for rows that cannot be used; "Author" and "Version" of the app card are translated.
- host tests: pass; nro: built at v0.14.748; switch: pending

## v0.14.760 — context menus: one order everywhere, no repeats
26 menus: first what is done with the item or the selection (main action, change, send), Delete last among them, then the actions on the whole screen, then the view, then Advanced. Games: + in the list and "Game actions" in game details have the same order; rare tools are in Game actions → Tools (required version, repack, compress, language, restrictions, romfs.bin, meta records, restore update); + on a Content row opens the menu of that row, and Game actions is its last entry. Files: Create Folder, View Image and Upload are in the main menu, no second copy in Advanced. Homebrew: THIS HOMEBREW comes before the view options. Cheats: Delete is on − in both lists.
Names: Backup → Create backup, Rename/Delete Source → Rename/Delete, Enter/Connect → Connect, Move component(s) to… → Move to…, View (Ownfoil) → Layout; Ukrainian "тека" → "папка". 23 unused texts removed. No function removed: only repeats of X, Y and of other entries.
- Merged into dev with its 0.14.753-756: these four entries are the commits titled v0.14.753-756 of the branch context-menus-tidy. The new entries of dev follow the same order: "Send update to another console" stands next to "Send to another console".
host tests: pass except the http fixture archive.org/…Best NES Games.zip and the 10 doc labels unknown since before v0.14.757 | nro: built (Switch 1 and Switch 2, the merged code, from a clean copy) | switch: pending (+ and A in Games, game details, Files, Saves, Homebrew, network sources, NAND backups) | docs: retake file-browser-options, homebrew-options, homebrew-folder-options, getting-started-sidebar, install-sd-card-browser-options, users-options; 13 recipes in shots.json follow the new order, read from the code and not run yet

## v0.14.759 — context menus: the title names the target, every row has an icon
All + and A menus: the title is the item the actions work on ("Zelda", "photo.png", "3 selected") instead of "Options" / "File Options". Every action has an icon, and one action has the same icon everywhere (Restore = undo arrow, Clear search is no longer a trash can). Delete questions name the item or the number, and the cursor starts on Cancel in the cheat, profile backup and network location ones too. Files: with the cursor on ".." and nothing ticked there is no Cut, Copy, Compress or Send. Saves → A on a live save: "Open in file browser" is gone, it only ever showed "not supported".
host tests: pass with the same two exceptions (run with v0.14.760) | nro: built with v0.14.760 | switch: pending (+ in Files, Games, Homebrew, Saves, game details: the title and the icons)

## v0.14.758 — Delete in the file browser and in Saves takes only the selection
Files: with the cursor on ".." and nothing ticked, + → Delete deleted the files of an earlier Copy or Cut; the entry is not there now. Saves → All: with live saves and backups ticked together, + → Delete also took the live save of a game whose backup was ticked; it now asks for one kind, as A does. Delete Options starts with the users the list is set to, not with every user.
host tests: pass with the same two exceptions (run with v0.14.760) | nro: built with v0.14.760 | switch: pending (copy a file, go to "..", + has no Delete; Saves with one user chosen → Delete → only that user is ticked)

## v0.14.757 — Delete in game details deletes the row, not the whole game
Game details → Content → + ended with a plain "Delete" that removed the base game, updates and DLC whatever the cursor was on. Now "Delete selected components (N)" is always there and takes the ticked rows, or the row under the cursor when none is ticked; A on a row follows the same rule (it ignored the ticks). The whole game is a separate last entry, "Delete the whole game", and its question lists the base game, the updates and the number of DLC. With the cursor in the header no row is taken.
host tests: pass (quick; new case in test_marks) except test_nand_archive_contract (CRLF script in the worktree, not this change) | nro: built with v0.14.760 | switch: pending (a game with an update: cursor on the Patch row → + → Delete selected components (1) → the base game stays; Delete the whole game → the question lists the parts)

## v0.14.756 — a restart that the system ignores no longer leaves the Hub on "Disabling"
- Seen with 0.14.749 (title mode, 23.6.0): OpenPak off. The files were removed in 0.4 s, then the box stayed for 6 minutes: libnx never returns from `appletRequestToReboot()` once the system accepts it, and the system did nothing. Why it did nothing is not known.
- `requestForcedReboot()` (every restart of the Hub) now has a watchdog thread: no restart in 3 s → `[reboot]` line in errors.txt, then `spsmShutdown` / `bpcRebootSystem`, which applet mode already used.
host tests: pass (quick) | nro: built (Switch 1 and Switch 2, from a clean copy; Switch 1 sent to the console, it starts) | switch: pending, read /config/kefir/errors.txt after each restart (title mode: 1. Kefir Settings → OpenPak → off; 2. OpenPak → on; 3. 40MB Memory; 4. a restart from a question box, e.g. a new avatar → Reboot; then one restart in applet mode and one on Switch 2, where the fallback is new too). `[reboot]` line after 4 as well = 3 s is too short; only after 1 = look at what the removal touches; after 1-3 = the worker thread

## v0.14.755 — Switch 2 freeze hunt: errors.txt names the start-up step, the launched program and the exit mode
- A freeze on the black screen of the second start left no line of that start. Now `[INIT] begin` is the first statement of the Hub, then one line before each service (sockets, pl, psm, nifm, account, set, hidsys, ncm) and before the graphics, then `[INIT] ready` (Switch 2 only). The last line is the step that did not return; no `[INIT] begin` after an exit = the Hub never started. The `process` value repeats when the loader starts the .nro in the old process.
- `[START]` has the path of the running .nro, `[LAUNCH]` the .nro or the game that the Hub starts (no arguments), `end userAppExit` the exit mode. The path of errors.txt is a constant: these lines are written before the global constructors run.
- Switch 2 no longer calls `nvExit()` at exit: OunceVK owns that session and needs it in its exit hook when `eglTerminate` could not retire the GPU. Not proven to be the cause of the freeze. Switch 1 keeps the call.
host tests: the full run fails only in the 3 known places of v0.14.746 | nro: built with v0.14.756 (Switch 1 and Switch 2) | switch: pending (Switch 2: start the Hub, start an .nro, come back, start a game; read `[INIT]`, `[LAUNCH]` and `exit mode` in /config/kefir/errors.txt; Switch 1: start and exit)

## v0.14.754 — game updates from one console to another (Switch 1 to Switch 2 too), and from a PC to a Switch 2
- Tools → Console Transfer: "Send game update" (an installed update) and "Receive game update" (enter the address). In Files, + on an .nsp: "Send update to another console". The system's own transfer does the work and checks the signatures: no keys; the receiving console must have the game; updates only, no NSZ. Method and handshake of ShareBridge (Cristonimus, MIT).
- Switch 2 (experimental): an update NSP also installs from the microSD (A in Files), after a copy over MTP (the Hub asks) and from PC Install (USB) (DBI Backend). The console takes the file from its own address, which some consoles limit to 40 KiB/s: the log lines `[UPDATE] ... KiB/s` show it. Anything that is not an update is refused in the queue. "PC Install on connect" is back in the Switch 2 settings.
host tests: pass (new test_update_share; the full run fails only in the 3 known places of v0.14.746) | nro: built (Switch 1 and Switch 2, from a clean copy) | switch: pending (1. Switch 1 → Switch 2: send an installed update, start the game; 2. the same with an .nsp from Files; 3. Switch 2: update .nsp over MTP and with DBI Backend, read the speed in the log; 4. cancel on either side, then send again; 5. Switch 2: USB cable to a PC with DBI Backend open)

## v0.14.753 — Switch 2: the tab "NUP games" is now "Games from files"; NX2 Flow in Start with
The tab lists NUP, NSP, NSZ and XCI files, so its name no longer says NUP; the hint of the empty tab names all four. "No NUP games found" is replaced by the existing "No games found." (also in Install as mod). All languages.
A → Start with has NX2 Flow: "start this game" hands the file to its loader (`/switch/nx2-flow/nx2-game.nro`; game, menu= and room=, as its own menu does), "Open NX2 Flow" opens the menu. For a Switch 1 .nsp / .xci the direct start is shown once `/switch/prod.keys` and `/nx2-flow/compat/` are on the card; .nsz is not offered (NX2 Flow does not read it).
host tests: pass (quick; new cases in test_nup_launch) | nro: built (Switch 2, from a clean copy) | switch: pending (Games → R: tab name, the empty tab; A on a .nup → NX2 Flow: start this game; the same on an .nsp)

## v0.14.752 — the start-up check does not offer an nx2-flow fork older than the kaiHEN on the card
With kaiHEN 20261219.1 on the card (a self-built fork, or SeanHeuc's own release) the Hub offered the fork for 20261208.1 as an update. Now a fork is offered only when it is made for the same kaiHEN or a newer one. Updater → kaiHEN → A still installs any build.
host tests: pass (quick; new cases in test_kaihen_update) | nro: built (Switch 1 and Switch 2) | switch: pending (Switch 2 with the nx2-flow build selected and kaiHEN 20261219.1: no offer at the Hub's start)

## v0.14.751 — kaiHEN with the nx2-flow fork in the Switch 2 Updater
Updater → kaiHEN has one more build, Olmectron/nx2-flow: the SeanHeuc release named by the asset `kaihen-nx2-fork-<V>.zip` (pre-releases too), then the fork's hen/main and ro/main over it. The version is kept in /config/kefir/kaihen_fork.txt; the start-up check offers a newer fork. Needs a console restart. The base zip has no SHA-256 to check.
host tests: pass (test_kaihen_update) except the 3 known places of v0.14.746 | nro: built at deploy | switch: pending (Switch 2: install the fork from the Updater, restart, start a game; go back to another build)

## v0.14.745.1 — OpenPak v0.6.0 (robot)
Patch folders +0/-0, 89 files.
host tests: pass (quick) | nro: built (CI) | switch: pending

## unreleased — README: OpenPak and Check OpenPak

## v0.14.750 — the install summary forgets the error of a game that was installed on a later try
- The last try of a file counts (matched by file name; MTP, FTP, web, USB and local queue): a success removes its earlier failure from "Failed" and from the error list. Failed packages of a stream are now in the error list and in errors.txt (before: "Failed: 1" next to "No errors recorded").
- A failed package no longer gives "Session failed": the summary says "There were errors during the session" and Y "Show errors" lists only them. "Session failed" stays for a lost USB session. 0.14.748 and 0.14.749 are on the branch claude/onyx-look-c38a30.
host tests: pass (new cases in test_transport_install_queue) except the 3 known places of v0.14.746 | nro: built (Switch 1 and Switch 2, release 0.14.750) | switch: pending (MTP: cancel a copy, send it again; then cancel one and do not repeat it) | docs: retake install-sd-card-summary

## v0.14.747 — App Store on Switch 2 reads the Switch 2 builds of the Emu Radar Store
Third default source: emuradar-store `switch2.json` (brewstore format). Apps that brewstore or Cheese already list are shown once, from them. The Switch 1 store no longer ships Switch 2 builds (Cemu, Dolphin, PPSSPP, SOTN, ReHoMM4): fixed in the store itself, no Hub update needed.
host tests: quick pass | nro: not built | switch: pending (Switch 2: App Store lists and installs an Emu Radar app)

## v0.14.746 — OpenPak: certificate store, full NAT rules, Check OpenPak
- On Kefir 946+ (Kefirosphere core 0044 + 0045) the Hub makes `ssl_TrustedCerts.bdf` with the OpenPak CA from the console's own store (Splatoon 3, 2321-4992) and writes the rules of openpak.org unsplit. Older Kefir: as before. Semi-stock and the firmware update handle the file; a start that changed OpenPak files offers a restart.
- Kefir Settings → OpenPak → Check OpenPak: repair, then certificate, names, UDP and NAT checks with hints, and a list of error codes. 946 is assumed: that Kefir must ship both patches.
host tests: quick pass; the full run fails only in the 3 known places (doc labels of other pages, the archive.org fixture, the libhaze clean-patch check) | nro: built | switch: pending (boot with the store, Check OpenPak, NAT test, Splatoon 3, Semi-stock on/off)

## v0.14.740.1 — OpenPak v0.5.2 (robot)
Patch folders +1/-0, 88 files.
host tests: pass (quick) | nro: built (CI) | switch: pending

## v0.14.745 — translations for the firmware update question, the Onyx Shell protection and the kaiHEN text
- host tests: i18n contract and full run; nro: built at deploy; switch: pending

## v0.14.744 — which Kefir supports which firmware comes from nx-links.json
- The guard and the watcher read "supported_firmware" from the server list (cached on the card); line 2 of the version file is the fallback. Covers Kefir releases with no line 2. Needs the nx-links push.
- host tests: quick pass; nro: built (Switch 1), Switch 2 not built; switch: pending

## v0.14.743 — a box when a new official firmware is out, and when a Kefir supports it
At the Hub start (and when the network returns) the Hub reads the firmware store index and the version file of the newest Kefir (raw.githubusercontent.com/rashevskyv/kefir/master/kefir/switch/kefir-updater/version). Newer firmware than the installed Kefir supports: "do not update yet"; a Kefir that supports it: "update Kefir" with an Updater button. Once per firmware (/config/kefir/fw_watch.txt). Not Kefir: nothing. Trust limit: the server file is master, not the release asset.
host tests: pass (test_kefir_fw_guard), nro: not built, switch: pending

## v0.14.742 — a firmware newer than this Kefir supports is blocked, with a way back
One check on the validated package (all install paths): the firmware must not be newer than line 2 of kefir-updater/version. Newer: update Kefir, reboot, and the Hub says the firmware can go on (pending file /config/kefir/pending_firmware.txt). No newer Kefir: blocked. Not Kefir (no line 2): not judged. Fixed: "update Kefir first" no longer reinstalls the same Kefir and then installs the firmware anyway.
host tests: pass (test_kefir_fw_guard), nro: not built, switch: pending (the new-firmware and new-Kefir popups are the next step)

## v0.14.741 — firmware update without extra questions
One question before the download ("download, install, reboot"). After it: install and reboot with no more prompts (only a failed theme cleanup is shown first). Manual installs skip the install confirmation too.
host tests: pass (quick), nro: not built, switch: pending

## unreleased — openpak-sync checks every hour
The workflow cron changed from daily 04:23 UTC to hourly (minute 23). The check step takes seconds. Takes effect once the file is on master.

## v0.14.740 — Updater Apps tab without internet says so and offers the Wi-Fi list
The Apps tab no longer shows "Checking for updates..." with no network: it shows "No internet. Waiting for a connection..." and an "Internet settings" button (A or tap, opens the Wi-Fi menu); it checks by itself when the network is back. host tests: not run (UI only), nro: see build, switch: pending

## v0.14.739.1 — OpenPak v0.5.1 (robot)
Patch folders +1/-0, 87 files.
host tests: pass (quick) | nro: built (CI) | switch: pending

## v0.14.739 — a profile with a Nintendo link is unlinked first, then linked to OpenPak
Link to OpenPak on a linked profile (error 0x1047C) now asks "unlink and reboot"; after the restart a box offers the OpenPak link at once, also after "Don't remind again". Only error 0x1047C (2124-0130) offers it; other errors keep the manual hint. Unlink code is the existing `UnlinkLinkedProfiles` (rollback copy in `/config/kefir/account_link_rollback/`; no profile-backup question, unlike Users → Unlink). A failed unlink with stopped account services offers Restart. host tests: pass (quick); nro: built (ReleaseWithInstall, incremental); switch: pending (needs a console with a linked profile).

## v0.14.738.1 — OpenPak v0.5.0 (robot)
Patch folders +0/-0, 86 files.
host tests: pass (quick) | nro: built (CI) | switch: pending

## v0.14.738 — OpenPak v0.5.0; App Store: big downloads go to the SD card
- OpenPak patches updated v0.4.1 → v0.5.0 (tools/openpak/sync.py). The App Store 300 MiB limit compared Entry::filesize (KiB) as bytes, so every app was downloaded to memory and apps past ~1 GiB failed; the check is now `IsLargeAppstoreDownload` in appstore_util.hpp (fix from PR 2 by andrelsjunior).
- host tests: pass (quick); nro: built (both); switch: pending.

## unreleased — deploy checks the OpenPak version
`tools/openpak/sync.py --check` exits 3 when the Hub holds an older OpenPak than the latest; the deploy skill (step 1c) runs it so no release ships an old OpenPak. The openpak-sync robot retries the pacman install (pkg.devkitpro.org answers 403 now and then), has `gh` in its container, and a crash of sync.py fails its step. It installs `switch-libzstd` (the old package name `switch-zstd` stopped its build). Host tests: not run. Nro: not built. Switch: not needed.

## v0.14.737 — the 8 new strings of 0.14.735-736 are translated in all 24 other languages (the i18n parity check passes)
host tests: parity pass | nro: built at release | switch: pending

## v0.14.736 — the Hub always asks where the games go (Tico, RetroArch or an own folder) and unpacks split archives
The question "Where should the games go?" is asked every time a collection opens: Tico and RetroArch (the ones on the card) and "Own folder..." (a folder picker; a subfolder per system); cancel stops. A split archive (Game.part1.rar, Game.rar + .r00, Game.7z.001) is unpacked as one set when its last part is downloaded, and all parts are deleted after the files are in place; a free-space check counts every part. Saved in /config/kefir/roms_target.txt (word, then the own folder).
host tests: quick pass | nro: built | switch: pending (the question, the own folder, a split archive)

## v0.14.735 — ROM downloads ask which emulator (Tico /tico/roms/<system>/ or RetroArch /roms/<system>/) and unpack archives on a second thread
The ROMS page has a row "Games go to"; the first collection asks "Which emulator are the games for?" once (kept in /config/kefir/roms_target.txt). A downloaded rar / 7z / tar is unpacked by one background thread while the next files download: only the game files are kept (.iso, .bin + .cue, .chd...), a single game file is named like the archive, the archive is deleted after the files are in place and kept on any problem (a set packed twice, no room, an error; the box says so). A file over 4 GiB is created as a Horizon big file in every extraction (`CreateOption` in archive_extract_native.hpp), so an ISO over 4 GiB fits the FAT32 card. A resumed list unpacks too. New: `rom_unpack.hpp` (pure rules, `tests/test_rom_unpack.cpp`), `download_unpack.cpp`, `rom_target.cpp`; `rom_download/rom_files/rom_collections/rom_thumbs` use `RomsDir(console)` instead of the fixed /roms/.
host tests: quick pass | nro: built | switch: pending (a big ISO > 4 GiB written and read by NetherSX2 through the big-file form; unpack while downloading; the choice row)

## v0.14.734 — the error report is sent by itself: no question, no modes, no X, no link in the error box
Owner's decision after v0.14.733. An error box with a report job sends the report when it appears; the box shows only "Error report sent (KH-XXXXX). It will be fixed in the next update." or "This error is fixed in <version>. Update Kefir Hub."; while sending and after a failed send it shows nothing and nothing retries. One fingerprint is sent once per Hub session and a later box shares the job of the first one (`g_seen` map in `sphaira/source/report.cpp`). Settings: the toggle "Do not send error reports" (default Off; config.ini `[report] disabled`) replaces "Send error reports" and its three modes; the `consent` key is ignored (0.14.733 was never released). The `t.me` line is gone from the error box only. i18n: 11 keys of 0.14.733 removed, 3 added in all 27 languages; `tools/docs/shoot.ps1` writes `report disabled 1`; the docs drafts (troubleshooting, settings, shots.json) are rewritten.
Written by Sonnet, reviewed by Opus (no must-fix; fixed: a second box for an error still in flight stayed empty, the "Sending..." line that vanished after a timeout and made the box jump, 6 translations). The relay is still not deployed, so today the box shows no report line.
host tests: quick pass | nro: built | switch: pending (error box without the link, the "sent" line after the relay is up, the toggle)

## v0.14.733 — an error box can send a report (error, versions, log) to the developer and shows a report ID
New module `sphaira/source/report.cpp` + pure headers `sphaira/include/report/report_packet.hpp`, `report_scrub.hpp` (host test `tests/test_report_packet.cpp`). `App::PushErrorBox` takes a defaulted `std::source_location`, so the report carries the call site; the box (errors for which `ShouldShowIssue` is true) shows a status line in place of "please open an issue" (issues are disabled; the key is removed from all 27 languages). The first such box asks once: "Ask each time" (focused; B), "Never", "Always"; Settings has "Send error reports". The report is the KHR1 text body of tools/report-relay/README.md: 16 KiB of errors.txt, 64 KiB of log.txt only while Logging is on, private data removed on the console (URLs of private hosts, credentials, IPs, e-mail, serial, device ID, account UIDs, profile nicknames in backup file names); POST with a 10 s / 20 s timeout (`curl::Timeout`, new); a failed send shows one line, never a box. `log_flush()` is new and every log flusher holds one I/O mutex; `keys.cpp` no longer logs a key value; eight direct `Push<ErrorBox>` sites go through `PushErrorBox`; `tools/docs/shoot.ps1` sets consent to Never. The 12 new strings are in all 27 languages.
Written by Sonnet, reviewed twice by Opus (5 must-fix found and fixed: B chose "Always", a stale log.txt was sent, device ID, dashed account UIDs and nicknames passed the scrubber). The relay is not deployed yet, so no report can arrive. Left open on purpose (older than this work): `log_write_error` holds the log buffer mutex during its SD write; `log_nxlink_exit` can close the socket during a send; TLS certificates are not verified for any request.
host tests: quick pass; the full run fails in 3 places that this change does not touch (8 doc labels missing in en.json, the archive.org http fixture, the libhaze clean-patch check in test_mtp_cancellation_contract.py) | nro: built (clean, no errors) | switch: pending (the question, the status line, a real round trip)

## unreleased
docs: draft blocks for the error report on docs/site/en|uk/troubleshooting.md ("Send an error report") and settings.md ("Send error reports"), 3 console-only shots in shots.json (no PNG yet), a row in DOCS-COVERAGE.md. The drafts say that the receiving server is not switched on yet.
tools/report-relay: a Cloudflare Worker that takes error reports from the Hub (protocol KHR1, tools/report-relay/README.md) and files them as issues in the private repository rashevskyv/kefir-hub-reports through a GitHub App: one issue per error (label `fp:<code + call-site file>`), a counter in the issue body, the log as a file, `fixed-in:<version>` answers older Hubs with "fixed". Written by Sonnet, reviewed by Opus (2 must-fix and 9 other findings fixed). `node --test`: 41 pass. Not deployed; never run against the real GitHub or Cloudflare.

## v0.14.732 — the app store offers "Launch" only for an .nro (SaltyNX showed it and failed with NroBadMagic)
The SaltyNX package names /SaltySD/saltynx_core32.elf as its binary, so "Launch" tried to start an .elf as an NRO. `IsLaunchableBinary` (appstore_util.hpp) now gates the Launch option in the entry menu; the other 472 packages with a binary end in .nro (fortheusers; Emu Radar: 815 of 815; brewstore and Cheese set a binary for an .nro only). The other launch prompts (file browser, GitHub download, homebrew list) already take an .nro only. Test: tests/test_appstore_util.cpp.
host tests: pass (quick) | nro: not built | switch: pending

## v0.14.731 — LEFT / RIGHT turn the pages of a game list that has a cover pane (PS1, PSP, ...); R moves to the cover
0.14.717 fixed it for lists without a pane only; since 0.14.719 more systems have covers, and RIGHT went to the pane. The pane now opens with R.
Same rule for every vertical text list: LEFT / RIGHT turn pages (DBI, software, sources, themes, translate, Kefir settings, OpenPak, users, install share). Left out on purpose: two-pane pages, sliders, the Mods tab.
host tests: pass (quick) | nro: built | switch: pending

## v0.14.730 — the Hub notices when a phone takes its files away with the cable in, closes the phone and says to unlock it
Seen in the console log of 0.14.728: with a session open the phone re-enumerated by itself from 22d9:2765 (MTP + ADB) to 22d9:2769 (ADB only), one empty poll between; the Hub kept the dead session for 10 minutes and the next access failed with 0x25A8C. `PollPhoneArrived` now closes an idle session (3 s without traffic) after two polls with no MTP interface on the bus (the list from `usbHsQueryAllInterfaces` holds acquired interfaces too) and shows a message when a device of the same vendor is still on the cable. Opus review: 4 defects of the first version fixed (flash drive on a hub, transfer in flight, one-poll blink, stale watch). The message for a phone without MTP now also says to unlock the phone (that a locked phone drops MTP is my reading of the timing, not proven). host tests: quick pass, nro: not built, switch: pending.

## v0.14.729 — a phone that takes power from an awake console and shows no data gets a message: sleep and wake the console with the cable in
Measured on the console (Switch 1, OPPO-family phone, C-to-C cable): plugged into an awake console the console is the USB-PD source (usb:pm power role 2, pdo 0x22019032, rdo 0x1700C9F4) and the host bus stays empty, 4 plug-ins of 4; after a sleep of 6 s and a wake with the cable left in the phone is the source (power role 1, pdo 0x36019064) and is listed, 3 of 3. `LogUsbPortChange` now shows a message after about 5 s in the first state (once per plug-in). The cause on the phone side is not proven; no role swap is requested by the Hub. Not shown while the Hub's MTP server runs (the host-bus state is not refreshed then). The new string is translated in the 24 other languages; Opus reviewed code and strings (1 code defect and 2 string defects fixed). host tests: quick pass, nro: built, switch: pending.

## v0.14.728 — the 16 strings added since 0.14.711 are translated in all 24 other languages; docs drafts for a phone on USB
The local translation proxy was off, so Sonnet translated the keys (download resume question, sort options, DBI language list, "connections", the USB charge-only message) and Opus checked them: 5 defects fixed (kk, ko, et, pl, be). `tests/test_i18n_deployment_contract.py` passes again (it failed since 0.14.716). Draft blocks on docs/site/en|uk/file-browser.md ("Install games from a phone") and the console-only shot `file-browser-phone-no-files`. The Switch2 preset compiles the 0.14.725–727 USB code. host tests: i18n contract pass, nro: built (Switch2 preset, before this commit), switch: no code change.

## v0.14.727 — a phone left plugged in opens again after a Hub restart or a dropped MTP session
Seen on the console with 0.14.726: the first MTP host session after the phone enumerates works; after a Hub restart (or any close and re-open of the usb:hs endpoints) with the phone left plugged in, OpenSession got no answer (the IN post timed out after 5 s, 0xEA01) on every attempt until the phone was plugged in again. A re-opened endpoint starts at DATA0 on the console while the phone keeps its data toggle. `OpenSessionOnInterface` now sends CLEAR_FEATURE(ENDPOINT_HALT) to both bulk endpoints before OpenSession (it resets the phone's toggle). Opus reviewed the change: no defect. host tests: quick pass, nro: built, switch: verified for this fix (OPPO phone in File transfer mode, C-to-C cable: three Hub restarts in a row open the session and list 20 entries; 0.14.726 failed twice in the same state) and for 0.14.726 (phone as power source: "not a PC, MTP server not started" in the log, "Phone connected" box, files listed); pending: the message for a charge-only phone seen on screen, PC cable, flash drive, and the case where the console powers the phone and the phone does not enumerate.

## v0.14.726 — a phone that powers the console over USB-C is no longer taken for a PC; a message says to choose File transfer
Found with the 0.14.725 port log (OPPO phone, C-to-C cable): the phone was the power source (psm charger LowPower, the same as a PC) while the console stayed the USB host, and the phone sat on the host bus in charge-only mode (`22d9:2769 if0 ff/42/01`: ADB only, no MTP interface). The Hub ran the USB install probe, started its own MTP server "for a PC" and 20 s later said "No computer answered over USB"; while that server ran it did not look for the phone. Now, 2 s after the power appears, a device on the console's host bus (`devoptab::mtp::GetHostBusState`) cancels the probe and the MTP server; when it has no MTP interface (06/01/01) a message says to choose "File transfer" in the phone's USB notification (EN, UK). The port log also compares PDO and RDO. Correction to 0.14.725: its sample (console = power source and host, host bus empty) is a second outcome of the same cable; why the phone does not enumerate there is not known (idea, not proven: the console's source PDO 0x22019032 has the USB Communications Capable bit clear). With the cable out every value reads 0. Opus reviewed the change (host-bus state went stale after a phone session: fixed). host tests: quick pass; i18n deployment contract fails (24 languages lack 16 keys, 15 of them older than this change), nro: built, switch: pending (phone as power source: no "waiting for a PC", the message shows; choose File transfer: "Phone connected"; PC cable: MTP starts as before; flash drive on an adapter: offer as before).

## v0.14.725 — the log shows what the USB-C port sees when a cable goes in (phone not found over MTP: diagnostics)
Log only, no behaviour change. `[USB] port:` (app_usb.cpp `LogUsbPortChange`) prints on change: psm charger type, usb:ds state, MTP on/off, handheld, and the raw usb:pm answers (data role 1 host / 2 device; power role 1 sink / 2 source, charger type, mV, mA, PDO, RDO). `[USB] host bus:` (devoptab_mtp.cpp `LogBusChange`) lists every usb:hs interface as vid:pid class/sub/proto. First result on the console with an Android phone on a C-to-C cable: the console is the PD source and the USB host (5 V 0.5 A, RDO present), the host bus stays empty: the phone takes power but does not enumerate. usb:pm is not called on Switch 2. host tests: quick pass, nro: built, switch: verified (log lines read over FTP); the phone connection itself is still open.

## v0.14.724 — DBI page without internet says so and loads the language list when the network is back; the screensaver shows bytes of a download as sizes
The DBI page showed only "Reset DBI config" when the list was never fetched: now a line explains it, and the page tries again every 5 s once the network is up. The screensaver line `150000000 / 456000000` is now `143 MiB / 435 MiB`. host tests: pass, nro: built, switch: pending.

## v0.14.723 — the box of a big download names the connections alive; the 30 s log line adds the Wi-Fi signal and the slow limit
The file name in the progress box is followed by "N connections". Log: `signal N of 3` (Wi-Fi strength from nifm) to tell a weak link from a slow server. host tests: pass, nro: built, switch: pending.

## v0.14.722 — an unfinished download goes on at the next start; the FTP server no longer crashes when a command closes its session
A big-file download list is written to /config/kefir/pending_downloads.txt. After a switch-off or a crash the Hub asks at the start: Ask next time / Continue the download / Delete unfinished files (.part and .part.map of the files not in place). A finished list or a cancel by the user removes the file. Crash found in the console's report: ftpsrv `ftp_session_poll` zeroed the session when a reply failed to send, then did `cmd_buf_size -= line_len` on 0 (patch_ftpsrv.cmake step 6 returns instead). The Cloudflare probe of 0.14.721 is gone; the slow-connection limit is half of the run's own average (32..512 KiB/s), measured from the first byte. Opus reviewed the change. host tests: pass, nro: built, switch: pending.

## v0.14.721 — a slow connection of a big download is opened again; "slow" follows the measured speed of the link
Before a big download the Hub measures the link (speed test code, 4 s, once in 10 minutes). A connection under half of its share (link / 6, 32..512 KiB/s) for 10 s is cut and asked again from the last byte over a new connection and redirect (another archive.org node may be faster); at most 3 times per segment. The limit and the count are in the log. host tests: pass, nro: built, switch: pending.

## v0.14.720 — the search results ("Popular on archive.org") can be sorted: most downloaded, by name, by size, by date added
Options of the results page; the search asks archive.org for the date of each item too. host tests: pass, nro: built, switch: pending.

## v0.14.719 — collection lists can be sorted; PS2, PS1, PSP, GameCube, Wii, DS, 3DS, Dreamcast and Saturn games get cover art; big download logs its speed
Options of a collection page: keep archive.org's order, by name, by size (both ways), by date added (both ways; archive.org gives the date of each file). The cover list now comes from the GitHub repository of the system (thumbnails.libretro.com no longer lists its folders) and the systems above got a cover repository. Game facts (year, publisher) exist only for systems with a libretro dat (PSP, DS, Dreamcast developer). Every 30 s a big download logs `[PARALLEL] MiB/s, workers alive`. host tests: pass, nro: not built, switch: pending.

## v0.14.718 — a big download that stalls for 5 minutes, or whose network fails, starts again and goes on from the finished segments
No byte for 5 minutes (or all connections failed) stops the run and starts a new one after 5 s; the map file keeps the finished 4 MB segments, so nothing is fetched twice. A file is given up after 3 runs in a row with no new segment, or at once on 403 / 404. Cancel is heard during the pause.
host tests: pass (quick) | nro: built (Switch 1) | switch: pending (pull the Wi-Fi for 5+ minutes during a ROM download, then reconnect: `[PARALLEL] ... starts again` in log.txt)

## v0.14.717 — LEFT / RIGHT on a plain list page (archive.org results, ROM files) step by pages
The tools-style page took LEFT / RIGHT for "next caption" even with one caption, so the cursor stayed put or jumped to the top. Caption jumps now only run on a page with two or more captions; a plain list pages like every other list.
host tests: pass (quick) | nro: built (Switch 1) | switch: pending (Add a collection → Sony PlayStation 2 → Popular: LEFT / RIGHT move by a page)

## v0.14.716 — big downloads (ROM sets from archive.org) use 6 connections and go on after a stop; the progress box is readable
A file of 32 MB or more with a known size is fetched in 4 MB segments over 6 HTTP Range connections (archive.org gives about 0.5-1 MB/s to one connection; on a PC link 8 connections gave 5.8 MB/s against 0.8 MB/s for one, with no 429 up to 24). A map file beside the `.part` lists the finished segments, so a cancel, an error or a power-off goes on where it stopped (the old code always started over). A server without ranges falls back to the plain download. The box shows "Done: 1.47 MB / 34.99 GB" instead of raw byte counts, and a long time-left line no longer overlaps it. The Hub asks for 6 bsd sessions (3 if refused).
host tests: pass (quick, new test_download_segments) | nro: see below | switch: pending (speed of a ROM set download; stop in the middle and start again; `[PARALLEL]` lines in log.txt show connections, MB and MB/s)

## v0.14.715 — pipensx updates from github.com/i3sey; Get RetroArch / Tico card has its icon
The Updater took pipensx from a GitLab group that stopped at 1.7.1, while the App Store catalog followed the official GitHub repo (1.8.1): one app, two "newest" versions. The Updater now reads github.com/i3sey/pipensx. The card that "Get RetroArch / Get Tico" opens waits for the list to load the icon (it did not: no icon on the card).
host tests: pass (quick) | nro: built (Switch 1) | switch: pending (Updater → Apps: pipensx 1.8.1; Get RetroArch → card with icon)

## v0.14.714 — OpenPak patches v0.4.1
Patch folders +0/-0, 86 files.
host tests: pass (quick) | nro: built (Switch 1) | switch: pending (the d2r_trust patch file is renamed: 39 to 40 hex digits)

## unreleased — openpak-sync workflow is on (daily 04:23 UTC)
A new OpenPak Switch Patcher release now becomes a Kefir Hub release by itself. The first run finds v0.4.1 (pinned: v0.3.45). Strict checks of tools/openpak/sync.py still stop the run and warn.
host tests: not run · nro: not built · switch: pending (the patches of v0.4.1 are not checked on a console)

## v0.14.713 — fix the GitHub Actions build (std::aligned_alloc)
The CI devkitPro image has no `std::aligned_alloc`: music_menu.cpp, video_audio.hpp and video_gpu.cpp failed to compile in run 50166112131. They use `memalign` now (it is in newlib, as in app_startup.cpp).
host tests: not run · nro: built (Switch 1; CI not re-run) · switch: pending

## v0.14.712 — Get RetroArch opens its card; the Updater shows the newest catalog version
Tools → Emulators → Get RetroArch / Get Tico opens the App Store on that app's card at once. When two catalogs list one app with different versions (Pipe NX 1.7.1 / 1.8.1), the Updater's Apps tab takes the newest, as the App Store does; before, the first catalog won and the update was missing.
host tests: not run · nro: built (Switch 1) · switch: pending (Get RetroArch → card; Pipe NX in Updater → Apps shows 1.8.1)

## v0.14.711 — cancelling an app download no longer shows an error
Pressing B while an app downloads (Software → NXLoad and the other GitHub apps) showed "Failed to run package action" with code 0x2DF9. The cancel now ends silently.
host tests: not run · nro: not built · switch: pending (cancel a download of NXLoad: no error box)

## v0.14.710 — video player: hold L/R, "-" stays in the player, button labels fit
Holding L or R repeats the 1 min jump. "-" hides the bar in the player and no longer goes to the Hub main menu. The Playback/Audio/CC buttons are wider and shrink a long label to fit.
host tests: not run · nro: built (Switch 1, Switch 2) · switch: pending (hold L/R, "-", long labels in uk/de)

## v0.14.709 — video player Switch 1: fixes after review
A failed hardware decoder now falls to the CPU (open failure, and a source that cannot seek no longer freezes the picture); AV1 threads use every core.
host tests: not run · nro: built (Switch 1, Switch 2) · switch: pending (hardware decode, fallback)

## v0.14.708 — music on Switch 1
KaiPlayer's decoders (MP3, FLAC, WAV, OGG, DSF/DFF, M4A, AAC, ALAC, Opus; MIT, fetched the same way as on Switch 2) and the music player now build for Switch 1 with no new library: they use stdio, audout and the FFmpeg that the video player already links. A on a music file on the microSD card opens it, as on Switch 2. NRO 26,044,921 bytes. Only the libounce stack wrapper stays Switch 2.
host tests: quick green · nro: built (Switch 1) · switch: pending (an MP3 and a FLAC play, L/R next song)

## v0.14.707 — video player on Switch 1: FFmpeg threads on every core, Original size
The threads that the CPU decoder starts (software H.264 10-bit, WMV, AV1 ...) got homebrew's small stack and stayed on the core of the UI thread; while a decoder opens they now get 256 KB and all our cores (`video_threads.cpp`, `--wrap=pthread_create`, other pthread users unchanged), and the demux/audio/video threads of the engine also use all cores. [[Original]] never draws larger than the screen (a 1080p picture is no longer cut down to 720p on Switch 1).
host tests: quick green · nro: built (Switch 1) · switch: pending (a CPU-decoded file, e.g. WMV or 10-bit H.264, plays at full rate)

## v0.14.706 — video player on Switch 1: the GPU draws the picture
Fire 1.1.4's deko3d renderer and its two shaders, in our engine: NV12/P010 pictures are imported from the decoder memory without a copy and drawn before the nanovg pass (BT.601/709/2020, PQ/HLG), so the OSD, lists and subtitles stay nanovg. No RGBA conversion on Switch 1. Touched: `App::GetDkTarget()` (one static accessor, no new state), `sphaira/cmake/patch_nanovg.cmake` step 3 (`DkRenderer::BindDescriptorSets`), the video menu draw; `App::Draw` and `Widget` are unchanged (the menu draws from its own Draw, which runs before the nanovg flush). NRO 25,872,889 bytes (was 11,975,529 before the player).
host tests: not run (GPU code) · nro: built (Switch 1) · switch: pending (1080p H.264/HEVC smoothness, colours, OSD over the picture, L/R seek, applet launch from the Album)

## v0.14.705 — video player on Switch 1: nvtegra hardware decode
The video thread opens the NVTEGRA hardware decoder for h264, hevc, vp8, vp9, mpeg1/2/4, vc1 and wmv3 (as Fire does), and decodes every other codec (wmv1/2, msmpeg4, h263, flv, av1 ...) on the CPU with 3 threads. After 8 failed packets in a row, or a profile the hardware lacks, the file continues in software from the key frame before the current position. Software frames are converted by swscale to NV12/P010, not RGBA. In an applet (Album launch) the packet queues are 8 MB video / 4 MB audio and 3 pictures wait. The `[video]` log line says hw or sw. The picture is not drawn yet: the GPU draw follows in the next commit. The engine file video_engine.cpp lost its subtitle code to video_engine_subs.cpp.
host tests: not run (decoder code) · nro: not built (this commit alone shows no picture on Switch 1) · switch: pending (hardware decode of an H.264 and an HEVC file; a WMV falls back to software)

## v0.14.704 — Kefir update puts TegraExplorer and Lockpick on the card first
The Hub now carries Kefir's Lockpick_RCM.bin (the AUTORUN_TE build, 2.0.6) next to TegraExplorer. Before a Kefir update downloads anything, both go to /bootloader/payloads; a Lockpick that differs from ours is replaced. A failure is logged and does not stop the update.
host tests: not run · nro: not built · switch: pending (update Kefir with an empty /bootloader/payloads, then with a stock Lockpick_RCM.bin there)

## v0.14.703 — video player on Switch 1 (CPU decode, build wiring)
The Switch 2 video player (FFmpeg, our engine, KaiVideo-style UI, resume position, progress strip in the file list) is now compiled for Switch 1 too and opens on A for every video file (SwitchWave and NXMP stay in the options). Still CPU decode and RGBA, so heavy files are slow; hardware decode and a GPU draw follow. NRO 11,975,529 -> 25,738,089 bytes (static FFmpeg).
host tests: not run (build wiring only) · nro: built (Switch 1) · switch: pending (a 720p MP4 plays with sound)

## v0.14.702 — video player: L/R, the stick and a tap on the bar jump to the nearest key frame
These jumps decoded every frame up to the exact second, which takes seconds on a 1080p H.264 file, so the picture froze and then leaped. Now they show the nearest key frame in the direction of the jump at once; the D-pad 5 s steps and chapters stay exact.
host tests: not run (Switch 2 only code) · nro: built (Switch 2) · switch: pending (L/R on a 1080p MKV and on a WMV)

## v0.14.701 — video player: reading stops only when both streams have enough
As ffplay: the demux thread waited when EITHER packet queue was full, so a file that stores the picture more than 6 s ahead of the sound would starve the sound and freeze. Now it waits when both have enough; a ceiling of twice the byte limit per queue caps the memory.
host tests: not run (Switch 2 only code) · nro: built (Switch 2) · switch: pending (same as v0.14.697)

## v0.14.700 — Switch 2 video player: videos from SMB, WebDAV, FTP, NFS and USB folders
A on a video in a network or USB folder opens the player (was: microSD only). Paths that are not on the card (`smb2:/...`, `ums0:/...`) are read through our own AVIO reader (stdio over the devoptab mount, 1 MB read-ahead); the packet queues grow to 20 s there, "Buffering..." shows when they run dry.
host tests: pass · nro: built · switch: pending (play from SMB and WebDAV; seek; a slow link)

## v0.14.699 — Switch 2 video player: resume and a progress strip in the file list
The player stores the position per file (full path incl. the mount, last 500, `/config/kefir/video_resume.txt`) when it closes and every 30 s, and continues 3 s before it (from the start after 95 %). The file browser draws a thin strip under the name of a started video. Logic in `sphaira/include/video_resume.hpp` with `tests/test_video_resume.cpp`.
host tests: pass · nro: built · switch: pending (stop, reopen, strip in the list)

## v0.14.698 — Switch 2 video player: KaiVideo-style bar and lists, owner's controls
Bottom bar (file name, Playback / Audio / CC, time, progress with chapter ticks, hints), lists for audio tracks, text subtitles (embedded + .srt, no libass) and Playback (chapters, speed, volume, picture, delays). D-pad left/right 5 s repeating, left stick scrub, L/R 1 min, ZL start, D-pad up/down volume, right stick brightness (lbl, black overlay if lbl fails), X/Y/+/- lists and hide, touch. 3GP and OGV added.
host tests: pass · nro: built · switch: pending (lbl brightness on Switch 2, sticks, subtitles, tap targets)

## v0.14.697 — Switch 2 video player: demux, audio and video in three threads
The measured cause of the lag (the one decode thread waited ~1000 ms/s on audout, so 22 of 25 frames/s came late and were dropped) is gone: a demux thread fills an audio and a video packet queue (bounded by bytes and seconds), an audio thread feeds audout (the sound stays the master clock), a video thread decodes and converts. A seek, pause and the end reach all three threads. The log line per second now shows the queue fill in seconds and frames shown / dropped / late. Engine in `sphaira/source/video/`; text subtitle parser with a host test (`tests/test_video_subs.cpp`).
host tests: pass (video_subs) · nro: built · switch: pending (play the lagging AVI and MOV, read the `[video]` line in log.txt: dropped should be near 0)

## v0.14.696 — NTFS USB drives work
libusbhsfs is now built with NTFS (`USBHSFS_NTFS`, devkitPro package `switch-ntfs-3g`); before, only FAT32/exFAT mounted although the "No USB drive" hint named NTFS. ext4 stays off. Build needs `switch-ntfs-3g` installed.
host tests: not run · nro: built · switch: pending (mount an NTFS drive, browse, copy a file both ways)

## v0.14.695 — video player logs the time of each decode stage (Switch 2)
Once per second `[video] read / decode / scale / audio / wait ms, frames, dropped, late` in log.txt, plus the codec, size, pixel format and decoder threads at open. Temporary: finds why AVI/MOV stutter before the FP18 player work.
host tests: not run (Switch 2 only code) · nro: not built · switch: pending (play the AVI with the log on)

## v0.14.694 — media info in Properties of a video/audio file (Switch 2)
New `source/media_info.cpp` probes the file head with FFmpeg (5 MB / 5 s limits, sync in the Properties box) and returns plain strings: container, duration, bitrate, video/audio streams, subtitle count. Four new i18n keys (Container, Bitrate, Audio, Subtitles) in all languages. CMake: `set_source_files_properties(source/media_info.cpp ... -idirafter;${ffmpeg_dir}/include)` in the Switch 2 block.
host tests: pass · nro: not built · switch: pending (Properties of mkv/mp4/mp3 on Switch 2; the FFmpeg code is not compiled on the host)

## v0.14.693 — "Play with NXMP" hidden on Switch 2 and when NXMP is missing; play entry first in file options
The external-player entry no longer shows on Switch 2, and on Switch 1 only when `nxmp.nro` is on the card (the App Store offer is gone); it moved to the top of the file options list (no category widget used, only the order).
host tests: pass · nro: not built · switch: pending (options list of a video file on Switch 1 and 2)

## v0.14.692 — translations compressed in the romfs, one language read at start (Fire 1.1.4)
The build turns every `assets/romfs/i18n/*.json` into `<code>.json.zst` (zstd -19) plus `index.tsv` (code, language name); `i18n.cpp` lists languages from the index and decompresses only `en` and the selected language. The i18n folder shrinks from 13.1 MB to 3.0 MB (26 files). Source json stays plain in the repo; the SD override stays plain json.
host tests: pass (quick) · nro: not built · switch: pending (language list, language change, SD override)

## v0.14.691 — Hungarian UI language, seeded from upstream hu.json (Fire 1.1.4, FP21b)
`assets/romfs/i18n/hu.json` has 598 of 4794 keys (the ones upstream already translated); the rest shows in English until `tools/i18n-translate` runs for `hu`. Not yet in `languages.json`, so the parity test stays green; the app lists it from the bundled JSON. README language list updated.
host tests: i18n contract pass · nro: not built · switch: pending (Hungarian in the Language list; ő and ű draw with the font)

## v0.14.690 — Ownfoil catalog cards show Installing / Waiting for titles in the install queue (Fire 1.1.2, FP21a)
The install page adds a queue key per title id to the job's keys; `InstallQueue::GetPendingState(key)` tells Running or Waiting and the card draws the tag with the existing tag style (a running job wins over a waiting one).
host tests: not run (no pure logic) · nro: not built · switch: pending (queue two titles from an Ownfoil server: first card says Installing, second Waiting; tags vanish when done)

## v0.14.689 — a phone plugged in pops up like a USB drive; drives and phones open in the last folder
An Android phone in "File transfer" mode (MTP) plugged into the console shows "Phone connected: <storage>" with "Open in file browser", like a USB drive (DBI users looked for this; before, the phone showed only in the browser's source list). A USB drive or a phone opens in the folder last entered on it, kept in config.ini [device_paths] by the device name; walking up with B does not overwrite it; a folder that is gone opens the top folder. EN+UK docs drafts.
host tests: quick pass (new test_device_last_path), i18n contract pass · nro: not built · switch: pending (plug a phone in File transfer mode → box → Open → install an NSP; unplug, plug again → box again; enter a folder, leave with B, plug again → same folder; same for a USB drive; phone with Hub MTP to a PC running → no box).

## v0.14.687 — Switch 2 cursor option and built-in Switch 2 Dark / Light themes (Fire 1.1.4)
New option "Switch 2 cursor" (Settings → Appearance, off by default): the selection cursor becomes a turning four colour ring with a glow, using each card's own corner radius (card rounding is unchanged). Theme key `cursor_style = switch2` turns it on for a theme; the two new themes `switch2_dark_theme.ini` / `switch2_light_theme.ini` (from upstream) use it. Drawing is in the new `ui/nvg_cursor_s2.cpp`.
host tests: pass (quick, i18n contract) · nro: not built · switch: pending (ring looks right on cards, tiles and sidebars, also on Switch 2; both themes in the list)

## unreleased — keep awake while a job runs: already done, checked (Fire 1.1.4)
No code change. `ProgressBox` (ctor/dtor) already holds an `App::SetAutoSleepDisabled` reference, so every job in a progress box (extract, copy/move/delete, dump, backup/restore, firmware, game compress, install queue, downloads) keeps the console awake; yati, curl transfers, stream installs, music and web/FTP/MTP file activity hold their own. Menus hold none. The helper also sets the media playback state, which keeps the screen from dimming; left as is (the transfer screensaver dims the screen itself).
host tests: not run (no code) · nro: not built · switch: pending (copy a big file with the sleep timeout at 1 minute: the console stays awake, then sleeps after the job)

## v0.14.686 — idle frame pacing: 30 fps after 500 ms without activity (Fire 1.1.4)
After 500 ms without input, events, a job, a transfer or an animating widget the loop draws every second frame and sleeps one frame (60 → 30 fps, always on, never stops drawing). Pure logic in `sphaira/include/frame_pacing.hpp`; widgets that animate per frame call `frame_pacing::MarkActive()` (progress box, scrolling title, toast, main page slide and peek, video, hint boxes).
host tests: pass (test_frame_pacing) · nro: not built · switch: pending (menu looks the same while moving; a long title still scrolls smoothly; a toast fades at 60; Switch 2 same)

## v0.14.685 — firmware error 0x24410 (2016-0290) explained; 13 missing translations
ams:su (ams_mitm) holds one firmware install per boot and never clears it. A second install after a failed or stopped one in the same boot got 0x00024410 and the generic "create an issue" text. The error box now says: an earlier attempt is still held, restart the console, install again. The 13 strings no language had (32-bit homebrew, text search, install hints) are translated in all 25 languages.
host tests: i18n contract pass; old failures untouched (libhaze patch fixture, http fixture) · nro: not built · switch: pending (install fails → install again without restart → the new text).

## v0.14.684 — build checkpoint FP9 (v0.14.678–683)
Switch 1 (ReleaseWithInstall) and Switch 2 build with no error; nanovg step 2 and libhaze steps 27–29 apply. No code change.
host tests: pass (--quick per commit) · nro: built (Switch 1 + Switch 2) · switch: pending (see 678–683).

## v0.14.683 — 32-bit homebrew through hbl32, part 1 (Fire 1.1.4)
hbl32 0.5.2 (byte-identical to Fire) is embedded. A 32-bit NRO starts over a game opened with R (back to HOME) or from the Hub's HOME icon (back to /hbmenu.nro) through a one-start `atmosphere/contents/<id>/exefs.nsp` + `/switch/hbl32/next/<id>.cfg`, refused when the title has an ExeFS mod; an interrupted start is cleaned at the next Hub start. Forwarders of 32-bit NROs; the homebrew scan reads the 32-bit flag (3 reads per NRO, not 4) and shows "32-bit". Album and Switch 2: refused with a message. Ported by Codex, reviewed.
host tests: pass (test_launch32) · nro: not built · switch: pending (64-bit NRO still starts; R + game → 32-bit NRO → HOME; Hub icon → 32-bit NRO → Hub; 32-bit forwarder, path with spaces; refusal in Album, on Switch 2, with an ExeFS mod; temp files gone afterwards).

## v0.14.682 — libhaze: object heap grows on demand, folder rename keeps children (Fire 1.1.4)
Patch steps 28 and 29 in `patch_libhaze_recover.cmake`: blocks of the MTP object heap are allocated as needed (the 2 fixed blocks closed the session at about 28 000 objects); a renamed folder renames its children with the same handles, a deleted folder unregisters them, a case-only rename no longer registers a freed object.
host tests: pass (patch script on the patched libhaze copy, `tests/run.sh --quick`) · nro: not built · switch: pending (browse a large SD card over MTP; rename and delete a folder with files, case-only rename)

## v0.14.681 — undo the clear to the theme background (part B of v0.14.680)
It added two bools, a command buffer and a GPU wait on theme load to `App` to save one full screen quad a frame (AGENTS.md: no new App state). The nanovg patch of v0.14.680 stays.
host tests: not run (revert) · nro: not built · switch: pending.

## v0.14.680 — nanovg deko3d: one uniform upload per frame, 8-byte uniform buffer bug, clear to the theme background (Fire 1.1.x)
`patch_nanovg.cmake` step 2 (own marker, runs on trees that already have step 1): fragment uniforms go to the GPU once per frame, texture and blend state are bound only on change, the uniform buffer was `allocate(sizeof(FragmentUniformSize))` = 8 bytes. The frame clears to an opaque colour BACKGROUND and the first widget skips its full screen quad (`App::recordStaticCommands`, `DrawElement`); Switch 2 (GLES) is not touched. Checked: step 2 applies to the pristine pinned nanovg 845c9fc and to a step-1 tree, is idempotent, and gives the same file on both.
host tests: pass (`--quick`; no host test for the cmake patch) · nro: not built · switch: pending (menus and all pages look the same, no garbage colours; change theme in Settings and see the background change at once; image wallpaper theme; Switch 2 build)

## v0.14.679 — text viewer: search, mixed line breaks, 500-character keyboard guard, new extensions (Fire 1.1.x)
Y searches the lines (X next, options hold previous), keeps each CR LF / LF break of a mixed file on save, refuses to edit a line the keyboard would cut (500), a failed load blocks save; `.jsonc .diz .cht .pchtxt .ssa` open as text. New `text_search.hpp` + `file_viewer_text_search.cpp`.
host tests: pass (`--quick`, new `test_text_search`) · nro: not built · switch: pending (Y search and X next in a text file; edit a mixed CR LF/LF file and save; edit a 600-character line)

## v0.14.678 — Ownfoil queue one key per file, WebDAV file dates, lazy theme list (Fire 1.1.x)
Ownfoil: a file that a waiting or running job has is not queued again ("base + update", then "update" installs the update once). WebDAV: PROPFIND reads `getlastmodified` into `st_mtime` (`webdav_path.hpp`, host test). Themes are scanned when a page first asks for them, not at start.
host tests: pass (`--quick`) · nro: not built · switch: pending (queue base+update then update alone; WebDAV file dates in the browser; Settings > Theme list shows the current theme selected)

## v0.14.677 — build checkpoint for the Fire 1.1.4 fixes (v0.14.673–676)
`yati_pipeline.cpp` includes `zstd_errors.h` for the NCZ out-of-memory check. Code review of v0.14.673–676: no other change; the 673–676 entries were rewritten from cp1252 to UTF-8.
host tests: pass (--quick, after 676) · nro: built (ReleaseWithInstall) · switch: pending (see 673–676).

## v0.14.676 — libhaze BigFile on SendObjectInfo, SMB mount name buffer, option label (Fire 1.1.x)
A new libhaze patch step creates a file as BigFile when the PTP size field reads 4 GiB or more (ec909022, step 27 at the end of the chain). The devoptab mount name buffer is FS_MAX_PATH (65d49f6a). The en.json value of 'Created nested folder' is now 'Create nested folder' (the key stays).
host tests: pass (--quick, test_patch_libhaze) · nro: not built · switch: pending (5 GB file to FAT32 over MTP from a host that uses SendObjectInfo; long SMB share names)

## v0.14.675 — NCZ out-of-memory result, install not failed after the title is installed, install without microSD, error hints (Fire 1.1.x)
NCZ zstd out of memory has its own result and hint, the Applet hint reuses the hold-R text (63266afe, ac8a6dfd). The launch version push retries and no longer fails an installed title (674b8ab2). Install to system memory works without a microSD (c08a581d). Error hints for refused signatures (0x1FB402), tickets (0x291) and microSD (0x1FC05, 0x21005), all hidden from the issue report (1fb42f9d). Also fixes two log lines of v0.14.674 that had a broken newline.
host tests: pass (--quick) · nro: not built · switch: pending (install without microSD, Applet NCZ install, install with missing signature patches)

## v0.14.674 — key generations 21-23, title language entry first, display version by control content id (Fire 1.1.x)
NCA key generations 0x15-0x17 get names (ff53f91e). The title name takes the system-language NACP entry first, then ns (ada9b9d7). The display version of an exported update is read by the control content id found for the entry, so updates only on the game card keep it in the NSP name (988efb79).
host tests: pass (--quick) · nro: not built · switch: pending (zh-CN console game names; export of a game card update NSP name)

## v0.14.673 — forwarder romfs with 3+ files, forwarder meta NCA size (Fire 1.1.x)
Romfs files after the second are linked in order (9a554f29). The forwarder meta records the size of its NCA, and `ncm::GetContentSize` reads the real size from the storage at export, move, backup and the NCM filesystem (84f3197b).
host tests: not run · nro: not built · switch: pending (export, move and backup of an old and a new forwarder)

## v0.14.672 — build fix
`mod_store.cpp` called `delete_tree::Delete` without the new `failed` argument from v0.14.671.
host tests: not run (no logic change) · nro: built (ReleaseWithInstall, as 0.14.671 + this fix) · switch: pending.

## v0.14.671 — a folder delete names what failed; 0x1002 is "folder not empty"; 3 session logs
A user's File Browser delete stopped with "Failed to delete files" and 0x1002 (2002-0008 DirectoryNotEmpty, mislabeled `FsError_PathNotFoundFsDev`): the folder kept entries its listing did not show. The entry-by-entry delete now finishes such a folder with one recursive call; the error box names the file or folder and explains the code; every coded error box goes to errors.txt; log.prev2.txt keeps a third session.
host tests: fail only in untouched http fixture + docs/site labels · nro: not built · switch: pending (delete a folder; read errors.txt and log.prev*.txt after 3 starts).

## v0.14.670 — OpenPak needs system firmware 22.5.0 or newer
A console on 18.x could switch OpenPak on and then got 2124-4798 while linking. Below 22.5.0 the switch stays off and a box says the firmware is outdated; Update firmware opens the Updater on the Firmware tab; an OpenPak already on is removed from the card at the next start.
host tests: quick pass · nro: built · switch: pending.

## v0.14.669 — Download Kefir Cheats: pick the installed games, no unpacking of the whole pack
The full pack (switch-cheats-db contents.zip) goes through the 60FPS/GFX flow: downloaded into memory, only installed games are read, a tick list (games with a file for the installed version start ticked), cheats merged by name. It no longer unpacks ~2,200 title folders into /atmosphere/contents (on FAT32 a folder holds ~32k such names; a user saw FsError_PathNotFound). Docs EN/UK drafts, video 08 script and subs updated.
host tests: quick pass (full run: archive.org http fixture and 8 doc labels in other pages fail, not this change) · nro: built (ReleaseWithInstall) · switch: pending (full pack on a console with several games).

## v0.14.668 — Kefir install: reboot warning before the download, automatic reboot after it
One-button notice before the download; no "Reboot now?" question after unpacking (the Kefir-then-firmware chain still reboots after the firmware). New string in 25 languages; updater docs EN/UK and video 06 script updated.
host tests: quick + i18n contract pass · nro: not built · switch: pending.

## v0.14.667 — Updater: "Update all" (Y) only on the Apps tab
The Kefir and Firmware tabs no longer show or react to the Y "Update all" button.
host tests: quick pass · nro: not built · switch: pending.

## v0.14.666 — translations of 13 strings in 24 languages
host tests: i18n contract pass · nro: built · switch: pending.

## v0.14.665 — OpenPak patches v0.3.45
Patch folders +0/-0, 86 files.
host tests: pass (quick) | nro: built | switch: pending

## v0.14.664 — unlink: say what happens, revoke on openpak.org
The unlink and delete boxes name the profile and account and say the backup is of all profiles and changes nothing. A local unlink left the link on the OpenPak server: Hub now calls DELETE /me/links/switch (not when another profile here uses the account).
host tests: quick pass · nro: built · switch: pending (server answer: log line "[openpak] revoke switch link").

## v0.14.663 — OpenPak: profiles and accounts on one page
Fix: the link record was written with dashes and read without, so no profile was ever seen as linked to OpenPak. The Users page shows console profiles and OpenPak accounts side by side (bar Sign in | Create account); Kefir Settings and the start reminder open it; the separate Accounts page and the profile pop-up are gone. Settings rows are centred vertically.
host tests: quick pass · nro: built · switch: pending.

## v0.14.662 — OpenPak: the start reminder knows what is missing
Silent while a profile is linked to OpenPak (read from the console, not only from the record). Otherwise one box: add an account, or link the profile (directly when there is one profile and one account), or go to Users when every profile is linked elsewhere. No second box.
host tests: quick pass · nro: built · switch: pending (no account, unlinked profile, linked profile = no box).

## v0.14.661 — OpenPak: sign in from a phone, button bar, account page with sections
Accounts: "Sign in | Create account" bar under the list; sign-in asks phone/PC (one page, e-mail + password) or console keyboard; an account page has sections on the left (X refresh, Y website, + sign out); Users options get "Accounts". "Sign in again" no longer removes the account before the new sign-in succeeds.
host tests: quick pass · nro: built · switch: pending (phone sign-in, bar with d-pad and touch, account page, Users options).

## v0.14.660 — OpenPak: Accounts (several accounts, an account page), link asks for the account, Restart row
Kefir Settings → OpenPak → Accounts replaces "OpenPak account" and "Account details": accounts are listed, added by sign-in (keyboard) or sign-up page, each has a page (name, e-mail, friend codes, platforms, cloud saves, friends, linked profiles). "Link to OpenPak" needs an account and asks which one. "Restart needed" opens the hold-A dialog; no grey lamp on the release row. The one-account keys of 0.14.659 migrate on first use.
host tests: quick pass (see the build) · nro: not built · switch: pending (several accounts, details page, link with the chosen account, Restart row).

## v0.14.659 — OpenPak: "Account details" (sign in from the console)
Kefir Settings → OpenPak → Account details: sign in with the OpenPak e-mail and password (masked keyboard; openpak.org gets the password, Hub keeps only the token), see the account name, e-mail, friend code and the profiles linked while it was signed in. The curl layer no longer logs POST bodies (size only).
host tests: quick pass (see the build) · nro: not built · switch: pending (sign-in, wrong password, sign-out, a profile listed after a link).

## v0.14.658 — OpenPak patches v0.3.44
tools/openpak/sync.py: release 0.3.44 adds Horizon-OC tuning import to the patcher; its patch files are the same as in 0.3.42, only the pinned tag changes (the Settings row no longer shows an update).
host tests: quick pass (run with the next build) · nro: not built · switch: pending.

## v0.14.657 — deleting shows the file name and the files/s; the game name scrolls in the details header
Deleting a mod (and every delete_tree user) names the file being removed, shows done / total and files per second, and sleeps 1 ms per file so the buttons answer. The screensaver of a delete shows "done / total files · files/s" instead of a speed plot stuck at zero. A game name wider than the left column scrolls instead of running over "Play time". host tests: not run; nro: built after this entry; switch: pending.

## v0.14.656 — mod install and delete can be minimised; install summary; fast unpack for archives from the PC
R3 minimises the install and the delete box (the speed plot stays in the minimised-capable box); the "Mod installed" window shows time spent, average and max speed. One writer lane again (two gave no gain). The pipelined unpack now also serves sd_inbox, SD bundles, kaiHEN and the file browser Extract (repeated destinations wait for the writer). host tests: quick green; nro: built; switch: pending (R3, plot, leaving the menu while deleting, overwrite policies, speed).

## v0.14.655 — Users: "Unlink Nintendo Account" unlinks only the profile under the cursor
With nothing marked it used to unlink every linked profile (and every profile whose link status could not be read); marked profiles are still unlinked together.
host tests: not run · nro: not built · switch: pending (unlink one profile with nothing marked: the others stay linked).

## v0.14.654 — deleting a mod shows a bar and goes file by file (one recursive delete froze every button on the console)
mods::Delete and the staging clean-up share mods::RemoveTrees; "Delete all mods" of a game is not changed yet.
host tests: quick pass · nro: built (Switch 1) · switch: pending

## v0.14.653 — mod unpacking with two writer lanes (experiment; LANES = 1 in archive_extract_native.cpp gives v0.14.651)
Files go to a lane by their folder. v0.14.651 took 614 s for the TOTK zip (one writer: create 246 s, write 213 s, open 60 s, close 56 s).
host tests: quick pass · nro: built (Switch 1) · switch: pending (compare wall_ms in the "[ARCHIVE] native:" line with 614 s)

## v0.14.652 — "Link to OpenPak": a floating registration request + the Add-user screen
Mode 7 is a "sign in to a temporary other account" dialog. Link now creates a floating registration request (acc:su 210), shows mode 8 with its session id, then registers the Nintendo Account for the profile (cmd 103). Every step logs "[acclink]".
host tests: quick pass · nro: built (Switch 1) · switch: verified by the owner (Link opens the OpenPak sign-in page; 1 MiB work memory and cmd 103 on an existing profile work).

## v0.14.650 — "Link to OpenPak": back to the existing-profile screen (mode 7)
Mode 8 is the Add-user step: it takes a registration request id, not a profile id, and failed with 2124-0281.
host tests: not run · nro: not built · switch: pending (does "Link" open the OpenPak sign-in page).

## v0.14.651 — mod install: leftovers of an aborted unpack are deleted file by file with a bar (one recursive delete hung the console)
host tests: quick pass · nro: built (Switch 1) · switch: pending (install the TOTK zip after an aborted one)

## v0.14.649 — mod unpacking: the files are created by the writer thread, grow as they are written (v0.14.648 froze the console); speed plot and the file name on the install box
host tests: quick pass · nro: built (Switch 1) · switch: pending (install the TOTK zip again; the log has "[ARCHIVE] native:" lines)

## v0.14.648 — mods install from an archive on three threads
One thread reads and unpacks, one creates folders and files at their final size, one writes; the card is committed every 256 files instead of twice per file. Other extractions are unchanged.
host tests: quick pass · nro: built (Switch 1) · switch: pending (install the TOTK zip: 0.14.645 took 18 min; compare, and send the "[ARCHIVE] native:" log line; then start the game).

## v0.14.647 — "Install as mod": the game list shows installed games; the others are behind a row
Archived games no longer count as installed (also in "Create folder with Title ID"). B steps back; B on the first list asks before stopping the install.
host tests: quick pass · nro: built (Switch 1) · switch: pending (install a mod: only installed games, then "Not installed games", B back, B again asks).

## v0.14.646 — OpenPak: the "link a Nintendo Account" screen; the reminder asks to link a profile
"Link to OpenPak" now opens the screen a new profile gets (IntroduceExternalNetworkServiceAccountForRegistration).
The start reminder asks to link a profile instead of making an account and a new profile.
host tests: not run · nro: not built · switch: pending (the screen; log line "[openpak] link screen:").

## v0.14.645 — "Install as mod" works from the file browser; the bar moves while an archive is listed
The installed-games list was asked without an ns session (error 0xE401 unless the Games menu held one). Listing an archive now moves the progress bar.
host tests: quick pass · nro: built (Switch 1) · switch: pending (from /games, open a mod zip, Install as mod: the bar moves, the game list opens, the mod installs).

## v0.14.644 — "Link to OpenPak" opens the account link screen, not the profile page
It now calls the console's IntroduceExternalNetworkServiceAccount screen for the chosen profile.
host tests: quick pass · nro: built (Switch 1) · switch: pending (which screen it shows; log line "[openpak] link screen:").

## v0.14.643 — OpenPak "Create account": QR code or the console browser
The box shows the QR code of openpak.org/register and an "Open browser" button, instead of opening the browser at once.
host tests: quick pass · nro: built (Switch 1) · switch: pending. 0.14.633 "Link to OpenPak" opens the right page (owner check).

## v0.14.642 — the Backups list shows a backup made in the badge
A list read while the backup ran stayed without the new copy.
host tests: quick pass · nro: built · switch: pending (back up, R3, open the Backups tab at once, switch tabs after the toast: the new copy is there).

## v0.14.641 — Switch 2: Kefir Hub plays video, M4A, AAC and Opus itself
FFmpeg (devkitPro's Switch 1 build) is linked in: A on a video file plays it full screen (CPU decoding); music now includes M4A, AAC, ALAC, Opus. Switch 2 no longer offers KaiPlayer / KaiVideo / SwitchWave.
host tests: quick pass · nro: built (Switch and Switch 2) · switch: pending (1080p H.264 MP4 and MKV: picture, sound, sync, pause, seek; an .m4a and an .opus).

## v0.14.640 — required versions reset after a system update; manual save backup can be minimized
On start, newer system software than last time (`[config] last_firmware[_emummc]`) runs Reset required version for every game. Manual backup and its auto-sync run as the R3 corner badge; meanwhile another backup, restore and delete say "still running".
host tests: quick pass · nro: built · switch: verified 2026-12-14 (v0.14.642, emuMMC: reset for 17 games, every `import` 0x0; the manual backup minimises and expands). Not checked: Restore refused while it runs, Stop, auto-sync in the badge.

## v0.14.639 — a game keeps one name: the title cache stores the name shown first
The first load took the system's language choice, the title cache took its own, so a game's name (and backup folder) changed after a restart. Names cached before stay until the title cache is cleared.
host tests: not run · nro: not built (syntax check only) · switch: pending (clear the title cache, start the Hub twice: the same game names both times).

## v0.14.638 — save backups: find a game's copy when its folder has another name
A game's name, and so its backup folder, can change between runs. A copy of another user in the current folder stopped the search, so Backup wrote a duplicate and Restore did not list the older copy (Mario + Rabbids).
host tests: quick pass · nro: not built (LTO link error while other sessions edited the tree; the file passes a syntax check) · switch: pending (back up Mario + Rabbids again → "already up to date").

## v0.14.636 — crash in the auto backup: no hidden icon textures, GPU blocks in the log
Crash 0x367 (deko3d could not make a GPU memory block) under `ProgressBox::Draw` after ~128 auto backups. The badge and the saver make no icon texture now; `[GPU] block N` lines log pool growth. Root cause of the failed block is not proven (`DkResult_Fail`, not out of memory).
host tests: quick pass · nro: built · switch: pending (open Games and every Saves tab, scroll to the end, then count the `[GPU] block` lines in log.txt: menu icons may be what grows the pool).

## v0.14.635 — Reset required version: several games never end in an error
Games that cannot be reset are skipped silently, also when none of the selected ones can be. One game still shows the error.
host tests: quick pass · nro: not built · switch: pending (select archived games only → Reset required version → no error box).

## v0.14.634 — Switch 2: Kefir Hub plays music itself
A on MP3 / FLAC / WAV / OGG / DSD on the card plays it in the Hub (decoders of KaiPlayer, MIT): pause, ±10 s, L/R songs of the folder. M4A, AAC, Opus still go to KaiPlayer.
host tests: quick pass, decoder glue checked once on the PC · nro: built (Switch 2; Switch 1 not rebuilt) · switch: pending (open an .mp3: sound, pause, seek, next song, B stops it).

## unreleased — Themes: a pack laid out from the SD root unpacks to the right place
`themes/` and `atmosphere/exefs_patches/` entries of a theme zip now go to the SD root, not inside `/themes/` (Mario BG Modern 2.0).
host tests: not run · nro: built · switch: pending (download "Mario BG Dark", check `/themes/Mario BG Modern/`).

## v0.14.633 — OpenPak: "Create account" and "Link to OpenPak" on the Users page
Users has a "Create OpenPak account" tile after the profiles and a sidebar entry that opens openpak.org/register in the console browser.
"Sign in to OpenPak" did nothing; "Link to OpenPak" asks about the account, then opens the console's profile page (Link Nintendo Account).
host tests: quick pass · nro: built (Switch 1) · switch: pending (the profile page and the tile).

## v0.14.632 — File Browser: the AppStore now searches for the media player; Switch 2 gets KaiPlayer / KaiVideo
The "No media player found" (and NXMP) prompt opens the store with the player searched; an empty result says so. Switch 2 offers KaiPlayer (music) or KaiVideo: they do not take a file path, so the file is picked again inside.
host tests: C++ suites pass, the doc-label check fails on 8 older labels · nro: built (Switch 1 and 2) · switch: pending (open an .mp3 with no player, install, open it again).

## v0.14.631 — OpenPak: sign in from the Users page, account reminder, game badges
The account box opens Users (create a profile there, then Sign in to OpenPak); a reminder at start; badges OpenPak Live/Beta/Alpha on installed games.
host tests: quick pass · nro: built (Switch 1) · switch: Users-page sign-in entry and game badges verified by the owner.

## v0.14.630 — game details: the game version next to the file version number
- Content tab: the base game and the update rows show `v720896 (1.4.3)`, each from its own Control NCA (before, only the base row had it, with the update's version: `1.4.3 (v0)`). The delete question shows the same.
- host tests: quick pass; nro: built (Switch 1); switch: pending (open a game with an update: both rows show their own version).

## v0.14.629 — OpenPak patches v0.3.42
Adds the OpenPak ssl patch for system firmware 23.6.0 and new D2R trust patches.
host tests: quick pass · nro: built · switch: pending.

## v0.14.628 — fan curve: the console follows it exactly
- Apply also writes `rate_select = str!table` to `[tc]`: tc no longer spins the fan up on fast heating (20 %+ on a cold console). A curve saved earlier needs one Apply and a reboot.
- host tests: quick pass; nro: not built; switch: the ini line is verified on an OLED (23.0.1), Hub writing it is pending; the top temperature in a heavy game is pending.

## v0.14.627 — mods: `romfsliteex` / `romfslite` move with the rest of the mod
- Disabling a mod left its `romfsliteex` folder at the top of the game's folder. Both names are mod parts now: off and on, install from a folder or archive, delete, the LayeredFS badge. A mod that was already split shows the leftover folder as [[Unnamed mod]]: move it into the mod's `disabled_<name>` folder by hand once.
- host tests: quick pass; nro: not built; switch: pending (disable and enable a RomFSLite EX mod: both folders move).

## v0.14.626 — OpenPak is off on Switch 2
- Switch 2 shows no OpenPak and writes nothing for it; a failed switch-on no longer leaves the row on. User docs are draft blocks.
- host tests: quick pass · nro: built (Switch 1 and Switch 2) · switch: pending.

## v0.14.625 — OpenPak replaces Nextendo
- Kefir Settings → OpenPak does the OpenPak Switch Patcher's job (signed domain list from openpak.org, patches v0.3.39, account link); Nextendo stays only as leftover removal. Not ported and the open Kefir dns_mitm patch 0010 issue: docs/dev/OPENPAK.md. openpak-sync.yml has its schedule off.
- host tests: no new failures (archive.org fixture, EN/UK parity, 8 doc labels fail as at 0.14.624; fetch and ceiling parsing have no host test) · nro: built · switch: pending (all of it).

## v0.14.624 — translations for release
- The new strings are translated into all shipped languages; Kazakh is kept in Latin script.
- host tests: i18n deployment contract pass; other full-run failures as before; nro: built; switch: pending.

## v0.14.623 — App Store: Y searches
- Y in the App Store list opens the search, the same as Options -> Search.
- host tests: quick pass; nro: built; switch: pending.

## v0.14.622 — the Title Mode help leads to the HOME Menu icon
- Web browser in Applet Mode, and "How to enter Title Mode": with a Hub icon it says to open it; without one the Hub asks to add it, and the start through a game is the answer to "No". The help is now translated.
- host tests: quick pass; changed files syntax-check for both consoles; nro: not built; switch: pending.

## v0.14.621 — the NSZ warning of a card install leads to the HOME Menu icon too
- Applet Mode, NSZ/XCZ in the queue: with a Hub icon the warning says to open it; without one the Hub asks to add it first. "Start a game holding R" stays for those who answer no. One shared offer for MTP, FTP and the card queue.
- host tests: quick pass; changed files syntax-check for both consoles; nro: not built; switch: pending.

## v0.14.620 — Ownfoil: Options is on +
- The Ownfoil store opens Options with + (it was X); the "no servers" hint says so in all languages.
- host tests: quick pass; nro: not built; switch: pending.

## v0.14.619 — Applet Mode refusal leads to the HOME Menu icon
- A refused MTP/FTP install: with a Hub icon it says to open it; without one it asks to add it (on sysMMC: only if it is the main system). "Start a game holding R" is now the answer to "No". The MTP connect notice follows the icon.
- host tests: quick pass; changed files syntax-check for both consoles; nro: not built; switch: pending (drop a game over MTP from Album on a console with no Hub icon).

## v0.14.618 — Selection mode: A does what X does
- While something is ticked, A ticks / unticks the row (footer: "Select") in games, saves, homebrew, file browser, users, Wi-Fi, backup and mod lists, image viewer, ROM lists; actions on the ticked rows stay on +.
- Unchanged (A is their only confirm): restore pickers, install queue, extract box, cheat download. host tests: quick pass, full run fails only as before this change; nro: built; switch: pending.

## v0.14.617 — MTP/FTP install: a refusal instead of a crash in Applet Mode
- A dropped game (or other install file) in Applet Mode aborted the Hub: the 72 MB stream buffer did not fit. Now the Hub checks for the room first, refuses the file and says to start a game while holding R.
- The notice on MTP connect says the same (it named only NSZ before). USB install keeps the old text.
- host tests: quick pass; the two files compile; nro: not built; switch: pending (drop a game over MTP in Applet Mode).

## v0.14.616 — folder sync: letter case makes no second row
- A mod's drop file with `…DEC000` no longer adds a second entry beside `…dec000`: the card folder and owner/repo compare without case (the folder inside the repo keeps case).
- host tests: quick pass; nro: not built; switch: pending.

## v0.14.615 — Updater: Edit a folder sync
- Apps tab → **+** on a folder sync → Edit: change the GitHub link (same card folder: the row offers the update) or the card folder (the new folder gets all files, the old ones stay).
- host tests: quick pass; nro: compiled in the parallel session's builds of the same tree, not released; switch: pending (edit the link, then the folder, then Update).

## v0.14.614 — Switch 2: back up an update and delete it; restore it later
- Game Details → Content → update → "Back up and delete update" copies the NCAs and the meta record to `/config/kefir/update_backup/<id>/v<version>/`, deletes the update and resets the required version. Game options → "Restore update v…" installs it again (only with no update installed). Refused for the game the Hub runs inside. NCA hashes are not checked, sizes are (as VersionForge `content.c`).
- host tests: quick pass, i18n contract fails on keys not yet translated into the other 24 languages; nro: built (Switch 1 and 2), not released; switch: pending (Switch 2: back up a small update → `info.bin` in the folder, older version starts; Restore update → game updated; cancel during backup → update stays, no folder).

## v0.14.613 — Switch 2: Reset required version
- Switch 2 Games options show "Reset required version" (as VersionForge `launch_check.c`, MIT): launch version 0 in avm and ns (cmd 36), then the game's update entry in the system version list gets the installed version. Deleting an update and the start-up reset write both copies too. No update backup or DLC rewrite on Switch 2. Log: `[launch version] sw2`.
- host tests: quick pass; nro: built (Switch 1 and 2), not released; switch: pending (Switch 2: delete an update, or take a game that asks for it → Reset required version → the older game starts; no notice; send the log line).

## v0.14.612 — build fix
- `nextendo_apply.cpp` used `R_RETURN`, which the Hub does not define (from v0.14.610); a plain `return` now.
- host tests: quick pass; nro: built (Switch 1; Switch 2 not built); switch: pending.

## v0.14.611 — Properties: last access without a false 00:00:00; fan state in the log
- Files → Properties: FAT keeps only the date of the last access, so the line shows the date alone. Opening the fan curve screen logs once who drives the fan (`[FAN] at open`: tc control, skin, SoC, PCB, fan level), to find the spin-up to ~50% after a long sleep (OLED, HOS 23.0.1; cause open).
- host tests: quick pass; nro: not built; switch: FTP and file row times of v0.14.608 verified; pending: last access line, `[FAN] at open` after a long sleep.

## v0.14.610 — the browser check no longer needs a hosts line
- Confirmed on a console: Kefir's nim patch (`nim_browser_check`, firmware 17.0.0–23.6.0) makes the system browser open. The Hub no longer writes the `bvc-hac-lp1.cdn.nintendo.net` line (v0.14.588 machinery removed); at every start it deletes the old line (dead Nextendo server or GitHub Pages) from the hosts files and leaves other lines as they are. Firmware 12–16 has no browser check; firmware above 23.6.0 needs a new patch (Kefirosphere `NimPatch` step) until the `nim_mitm` patch 0042 is tested.
- host tests: quick pass; nro: not built; switch: pending (a console that had the GitHub line: it is gone after the start, the browser still opens).

## v0.14.608 — file times: Properties, time in the file row, FTP in UTC; fan module holds speed on a short tskin gap
- Files: the row shows date and time; File Options → Properties shows Created, Modified, Accessed. FTP LIST and MDTM send UTC (local → UTC with the console time zone rule), so Windows Explorer no longer shows +2 h; MDTM gains seconds. Fan module: a tskin read gap under 10 s keeps the speed instead of following the hotter SoC (SoC >= 80 C still forces full speed).
- host tests: quick pass; nro: not built; switch: pending (Explorer FTP times = console time, Properties view, fan after wake with the module running).

## v0.14.609 — review fixes for v0.14.604–607
- folder sync: the manifest name is cut to fit FAT and ends with a hash, so folders whose names differ only in characters a file name cannot take no longer share one; an old manifest is moved once at load to its only entry (shared ones are dropped), no longer read as a fallback.
- folder sync: `Nintendo.`, `emuMMC ` and short names (`NINTEN~1`) are refused like the real folders; a refused folder has its own message and a dropped saved entry is logged.
- saves: the deep-folder notice comes after the backup is written.
- emuMMC marker: a marker that failed to write is deleted.

## v0.14.607 — the right emuMMC marker: file_based or raw_based
- emuMMC: the missing marker is told by the folder. The folder `emuMMC/emummc.ini` points at with a non-zero `sector` gets `raw_based` (the sector, 4 bytes); a folder with `eMMC/00` gets an empty `file_based`; any other folder is left alone.

## v0.14.606 — missing file_based marker of an emuMMC
- emuMMC: at start, a `/emuMMC/<name>` folder that holds `eMMC/00` but neither `raw_based` nor `file_based` gets an empty `file_based`. Without it Nyx does not list the emuMMC, and a user who turned it off could not turn it on again.

## v0.14.605 — folder sync never writes into the console folders
- folder sync: a local folder below `/Nintendo`, `/emuMMC` or `/bootloader` (any letter case) is refused, in the list file, in a mod's `folder_sync.d` entry and in the menu.

## v0.14.604 — folder sync manifests per local folder; deep-save backup notice; DBI package renamed
- folder sync: the manifest name now has the local folder in it, so two entries of one repo for two folders keep two manifests; an old manifest is read as a fallback; a manifest path that leaves its folder is dropped.
- saves: a backup that had to shorten very deep folders tells the user that only Kefir Hub restores it with the original structure.
- DBI translations package moved to `/config/sphaira/packages/Software/DBI/Multilanguage`.

## v0.14.603 — small fixes from the audit (group 7) and the review of v0.14.598–602
- settings: `system_settings.ini` and the other ini files that the Hub rewrites are written next to the file and swapped in (a cut leaves the old file whole); `/atmosphere/config` is swept at start.
- battery: the charge-cut watchdog thread is stopped and closed at exit; the drain page waits only for burn threads that really started.
- App Store: a manifest line with a path that does not fit the buffer is skipped (was cut).
- kaiHEN (Switch 2): the zip is listed first; nothing is written when it has no `HEN_PATH`.
- mods: Update first turns the mod off (renames only), writes into its `disabled_` folders and turns it on again; a failed update leaves it off and says so. Rename proposes a free name (`UniqueName`).
- DLC required version: Restore keeps the stored value when the DLC was not reached; a higher value replaces a lower one; the log is read as digits only and its folders are made without `std::filesystem`.
- saves: the relink of the `/.khub_long` pieces is armed before the first write, so a cut unzip puts them back too.
- copy list: a backslash in a path is refused as written.
- docs: ARCHITECTURE.md (20 menus, the thread gap closed), plan.md header.
- host tests: `--quick` pass · changed Switch 1 sources syntax-checked · kaihen_update.cpp (Switch 2) not compiled · nro: not built · switch: pending

## v0.14.602 — a mod with the same name: Update, Replace or Rename
- The question is a list: Update, Replace, Rename, Back. Rename asks for another name (suggested: the name and " 2") and asks again if that one exists too.
- host tests: `--quick` pass · mod_install.cpp syntax-checked with the Switch compiler · nro: not built · switch: pending

## v0.14.601 — mod with the same name: Update or Replace
- Installing a mod under a name that exists asks: Update (the new files are written into the mod folders it already has, nothing is deleted, on/off stays, merged files are invalidated first) or Replace (the old mod goes, as before). A game loader folder on Switch 2 keeps Replace only.
- host tests: `--quick` pass · mod_install.cpp syntax-checked with the Switch compiler · nro: not built · switch: pending

## v0.14.600 — restore the required version of a DLC
- Game card, Content tab, DLC menu: "Restore required version" puts back the game version the DLC asked for before the reset lowered it (value from /config/kefir/dlc_required.txt; the line is removed after the restore).
- host tests: `--quick` pass (dlc_required_log extended) · changed sources syntax-checked with the Switch compiler · nro: not built · switch: pending

## v0.14.599 — saves and DLC requirement
- Save restore: the short pieces of a deep save tree (/.khub_long) are put back on every exit after the commit; if that fails the user is told. A backup tells the user too when the pieces could not be put back.
- Reset required version: a DLC that was lowered keeps its original demand in /config/kefir/dlc_required.txt (first value stays), and the manual reset lists the lowered DLC in a notice.
- host tests: new test_dlc_required_log, `--quick` pass · changed sources syntax-checked with the Switch compiler · nro: not built · switch: pending

## v0.14.598 — copy_files.txt stays inside Kefir folders
- CopyListedFiles writes only under /bootloader, /atmosphere, /switch, /config, /kefir and /payload.bin; lines with .. or other targets are refused and logged.
- host tests: `--quick` pass · kefir_changelog.cpp syntax-checked with the Switch compiler · nro: not built · switch: pending

## v0.14.597 — third review round
- The Kefir update error path returns a real error code; a failed discard of the old /kefir is retried at once so the next start does not restore it.
- test_safe_swap: stale .khub_old + missing dest + a good swap.
- host tests: `--quick` pass · kefir_changelog.cpp syntax-checked with the Switch compiler · nro: not built · switch: pending

## v0.14.596 — second review round
- The Kefir update swaps /kefir with safe_swap (kefir.khub_old comes back at the next start after a cut); Stop is shielded before the check; Swap restores a lone .khub_old first.
- KeepUserHekateIni skips the final Kefir file and treats autoboot_list=1 as an update entry only while !kefir_updater.ini is on the card. A bundle stream no longer shows the plain-archive notice.
- host tests: `--quick` pass · changed sources syntax-checked with the Switch compiler · nro: not built · switch: pending

## v0.14.595 — review fixes for the plain archives and the Kefir update
- A plain archive (not .kefir-sd) can no longer use `.kefir/` rules or inner archives to write outside switch/, atmosphere/contents and atmosphere/exefs_patches. Saves that stay are no longer counted as refused files; a streamed plain tar now shows a notice with the refused count.
- KeepUserHekateIni always saves the newest user hekate_ipl.ini (not an update entry: it has autoboot_list=1). update.te and install.bat keep only its [config] block; Kefir boot entries win.
- host tests: `--quick` pass · changed sources syntax-checked with the Switch compiler · nro: not built · switch: pending

## v0.14.594 — an interrupted update no longer leaves the card half-written
- Kefir update: every file (payload.bin, /bootloader, copy lists) is copied next to its target and swapped in; hekate_ipl.ini and the !kefir_updater.ini entry go last, so a cut before them leaves the old Kefir booting. After /kefir is swapped a confirmed Stop waits for the end.
- New `safe_swap` (old file goes aside to `.khub_old`, back on failure) used by the Hub self-update, downloads and `MovePath`. At start the Hub restores or removes leftovers (`.khub_old`, `.khub_new`, /kefir.new, the Kefir zip).
- host tests: `--quick` pass (new test_safe_swap) · changed sources syntax-checked with the Switch compiler · nro: not built · switch: pending

## v0.14.593 — the Trash takes the boot quarantine of hekate
- The boot guard in hekate (patch 0019) moves third-party boot files to `/config/kefir/trash/q<n>` after two starts that did not finish. The Hub stamps such an item (time 0) at its start, says so once, and restores it from the Trash like any other item (30 days).
- host tests: `--quick` pass · nro: not built · switch: pending (hekate guard and Ultrahand flag need a console)

## v0.14.592 — a mod archive writes only into mod folders; Kefir update keeps hekate_ipl.ini
- An archive that is not a `.kefir-sd.*` bundle (inbox, MTP, install drive) writes only into `switch/`, `atmosphere/contents/` and `atmosphere/exefs_patches/`; the other files are counted, logged, and the delete question starts on Keep. The protected folders (`Nintendo`, `emuMMC`, `bootloader`) ignore letter case.
- Kefir update: Hub saves the user's `hekate_ipl.ini` to `/config/kefir/keep/` before the update boot entry replaces it; `update.te` puts it back when it differs from the shipped copy.
- host tests: `--quick` pass · nro: not built · switch: pending

## unreleased — tool: nim patch that lets the system browser open without a server
- `tools/nim/make_browser_patch.py` builds an IPS patch for the `nim` module (task `SafeSystemVersionTask` returns success at once), found by code for every firmware 17.0.0–23.6.0 (11 builds); files are in the Kefir package, `atmosphere/exefs_patches/nim_browser_check/`. Notes: `docs/dev/NIM-BROWSER-PATCH.md`.
- host tests: contract test pass · nro: not built · switch: pending (restart the console on emuMMC, open the browser)

## v0.14.591 — mod merge: edge cases from the fourth review
- A refused change of mods (the game holds a merged file) keeps the mark of a stopped merge too: `merge::Invalidate` empties the merged folder first and removes the work folder after it. A user's own folder `merging_tmp` or `disabled_!merged` makes Enable / Disable fail with nothing changed (before, the answer was lost and a merge started at every visit). The work folder of a stopped merge goes when the game's last mod goes. No "Applies at the next start" toast after a refused Disable.
- host tests: `--quick` pass · nro: built · switch: pending (as v0.14.590). These fixes had no review after them.

## v0.14.590 — a mod merge that did not end is not started again by itself
- A merge that was cancelled, failed, or ended Kefir Hub (out of memory) left the state "agreed, out of date", so the next visit to the Mods tab started the same merge at once. Now `merge::Refresh` reports the leftover work folder (`Status::stopped`) and the Hub waits: the row "Merged files of mods" shows `[FIX]` until A → Enable or Disable. Docs: two console shot markers for the question and the row.
- From the third review: a refused switch or Disable (the game holds a merged file) changes nothing now, the manifest included (before, the state went to "out of date" and a merge started by itself); `Run` sets its marks before it looks through the mods, so a cancel there keeps the answer and counts as stopped; a Hub folder whose manifest cannot be written is removed instead of looking like a user's mod; the stopped mark stays until the user acts. These last fixes had no review after them.
- host tests: `--quick` pass · nro: built · switch: pending (as v0.14.589, plus: close the Hub in a merge, open the Mods tab again)

## v0.14.589 — mods that change the same files work together: the Hub merges those files after one question
- Switch 1, Kefir with stacked mods. After every change of a game's mods (and when the Mods tab opens) the Hub looks through the mods that are on. When several hold the same archive it asks once; after Yes it merges the SARC archives (plain, Yaz0, zstd; nested ones too) and the resource size table (RSTB, RESTBL) 3-way against the game's own files (read from its NCAs, `prod.keys`) into the generated folder `enabled_!merged`, and merges again by itself after every later change or game update. The row "Merged files of mods" in the list switches it off (`disabled_!merged` keeps the answer) and lists every shared file. The mods are never changed. `MAX_STACKED` 31 → 30. Design: `docs/dev/MODS-DESIGN.md` §5.11.
- Known limit: mods changed from a PC (not in the Hub) and a game update are seen only when the Mods tab of the game opens; until then the game gets the old merged files.
- host tests: `--quick` pass, the three merge tests also under ASan/UBSan; the full run stops on the archive.org http fixture and 8 older doc labels, neither from this change · nro: built · switch: pending (base read from NCA, a merged archive and a stored zstd frame in a real game, the updated size table, memory from the Album, the question and the row, rename of a folder the game holds)

## v0.14.588 — Nextendo leftovers are removed on request; the browser check no longer needs its server
- The silent cleanup of 0.14.574 left files written by the Prelude app or an old Hub, and the Nextendo browser line. Now at every start the Hub looks for a Nextendo setup (marked hosts file or lines to its servers, `nextendo_*` patches, browser certificates, Semi-stock stash) and asks to remove it. Remove restores the user hosts file, `add_defaults_to_dns_hosts=1` and `blank_prodinfo_emummc=1`, then offers a restart. Nothing is removed without a yes.
- Web browser: the version check line (`bvc-hac-lp1.cdn.nintendo.net`) pointed at the dead Nextendo server. It now points at GitHub Pages, which answers 404 (= the browser may open). A hosts file over 64 KB is no longer overwritten by this line.
- host tests: quick pass, i18n contract pass; nro: built (Switch 1; Switch 2 compiles, its link waits for the mod merge work of another session); switch: pending (browser opens with the new line; box on a card with Nextendo; Remove, restart, no box again).

## v0.14.587 — several LayeredFS mods of a game on together (Kefir with patch core 0040)
- Kefirosphere patch core 0040 makes fs.mitm read the romfs of every `enabled_<name>` folder of a game next to the top `romfs`. With it (`mods::CanStack`: set:sys answers 1 for `enable_incremental_romfs_build` and `layered_mod_folders`) a mod that is only a `romfs` stays in its folder and is switched by one rename; nothing else is switched off. A mod with exefs / romfs.bin / manual_html still goes to the top, one per game, and displaces only the other mod of that kind (`mods::Displaced`). On any other loader the rules are unchanged, and mods left stacked show `[FIX]`.
- `mod_plan.hpp`: `Title::stack`, `Mod::stacks`, the top's owner prefers the empty `enabled_` folder, romfs moves first on enable and last on disable so an interrupted switch never looks like a stacked mod. Mods tab: ticking several stacking mods no longer says "Only one of these mods", the row shows "N files overlap" from `hidden_files` of `romfs_build_info.txt`; the LayeredFS badge counts stacked folders as on. One new string and one longer description, translated by hand (the translation proxy was down).
- host tests: quick pass (test_mod_plan with six mutation checks, test_mod_build_info), i18n contract pass; nro: built (ReleaseWithInstall, no errors; it is also the first build of 0.14.586; the Switch2 preset was not built); switch: pending (needs Kefir built with patches core 0038–0040: two romfs-only mods on together in one game, a third with exefs, the same file in two mods, the switch off → `[FIX]` rows, a Kefir without the patch → one mod as before).

## v0.14.586 — Kefir's low-memory mod loading: a switch and its result on the Mods tab
- Kefir Settings: "Low-memory mod loading" writes `enable_incremental_romfs_build` to system_settings.ini (Kefirosphere patch core 0039, a LayeredFS builder whose memory follows the number of mod files). Shown only when set.mitm knows the key or the ini already has it. The mod format is the same, so nothing else in the Mods tab changes.
- Mods tab: with the switch on, the row of an active LayeredFS mod says how Kefir built the mods at the game's last start (from `romfs_build_info.txt`): "low memory" + seconds, only seconds (classic builder), or "not loaded". Pure parser `mod_build_info.hpp` with a host test. Five new strings, translated by hand into the 25 languages (the translation proxy was down).
- host tests: quick pass, i18n contract pass; nro: not built; switch: pending (Kefir without patch 0039: Kefir Settings opens and the switch is hidden, this is the Hub's first set:sys query for a key the system may not know; Kefir with patch 0039: the switch appears, reboot, start a game with mods, open its Mods tab).

## v0.14.585 — Fan module follows tskin, not the SoC
- The module that runs an applied fan curve until the reboot looked up the SoC temperature in the tskin curve, so the fan was louder than set (user report). It now reads tskin from tc; a SoC at 80 C or more still forces full speed. A silent sensor keeps the last speed for 10 s (it was 100 % at once).
- Build: a rebuilt module was not copied into the romfs again; the packaging rule now depends on the file.
- host tests: quick pass, i18n contract pass; nro: built (Switch 1 and 2, the new module is inside both); switch: pending (apply a curve, leave the screen, compare the fan with the curve at the tskin shown; sleep and wake).

## v0.14.584 — NUP games: icons of Switch 1 dumps; console number on the icon; clearer mark
- Switch 1 NSP / NSZ / XCI dumps show their own icon, read from the Control NCA with the keys of /switch/prod.keys (a 7-Zip split dump keeps the default icon). Every icon of the tab has "1" or "2" in its bottom right corner. The bar of a marked row is 30% wider in every list; in NUP games and the grid menus' List layout the icon moved right, clear of the bar.
- host tests: quick pass; nro: built (both consoles), not released; switch: pending (icons of NSP dumps; the mark in List layout).

## v0.14.583 — Switch 2 NUP games: tick several games; Details on A; sort by console
- X ticks a game, Y inverts, B drops the ticks (as in Installed Games). A: launchers and Details. + : Open in file browser, Delete the ticked games. New sort "Switch 2 / Switch 1"; the sort "Fits" is now called "Enough memory". The launcher code moved to nup_games_launch.cpp.
- host tests: quick pass, i18n contract pass; nro: built (Switch 2 only; only Switch 2 code changed), not released; switch: pending (delete several ticked games).

## v0.14.582 — Game card: tick mods and saves; right/left switches mods; + opens their menu
- Mods tab: X ticks, Y inverts, right enables and left disables the ticked mods, + opens Mod Actions. Saves tab: X/Y tick users (users without a save are grey rows), + opens Save Actions: backup, restore one chosen backup to all ticked users, delete, create, increase size. The same on the Switch 2 NUP card.
- host tests: quick pass, i18n contract pass; nro: built (Switch 1 and 2), not released; switch: the user reports that backup and restore work on Switch 2. Pending: tick several mods and switch them; delete a save; NUP card, both tabs.

## v0.14.581 — Mods list: ON is bold green, OFF is plain grey
- Game Details (both consoles) and the NUP game card.
- host tests: quick pass; nro: built (Switch 1 and 2), released as 0.14.581; switch: pending. The user reports that the kaiHEN update (0.14.579) works on Switch 2.

## v0.14.580 — Switch 2: mods of the game loaders; choose where a mod goes
- The Mods tab (Game Details and the NUP game card) lists the mods of NX2 Flow, N Launcher and BreRun; Y switches them, and they can be deleted. "Install as mod" asks: kaiHEN or a loader. The mod menu has icons. The firmware download now says that files the console already has are copied, and how many.
- host tests: quick pass; nro: built (Switch 1 and 2), released as 0.14.580; switch: pending (turn a loader mod on and off and start the game through that loader; install an archive into a loader; BreRun, N Launcher, NX2 Flow are all unverified on hardware).

## v0.14.579 — Switch 2: reload kaiHEN without a console restart
- After a kaiHEN update the Hub offers Reload (also Updater → + → Reload kaiHEN), when the running kaiHEN and the one on the card have hot reload (kaihen PR #65, not in a release yet; newest is 20261201.1). The Hub closes to HOME afterwards. Release tags like `1.0.0` now count as newer than the dated ones.
- host tests: quick pass; nro: built (Switch 2, on a tree that also held another session's uncommitted mod-loader edits; Switch 1 not built); switch: pending (needs a kaiHEN with hot reload: reload after an update, + → Reload kaiHEN, Hub closes to HOME, mods and plugins work after it).

## v0.14.578 — Mods tab on Switch 2 (kaiHEN); grey LayeredFS badge when every mod is off
- Switch 2 gets the Mods tab and "Install as mod" for `/kaihen/contents/<id>`. A folder that a game loader is using is never listed or changed, also not by "Delete mods" or from the PC (MTP). Forcing a game language is off there (kaiHEN reads no config.ini). The badge is grey when no mod is on.
- host tests: quick pass; nro: built (Switch 1 and 2); switch: pending (turn a kaiHEN mod off and on, start the game; grey badge).

## v0.14.577 — LayeredFS badge only for real mods; mod strings translated
- A game folder with only `config.ini` (forced language) or `cheats/` no longer shows the LayeredFS badge. The Cheats row of the Mods tab is not indented. New mod strings translated into all languages.
- host tests: mod plan and i18n contract pass; nro: built (Switch 1); switch: mod off verified on Switch 1 (folder renamed).

## v0.14.576 — Mods tab: turn a game's mods on and off, install a mod from an archive or folder
- Game Details tabs are Content, Saves, Mods (tickets: header cell). LayeredFS and IPS mods switch by renaming only, one LayeredFS mod per game is on. Files: + → Install as mod, or the top row inside an archive. Switch 1 only. Design: `docs/dev/MODS-DESIGN.md`.
- host tests: quick pass; nro: built (Switch 1 and 2); switch: pending (`MODS-DESIGN.md` section 14).

## v0.14.575 — Release notes in Ukrainian, release history in About, fan preview uses tskin
- Hub release notes show the `#### **UKR**` part when the UI is Ukrainian (old English-only notes unchanged); About lists up to 30 releases, newest first, cached for offline. Fan curve preview reads tc skin temperature (tskin), SoC as fallback; SoC >= 80 C still forces 100%. Deploy skill writes notes in UKR + ENG.
- host tests: quick pass; nro: not built; switch: pending (About in UK/EN, fan preview temperature vs tc).

## v0.14.574 — Nextendo switched off (the network shut down)
- No Nextendo page, launch-dialog button, game badge or network request. At start the Hub removes its Nextendo files from the SD card and restores the user's hosts file. Patch files are no longer in the NRO; the daily Prelude sync is paused (takes effect on `master`). Restore: `docs/dev/NEXTENDO.md` (`KEFIR_NEXTENDO=ON`).
- host tests: quick pass (full run has older failures: EN/UK key parity, archive.org demo fixture, 8 doc labels); nro: built (Switch 1 and 2); switch: pending (emuMMC with Nextendo on: after one start and a reboot the hosts file and `nextendo_*` patches are gone).

## unreleased
- `tools/dev/dkp`: machine-wide devkitPro lock. Builds run side by side (`dkp build …`), a devkitPro/libnx update waits for them (`dkp update …`). Wired into the build skills and Kefirosphere `build.py`; lock test passed in WSL.

## v0.14.573 — Tinfoil in the App Store (Switch 1)
- A built-in store entry downloads the Tinfoil 20.0 Self Installer from tinfoil.media (SHA-256 pinned) and unpacks it to the card. A new Tinfoil release needs a new url/version/hash in `appstore::AppendBuiltinApps`.
- host tests: quick pass; doc labels: 8 unknown labels, none in software.md; nro: built; switch: pending.

## v0.14.572 — warn about a DLC made for a newer game; DLC requirement lowering now runs
- 0.14.571 never lowered anything for older DLC: it demanded the 0x18 extended header, DLC made before fw 15 carry 0x10. Fixed.
- Installing a DLC whose required game version is above the installed one now shows a warning ("It may not work until you install the game update").
- Confirmed on hardware: Zelda v0 starts without the update question once its DLC are removed.
- host tests: quick pass, i18n contract pass; nro: built; switch: verified by the owner (no update question, the game starts).

## v0.14.571 — reset required version also lowers what installed DLC demand
- A DLC whose meta asks for a newer game than installed keeps the system offering the update (Zelda v0 + two DLC: version lists all 0, `nsCheckApplicationLaunchVersion` still 0x15A10). The reset (by hand and after every install) now lowers `required_application_version` of installed DLC to the installed game version. Such DLC may not work on the older game.
- nro: built; switch: pending.

## v0.14.570 — reset required version: ns list first, diagnostics
- The 0.14.569 reset did not stop the HOME prompt: ns cmd 35 answered 0xF2BC (2188-0121, avm). It now runs before our own avm import (the import gets timestamp + 1) and is tried with both ids. The log shows the system's own verdict (`nsCheckApplicationLaunchVersion`) and versions before and after.
- nro: built; switch: pending.

## v0.14.569 — the installed version counts as the newest: no "A new update is available" at launch
`title::ResetRequiredVersion` repeats DBI's "Reset required version" (avm version list, launch/required version, ns UpdateVersionList + PushLaunchVersion + UpgradeLaunchRequiredVersion). It runs after every install (base, update or DLC; every transport, both yati paths) and by hand in Games → Options → "Reset required version" for the selected games (one, several or all). The ns IPC layouts come from DBI's code; the log line `[launch version] reset` shows the result of each call.
Verification: host tests: i18n contract pass; nro: built; switch: pending (launch a game that showed the prompt; online, Nintendo's list can bring it back).

## v0.14.568 — an archive dropped over MTP or FTP installs again
`InstallArchiveFromStream` (v0.14.556) created the inbox copy empty and opened it with `FsOpenMode_Write` only, so the first write past the end failed and every zip, 7z or rar dropped on Install ended with an error. The file now opens with `FsOpenMode_Append` too.
host tests: not run (libnx-only line) | nro: not built | switch: pending (drop a .zip with a .kefir manifest on the MTP Install storage and over FTP: it unpacks, then asks to delete the copy)

## v0.14.567 — Switch 2 freeze hunt: a freeze leaves a trace; state no longer outlives the Hub
Cause of the console freezes on Switch 2 (idle in the menu, at launch or exit, after sleep or HOME) is NOT proven: the card had 152 complete shutdowns in errors.txt and two logs that ended cleanly. The idle saver's backlight calls are not the cause (owner: it froze before the saver existed, v0.14.536). Evidence for the next one: `[START] v…` in errors.txt at every start (a START with no `[SHUTDOWN] end userAppExit` after it is a dead session); a log.txt that never reached "closing log" is kept as `log.unclean.txt` (the marker is now written by `log_file_exit`); the main-thread watchdog writes its stage to errors.txt at 5 s and 30 s also without a job. Suspects removed (the stock hbmenu does none of them): `userAppExit` clears auto-sleep-disabled and media playback state (libounce resets only CPU boost and focus mode; the 60 s file-activity hold could outlive the Hub, the class of the CPU boost hang of v0.14.481); a normal second no longer writes "[frame]" to log.txt (it was an SD write + commit every second in idle; now abnormal seconds and one line per 30 s). Fixed on the way: a sleep or HOME gap no longer counts as idle time (the saver started in the frame of the wake); a saver active at exit is stopped.
host tests: pass (quick) | nro: built (Switch 1, Switch 2; the tree also held another session's uncommitted yati edits) | switch: pending (Switch 2: use as before; after a freeze start the Hub once and send /config/kefir/errors.txt, log.unclean.txt, log.prev.txt and /kaihen/nro-cleanup.txt)

## v0.14.566 — the space check of a game reads the real unpacked sizes
Before a game starts, its files that were only listed (deferred analysis: network sources and big USB queues) are analysed now, so the free-space check uses the unpacked size, not the 1.6x guess. If the analysis fails the guess stays and the install reports the error.
Verification: host tests: pass (quick; the change is in the DBI menu, not covered); nro: not built; switch: pending.

## v0.14.565 — a game installs whole: base, update, DLC; skipped when it does not fit
The DBI queue (USB and files) goes game by game: base, then its update, then its DLC. Before a game starts, the unpacked size of all its files still to install is checked against the free space (reserve and install location included); if it does not fit, none of that game starts and the queue goes on with the next game. Files with an unknown size (analysis deferred) use the existing 1.6x estimate.
Verification: host tests: pass (quick); nro: not built; switch: pending.

## v0.14.564 — Kazakh UI in Latin script (Qazaqşa), PR #1 by patriotslushaet
- `kk.json` is now in the Kazakh Latin alphabet (glyphs exist in the Switch standard font). 307 newer strings were transliterated from Cyrillic by a fixed table; a native speaker should review them.
- host tests: i18n contract pass | nro: not built | switch: pending (Kazakh language renders without missing glyphs)

## v0.14.563 — PC Install question waits for 7 s without input
"A PC install app is waiting. Open PC Install (USB)?" (plug-in probe and the MTP marker) no longer opens while the user presses buttons or touches the screen: it waits until 7 s without input (`idle_saver::SecondsSinceInput`). The marker is kept and asked again later.
Verification: host tests: not run; nro: not built; switch: pending.

## v0.14.562 — translations of the "updates and DLC without a base game" question
- The three new strings of v0.14.561 are translated into the 24 other languages (by hand, the translator proxy was down).
- host tests: i18n deployment contract pass | nro: built | switch: pending

## v0.14.561 — base games first; updates and DLC without a base are asked about once
- A queue install (PC Install / DBI Backend, files from a drive) installs base games first. An update or DLC whose base game is not installed waits for the end of the queue; then one question lists them all: install anyway (usually not needed) or skip. Answer yes = no "delete?" question afterwards. MTP, FTP and web keep the check after the batch (`orphan_content`), now also for already-installed titles (v0.14.560).
- host tests: quick pass (no new logic in a testable header) | nro: not built | switch: pending (DBI queue with updates, DLC and bases in any order; and an update with no base: one question at the end)

## v0.14.560 — "installed without the base game" also for skipped updates and DLC
- An update or DLC that was already installed was skipped by yati (`skip` branch) without telling `orphan_content`, so no "Delete?" question came when its base game was missing. Both skip branches now note the title.
- host tests: not run (yati, no pure logic) | nro: not built | switch: pending (install an update or DLC that is already on the console, base game absent: the question appears)

## v0.14.559 — PC install marker works on the MTP Install drive
- A PC install app writes `kefir-hub.pc-install` over MTP; the Install drive refused any file at its root, so the create failed before the Hub saw it and "A PC install app is waiting" never came. The marker is now accepted and discarded (`ClassifyInstallDrop`). The ask logs each reason it stays silent ("[USB] PC install marker ...").
- host tests: pass (test_mtp_games_path) | nro: not built | switch: pending (DBI Backend: Start server with MTP running, marker on the Install drive and on the microSD; the question appears. If not, read `[USB] PC install marker` in the log)

## v0.14.558 — icons in Updater → Apps
- Each app row shows the icon of its `.nro` on the card; a folder sync row shows the folder icon. No row is an archive today, so no archive icon.
- host tests: quick | nro: built (Switch, Switch 2) | switch: pending (icons in Updater → Apps)

## v0.14.557 — any archive unpacks from /_install and from the install drive
- Install drive / FTP install take `.zip .7z .rar .tar(.gz/.xz/.bz2)`: a tar unpacks while it streams, the rest is copied to `/_install/`, unpacked, then asks to delete. Manifest (`.kefir/`) is used, else the root.
- Archives in `/_install/` unpack without a question (after an MTP copy and at start), then ask to delete.
- host tests: C++ pass; fails: EN/UK key parity, http fixture (not touched) | nro: built (Switch, Switch 2) | switch: pending

## v0.14.556 — microSD bundles stream into the install drive
- A `*.kefir-sd.tar` dropped over MTP (Install drive) or FTP unpacks while it streams, like an NSP. Same rules as DBI USB. A `*.kefir-sd.zip` is copied to `/_install/` first, then installed from there.
- host tests: pass | nro: built | switch: pending (drop a bundle on the Install drive and check the microSD files and saves)

## v0.14.555 — restore to several accounts at once
- Restore Options > TO ACCOUNT has check boxes: tick one or more users, or keep Same as backup.
- host tests: pass except 2 old failures | nro: built (Switch, Switch 2) | switch: pending

## v0.14.554 — account choice strings in all languages
- The five From account / To account strings are translated in every language.
- host tests: i18n contract pass | nro: built (Switch, Switch 2) | switch: pending

## v0.14.553 — Restore Options: From account and To account
- Restore Options has two rows instead of the account boxes. A backup of user B can go to user A. Backup Options is unchanged.
- host tests: pass except 2 old failures | nro: built (Switch, Switch 2) | switch: pending

## v0.14.552 — save backup moves the deep folders back before it closes the save
No commit and an explicit move back; restore also recreates an emptied parent folder.
host tests: 2 old failures only | nro: built (Switch, Switch 2) | switch: pending

## v0.14.551 — save backup skips too long paths; Switch 2 header shows kaiHEN
A save with a folder tree deeper than 768 characters failed with 0x202; the backup now holds all of it (deep folders in /.khub_long with map.json, source save not committed) and restore puts them back. Header: kaiHEN build instead of "AMS 0.0.0".
host tests: 2 old failures only | nro: built (Switch, Switch 2) | switch: pending (SmileBASIC 4 backup and restore, header)

## v0.14.550 — a mod can add its own folder sync
A JSON file in /config/kefir/folder_sync.d/ (one entry or an array) is moved into the list when the Apps tab loads.
host tests: 2 old failures only | nro: built (Switch, Switch 2) | switch: pending

## v0.14.549 — Updater Apps: + is the menu of the selected row; "Add folder sync" is the top row
+ showed list-wide folder actions on any row. Now: Update; folder rows also Rename and Delete (files stay).
host tests: 2 old failures only | nro: built (Switch, Switch 2) | switch: pending

## v0.14.548 — Folder sync asks for a name; File Browser labels kaihen folders and its Title ID folders
Name shown in the Updater (repository name offered, also for a subfolder link); + > Rename folder sync. Notes for /kaihen, contents, layeredfs; game names in /kaihen/contents (list layout).
host tests: 2 old failures only | nro: built (Switch, Switch 2) | switch: pending

## v0.14.547 — Links can be sent from a phone / PC; folder sync browses for the card folder
Add folder sync and Add fork link opened only the console keyboard; now the keyboard / phone-PC choice. The card folder: browse (picker) or type.
host tests: 2 old failures only | nro: built (Switch, Switch 2) | switch: pending

## v0.14.546 — File Browser: "Create folder with Title ID"
+ > Advanced (and folder picker): choose a game, a folder named with its Title ID is made. Switch 1 asks installed or all (ticket) games, installed first; Switch 2 lists installed.
host tests: title_folder pass (2 old failures: EN/UK parity, archive.org fixture) | nro: built (Switch, Switch 2) | switch: pending

## unreleased
docs: v0.14.545 Themes screenshot (en, uk), coverage rows, README.

## v0.14.545 — Switch 2: the Updater tile is back (kaiHEN builds + Apps); MTP says "Nintendo Switch 2"; Themes → Uninstall theme
Switch 2 Updater: tab kaiHEN (official, SeanHeuc, Ben216k, own GitHub links; A installs the newest release of the chosen build; the start offer follows the build on the card, `/config/kefir/kaihen_repo.txt`) and the Apps tab with Update all and folder syncs. A zip without `kaihen/bin/hen/main` is an error, not "updated". On Switch 2 the Apps tab finds hand-installed apps (as the App Store does), and RetroArch, DBI and the GitHub apps never take their Switch 1 releases. Switch 1: Themes has Uninstall theme (removes `romfs/lyt` of 1000/1013/1007, offers a restart).
host tests: pass except EN/UK parity (3 old keys) and the archive.org fixture, both as before | nro: built (Switch 1 and Switch 2) | switch: pending (Switch 2: install a fork and go back; add a link; no repeated start offer after a fork install; an app copied by hand is recognised; Update all; folder sync; MTP name on the PC. Switch 1: install a theme, Uninstall theme, restart).

## v0.14.544 — background check of apps and folders: Settings → Auto-update → "Apps and folders" (Off / Silent / Ask)
At the start, once the console is online, the Hub looks at every Updater app and folder sync. Silent updates them without a question (progress box, then "updated"); Ask lists them: Later (again next start), Skip this update (`/config/kefir/apps_skip.txt`, until a newer version), Update. Default Off; the Hub (own "When to install") and a DBI without a chosen language are never included. A hidden `AppsTab` does the check; pure skip logic is in `kefir_apps_state.hpp`.
host tests: pass (--quick) | nro: built | switch: pending (set Ask, an old app or a changed folder → box; Skip → silent next start; Silent → updates).

## v0.14.543 — Updater → Apps: folder sync (a GitHub folder kept on the card, shown as an app row)
Options on the Apps tab: "Add folder sync" (a link like github.com/user/repo/tree/main/dir, then the folder on the card) and "Remove folder sync". The check is one commits request per folder; A/Y copies only new or changed files (blob sha manifest in `/config/kefir/folder_sync/`, files pinned to the commit) and removes only files an earlier sync wrote. List: `/config/kefir/folder_sync.json` (same keys as the PC config: name, repo, branch, remote_dir, local_dir). Pure logic: `folder_sync.hpp`. Not yet: the background check / auto-update / ask for all apps (next delivery).
host tests: pass (test_folder_sync, --quick) | nro: built | switch: pending (add the Wind Waker link, UPDATE → A, files in the folder; edit a file upstream → UPDATE again).

## v0.14.542 — /_install/: after the install the Hub asks to delete the bundle; a kept one is not installed again
Before, a bundle in `/_install/` was deleted silently after it was written. Now "Delete the installed file?" (Keep / Delete, B keeps) comes after the install box, also after a failure for the bundles written before it. Keep appends "name<TAB>size" to `/config/kefir/inbox_kept.txt`; the start offer skips those (a new file with the same name and another size is offered). Pure check: `sd_inbox::IsKept`; 1 new key in 26 languages.
host tests: pass (test_sd_inbox_plan; full run, the EN/UK parity and archive.org fixture failures exist on dev too) | nro: built | switch: pending (bundle in /_install/: Keep, restart → no offer; Delete → file gone).

## v0.14.541 — progress boxes no longer turn on the CPU boost; the UI keeps running during /_install/ bundles, copies and extracts
The /_install/ bundle install froze the Hub for 30–40 s at a time (B, HOME, screen off dead; the watchdog: main thread in `draw: end frame` = nvgEndFrame, 2026-12-06). Its ProgressBox took FastLoad (GPU 76.8 MHz) by default, like every box. ProgressBox now defaults to no boost and releases only the reference it took; yati installs (InstallInternal / InstallInternalStream) and game compression take the boost themselves when "Boost CPU during transfer" is on. `DropBoostForMove` is gone (moves no longer get a boost to drop).
host tests: pass (full run; the EN/UK parity and archive.org fixture failures exist on dev too) | nro: built | switch: pending (bundle in /_install/ at start: progress moves, B and the menu respond; an NSZ install still fast).

## v0.14.540 — "What's new" in an update dialog opens from the cache when it is reopened
The release list is read from `/switch/sphaira/cache` when it already holds the offered version; GitHub is asked only the first time or after X (Refresh notes).
host tests: not run (UI only), nro: built, switch: pending (open What's new, back, open again: no loading)

## v0.14.539 — fix the Switch 2 build
`kaihen_update.cpp`: the async curl call lacked `curl::StopToken{}`, so the Switch 2 build failed (since 0.14.533).
host tests: pass (--quick), nro: built (Switch 1 and Switch 2), switch: pending

## v0.14.538 — translations for the idle screensaver and the last releases
Filled the missing keys in all 24 languages (i18n contract passes).
host tests: pass (i18n contract), nro: built, switch: pending

## v0.14.537 — idle screensaver is on by default after 3 min
Default of Settings > Screen off > Idle screensaver is now 3 min (new step "3 min" there and in Inactivity timeout).
host tests: pass (--quick), nro: built, switch: pending

## v0.14.536 — idle screensaver on the plain Hub
Settings > Screen off > Idle screensaver (off / 30 s … 10 min): with nothing running and no input the Hub shows the drifting clock, the date and the battery (same page, brightness and wake rules as the install saver; it does not keep the console awake). Any button wakes it.
host tests: pass (--quick), nro: built, switch: pending (set a timeout, wait, press a button; check on OLED).

## v0.14.535 — Extract asks about files that are there without stopping; no CPU boost while extracting
At the first file that is already there Extract asks Replace all / Replace older files only / Keep the files that are there and goes on writing the new files meanwhile; the files that were there are written after the answer, in a second pass (a 1.9 GB `.kefir-sd.tar` was written silently over an MTP copy of the same game, 2026-12-05). A `.kefir-sd.tar` extracted in the browser skips Nintendo/emuMMC/bootloader and keeps a save that is there. The extract boxes (zip/7z/rar too) no longer turn on FastLoad (it clocks the GPU to 76.8 MHz); this is a suspected cause, not proven: in that freeze the main thread stood 30 s+ in draw while the worker kept writing (718 MB, 465 files). The watchdog now splits draw into acquire image / end frame / present, so a repeat names the call. B on the question counts as Keep (it closed the list without an answer and the worker would have waited). The five new keys are in all 26 languages.
host tests: pass (full run; two failures exist on dev too: EN/UK key parity 4497 vs 4500, http archive.org fixture); nro: built (rebased on 0.14.534); switch: pending (same tar, Extract to root over /switch/wwhd).

## v0.14.534 — archives and microSD bundles copied over MTP: bundles install at once, archives are offered for extraction
When an MTP copy to the microSD drive ends, a `*.kefir-sd.tar` / `.kefir-sd.zip` is installed with a progress box (`sd_bundle::ReceiveLocal`; zip = the tar's layout, `.kefir/rules` for its archives); one in `/_install/` is deleted after it is written, a failed one stays with the error. One other archive: "Extract the archive copied over MTP?" and then the Extract choices (contents, replace or keep, here, own folder, root, folder picked in the file browser); several: a list. At start the Hub asks to install the bundles waiting in `/_install/`. Pure rules: `sd_inbox_plan.hpp`; UI: `ui/menus/sd_inbox.cpp`; 8 new keys in 26 languages.
host tests: pass (--quick; test_sd_inbox_plan, test_sd_bundle_rules), nro: built, switch: pending (copy an archive and the WW HD SwitchWakerHD UA bundle over MTP; start with a bundle in `/_install/`).

## v0.14.533 — Switch 2: the Hub checks for a new kaiHEN at start and puts it on the card
When `sdmc:/kaihen/bin/hen/main` exists, the start (and a network that comes back) compares `sdmc:/kaihen/system.json` with the newest `ouncebrew/kaihen` release. A newer one opens "A new kaiHEN is available" with Later / Skip this update (`/config/kefir/kaihen_skip.txt`) / Update, and "What's new" shows the notes of every release in between (the `**Warning:**` boilerplate is cut). Update downloads the zip, checks the SHA-256 from the release text, and writes its `sdcard/` folder to the card (hbmenu goes to `/switch/hbmenu.nro` when the Hub is hbmenu; `bootstrap.bin` is not written). kaiHEN does not say how it was started, so the text tells users of an exploit tool that copies kaiHEN itself to update the tool.
host tests: pass (test_kaihen_update; see the unit run) | nro: not built (Switch 2 code never compiled) | switch: pending — Switch 2 under kaiHEN: the offer, What's new, Update over a running kaiHEN (can the loaded `.so` files be overwritten?), restart.

## v0.14.532 — microSD inbox: bundles in `/_install/` open in the install queue at start
When the Hub starts, `*.kefir-sd.tar` and `*.kefir-sd.zip` files in `sdmc:/_install/` are queued by name in the DBI install queue (Install starts them). Each is written with the USB path's rules (`sd_bundle::ReceiveLocal`: tar = `Receive`; zip = the same layout, `.kefir/rules` for its archives); a written bundle is deleted, a failed one stays and the queue shows the error. No new UI strings.
host tests: pass (--quick; test_sd_bundle_rules: zip name, inbox order), nro: built (ReleaseWithInstall), switch: pending (WW HD SwitchWakerHD UA bundle in /_install/).

## v0.14.531 — USB drives that send a 36-byte INQUIRY now mount
New `sphaira/cmake/patch_libusbhsfs.cmake`: the standard SCSI INQUIRY asks for 36 bytes (the SCSI minimum), not 44; drives that send 36 and STALL no longer fail to mount. Serial still comes from VPD page 0x80.
host tests: pass except the existing EN/UK key-parity check (4478 vs 4481, not from this change); patch applied + idempotent on the d0a973e source; nro: not built; switch: pending (a drive that did not mount before).

## v0.14.530 — the four Extract keys of v0.14.524/528 translated into all languages
"Extract to folders named after the archives", "Extraction cancelled.", its delete question and the Extract-to-folder hint were only in en/uk; the other 24 languages now have them (the deploy i18n contract failed without them).
host tests: not run (i18n only; tests/test_i18n_deployment_contract.py: pass), nro: built at deploy, switch: pending.

## v0.14.529 — Switch 1 dumps open NX2 BreRun's library (LayeredFS), not Compatibility mode
`--switch1-menu` starts BreRun's r129 Compatibility loader, which did not run the games; BreRun has no argument that starts a Switch 1 game through LayeredFS, so the Hub now starts BreRun with no argument (its library) and the item is "NX2 BreRun: game library" (26 languages).
host tests: pass, nro: built (Switch 2), switch: pending (library opens, A on the card starts the game via LayeredFS).

## v0.14.528 — cancelled unzip says "cancelled" and offers to delete what it wrote; saver and box show the same time left
Cancel during Extract no longer shows "Extract failed!" with an error code: it says "Extraction cancelled." and, when the interrupted archive added files, asks to delete them (new top-level entries of the destination, or the whole new folder; files added inside a folder that was already there stay). The saver computed the time left from the whole-run average, the box from the recent speed (the plot's average when the plot is on), so during a slowing unzip the saver showed less time. One `eta_speed` in progress_box_draw.cpp now feeds both. plan.md: Phase MI (install an unpacked archive as a mod) added.
host tests: pass (--quick), nro: built, switch: pending (unzip a big archive, press SELECT for the screensaver: same time left as the box; B then Yes: "Розпакування перервано. Видалити вже розпаковані файли?", Delete removes them, Keep leaves them).

## v0.14.527 — finish HTTP and FTP recovery after socket buffer exhaustion
HTTP retries the loopback check until GET /status returns 200. FTP backs off when a data socket cannot open under resource pressure. Fixed the libnx BSD symbol linkage.
host tests: pass (--quick and simulated HTTP/FTP faults), nro: built (ReleaseWithInstall, Switch 1), switch: pending. Start Hub after an NRO that leaks BSD sockets. Check log.txt for one warning per service and outage. Check that FTP stays closed during persistent exhaustion, services recover as sockets become available, and Hub exits without crashing.

## v0.14.526 — recover network listeners after socket buffer exhaustion
nxlink, FTP, HTTP and mDNS log the first failure and retry at intervals. FTP reserves a spare socket before opening the port and closes its listener on socket resource errors. Shutdown frees the transfer buffer only when its full range is writable and no longer borrowed.
host tests: pass (--quick), nro: link failed on Switch 1 (libnx BSD symbols), switch: pending. Start Hub after an NRO that leaves BSD sockets open. Check log.txt for one warning per service and outage. Check that FTP refuses unavailable connections without repeatedly accepting and resetting them, that FTP, HTTP and mDNS recover when sockets are available, and that Hub exits without crashing.

## v0.14.525 — the console does not sleep while MTP, FTP or HTTP moves files
Report: the console fell asleep during a copy. ProgressBox jobs (file browser copy/extract/delete, installs) already held auto sleep off; FTP, MTP without its box and the background web server did not. Each data chunk or file command now stamps NoteFileActivity(); the main loop keeps auto sleep and screen dimming off until 60 s after the last stamp, whatever the system sleep setting ("[power] file activity ..." in the log).
host tests: pass (--quick), nro: not built, switch: pending (FTP, MTP and browser upload/download longer than the sleep timeout, Hub in front: no sleep; ~1 min after the end the normal sleep comes back). With the Hub in the background (HOME) the hold likely does not apply: not checked.

## v0.14.524 — web server no longer freezes the Hub (and HOME) after a wake; Extract to <archive name>/
Owner repro on 0.14.523 (FAT32, file emuMMC, web background on): Extract hung at ~4 %, HOME and B dead. The watchdog logged the main thread standing still >30 s in "poll" 21 s after a 6 s suspend; the extract worker and log thread ran on. The background web server's once-a-second check (TickShareNetwork) and its restart called nifmGetCurrentIpAddress on the main thread, the nifm stall 0.14.521 saw after a wake; they now read the status poller's copy (net::CurrentIpCached). The watchdog names the web tick as its own stage. Extract menu: "Розпакувати" instead of "Витягти", new entry "Extract to <archive name>/" (each archive into a folder with its name).
host tests: see commit, nro: built, switch: pending (web server on, sleep/wake or HOME and back, then Extract archive.zip: no freeze, HOME works; errors.txt has no "[watch] ... during a job"; new entry makes /<folder>/archive/...).

## v0.14.523 — big unzip and folder delete no longer freeze the Hub
Report (0.14.512, Switch 1): a 2.7 GB TOTK mod zip with 37k files froze the console during Extract, and deleting the old pack too. Cancel now keeps the box up ("Cancellation requested.") until the worker returns, so the UI thread never waits on it; a folder on the SD card is deleted file by file with a count instead of one DeleteDirectoryRecursively call; Extract of a .zip goes through libarchive (reads front to back, shows each file) instead of minizip, which by estimate re-read 512 KiB twice per entry (host bsdtar reads this archive fully: 37 536 entries, 2 728 564 281 bytes). A detached box (MTP, installs) is also reclaimed only after its worker returns. The main-thread watchdog (was Switch 2 only) runs on Switch 1 too and, while a job runs, writes stalls of 1/5/30 s to errors.txt.
host tests: pass (--quick), nro: built, switch: pending (Extract D:\Downloads\archive.zip in the file browser: names and bar move, B cancels within seconds, HOME works; delete the extracted folder: count moves, B works; errors.txt has no "[watch] ... during a job" lines). Freeze not reproduced on hardware; root cause of the reporter's unzip freeze is not proven.

## v0.14.522 — Hub exit no longer crashes when bsdsocket still holds the socket buffer
Crash 2026-12-04 (0.14.516, Switch 1): Data Abort in free() <- tmemClose <- socketExit on Hub exit; bsdsocket fatal 2162-0002 1 s later. sotn.nro (tile editor, port 8080) had left its bsd client and 3 threads in the shared hbloader process, so the Hub ran 2.5 h with ENOBUFS (FTP reset every connection), and at exit bsdsocket had not released the 64 MiB buffer before libnx freed it. tmemClose is now wrapped: it waits up to 1 s for the pages to return to RW, else leaks the block.
host tests: pass (--quick; full run.sh fails only on the archive.org http fixture and 6 doc labels), nro: built (Switch 1 + Switch 2), switch: pending (run sotn with the editor, back to Hub, exit Hub: no crash; errors.txt may show "still held by the server").

## v0.14.521 — Hub screen no longer freezes when nifm stops answering
0.14.508 froze for 8 h after a wake (2026-12-04): nifm answered once in 3-60 min and the status header asked it every second from the UI thread. A background thread now polls nifm (IP, Wi-Fi, SSID); the header and IsConnectedCached read its copy.
host tests: pass, nro: not built, switch: pending (sleep/wake with Hub open: header updates, menu responds).

## v0.14.520 — "NSZ will not install" warnings in Applet Mode are back (revert of v0.14.516)
Console log on 0.14.519: all 11 NSZ need a 128 MiB zstd window; Applet Mode has ~82 MB in use and cannot allocate it, even after a fresh start. Restored the MTP notify, the USB waiting card, the pre-install OptionBox, 5 i18n keys, tests and 12 docs pages.
host tests: pass, nro: built, switch: pending (warnings show in Applet Mode).

## v0.14.519 — USB transfer buffer freed; NSZ out-of-memory logs window and heap
usb::Base leaked its 16 MiB aligned buffer on every USB session (unique_ptr<u8*> freed only the pointer). An NSZ zstd allocation failure now logs the frame window, free heap and applet mode (DBI Backend NSZ failed with "not enough memory" on 0.14.515).
host tests: pass, nro: built, switch: pending (NSZ through DBI Backend in Applet Mode).

## v0.14.518 — Switch 2 NUP tab lists Switch 1 dumps (NSP/NSZ/XCI) and opens NX2 BreRun's Switch 1 menu
Switch 1 dumps (.nsp/.nsz/.xci, 7-Zip .001; later parts and *.update.nsp hidden, size sums parts) get a "Switch 1" pill; A offers only "NX2 BreRun: Switch 1 games menu" (--switch1-menu); no Details/mods for them.
host tests: pass, nro: built (Switch 2), switch: pending (Switch 1 rows, BreRun menu opens).

## v0.14.517 — Switch 2 NUP Details: mods and saves of every launcher, donor on two lines, Mods tab
Mods come from every launcher's folder of the game (BreRun nup-<id>, N Launcher /switch/n-launcher/<id>, NX2 Flow /nx2-flow/<id>): mods/ and modsets/<name>; new Mods tab with launcher, path and size. Saves tab lists each launcher's save/ and saves/<slot>/ plus the donor's own console saves, sorted by program. Donor name and fit/RM-SR on two lines; long values scroll; 1 new string in all languages.
host tests: pass (quick) | nro: built (Switch 2) | switch: pending

## v0.14.516 — no "NSZ will not install" warnings in Applet Mode
NSZ/XCZ install in Applet Mode since v0.14.501 (verified on Switch 1 by the user). Removed the MTP connect notification, the USB waiting-screen warning card (and WaitingWarningY with its test cases) and the network/USB pre-install box (Cancel / Skip them / Try anyway); 5 strings removed from all languages; docs EN+UK no longer say NSZ fails in Applet Mode.
host tests: pass (quick + i18n contract) | nro: built (Switch 1 + Switch 2) | switch: NSZ in Applet Mode verified; the removed warnings not checked

## v0.14.515 — install header: destination drive in yellow, no alternating line
Install screen: the destination drive in the header is yellow (label and free / total), the free value follows the polled data, no more free/written alternation; row 3 is one cell "Written: X / size". Docs EN+UK updated. host tests: quick pass (full run fails on the earlier EN/UK i18n key parity, 4472 vs 4475), nro: built, switch: pending.

## v0.14.514 — screensaver of a batch shows the whole batch
Screensaver over a progress box with a batch (save backup / restore, downloads) draws the overall bar and "done / total" in the status, not the bar of the current file; ETA hidden (it was the file's). host tests: pass, nro: built, switch: pending.

## v0.14.513 — Switch 2 NUP Details is a full-screen card like Game Details
Details (Y, START, Start with) opens a Game Details card instead of a side panel: cover with pills, publisher, stats in two columns, Content tab lists each package of the .nup, Saves tab lists the launcher save folders. nup_preview reads the package list and publisher.
host tests: pass (NUP tests, native g++; tests/run.sh not run) | nro: built (Switch2) | switch: pending (open Details on a NUP with update/DLC and with BreRun saves)

## v0.14.512 — DBI page: no Russian DBI download; the translations list refreshes itself
"Russian latest DBI" and the manual "Download/Update DBI translations list" items are gone (7 strings removed from all languages). Opening the DBI page fetches package.ini in the background; a changed, non-empty list replaces the saved one and the page rebuilds, a failed fetch keeps the saved list.
host tests: pass (quick + i18n contract) | nro: built (Switch 1 + Switch 2) | switch: pending (open DBI page online and offline, list appears without a manual step)

## v0.14.511 — NAND and contents folders over FTP and MTP (Fire 1.1.2)
FTP option Show NAND and contents (bis_user, bis_system, content_*); MTP option Show contents folders; MTP NAND saves drives now on Switch 2 too. All default Off.
i18n: the 8 new Fire-port strings in all 26 languages. host tests: pass (old EN/UK parity + archive.org fixture still fail); nro: built (Switch 1 + Switch 2); switch: pending.

## v0.14.510 — Switch 2 Joy-Con mouse (Fire 1.1.2)
A Joy-Con 2 laid on a table moves a cursor; its ZL/ZR taps at the cursor. New module joycon_mouse (no App state); no-op on Switch 1.
host tests: pass (except the old EN/UK parity and archive.org fixture checks); nro: built (Switch 1 + Switch 2); switch: pending.

## v0.14.509 — browser check line needs no console restart
After the Hub writes the `bvc-hac-lp1.cdn.nintendo.net` line, it calls sfdnsres 65000 (Atmosphère `AtmosphereReloadHostsFile`), so dns_mitm reads the new hosts at once. Only a failed reload asks for a restart. Log: `[nextendo] <file>: browser check line written, dns_mitm reload 0x…`.
host tests: not run | nro: built | switch: verified 23.0.1 (empty default.txt → line written, reload 0x0)

## v0.14.508 — build fix: ProgressBox cancel events
v0.14.505 (USB export) called `ProgressBox::AddCancelEvent`/`RemoveCancelEvent`, which the fork did not have, so ReleaseWithInstall did not compile. Restored from upstream fd67da05: `RequestExit` also signals the registered events, so B stops a USB write blocked with no timeout.
host tests: not run | nro: built (ReleaseWithInstall) | switch: pending

## v0.14.507 — Switch 2 NUP tab: game pills (Base / DLC / Update / LayeredFS, RM / SR), A opens Start with, game details
Pills as on installed games, from the .nup package table (nup_preview: base, newest update, DLC count; an update-only .nup marks its base) and BreRun mod sets (`nup-<tid>/modsets`); RM over SR as pills. List rows are taller with a bigger icon, the size is its own last column. A opens Start with (+ Details), Y / START → Details show id, version, content, memory, donor fit, path, size, mods, save folder and size, last start. "Default launcher" option removed. New nup_badges.hpp + test.
host tests: pass (nup tests, native g++; tests/run.sh not run: WSL busy) | nro: not built (Switch 2 syntax check of nup_games*.cpp: pass) | switch: pending (pills on all layouts, list row on long names, Details, mods of a BreRun game)

## v0.14.506 — Switch 2 NUP hashing goes on from the file where it stopped
The hasher keeps the finished files of a part in `/config/kefir/nup/<ID>_v<ver>.txt.part` (saved every 10 s and on a stop). After the Hub is closed or the card is taken out, the next run reuses them and hashes only the rest, not the whole part again.
host tests: pass (quick) | nro: not built | switch: pending

## unreleased — docs drafts for the Fire 1.1.2 port (v0.14.500-505)
Drafts on games, saves, Ownfoil and MTP pages (EN+UK): USB export to a PC, Switch 2 game actions, Switch 2 auto backup off, Installed tag and queue refusal, failed file as a notification.

## v0.14.505 — USB export to a PC with tools/usb/usb_export.py, --library skips titles the PC has; Switch 2 USB registration (from Fire 1.1.2)
New dump location "USB export to PC (usb_export.py)": the console announces each file with its size, the PC script writes it as .temp and renames it when complete; with `--library DIR` the script answers "skip" for a title id and version (or newer) it already has. MTP is turned off during the export. Switch 2: usb:ds interface and endpoints are registered by hand (command 6 for config data), which PC install over USB and the export need there. Script, tests and README in tools/usb/.
host tests: not run (tools/usb tests: 11 pass) | nro: not built | switch: pending (export a game to a PC on Switch 1 and 2, --library skip, PC install over USB on Switch 2)

## v0.14.504 — MTP/FTP/Web install: a failed file no longer stops the batch with a dialog (from Fire 1.1.2)
A failed file shows a notification with its name and goes to the session log with its error code; the next file installs without a press of A.
host tests: not run | nro: not built | switch: pending (MTP batch with one broken file)

## v0.14.503 — Ownfoil: "Installed" tag on catalog cards, no duplicate installs in the queue (from Fire 1.1.2)
Catalog cards (grid, detail and banner views) show an "Installed" tag for a base game or add-on the console holds; All and Search now run the plain console scan too. The install queue takes an optional key (Ownfoil uses the file urls); the same content already waiting or running is refused with "Already in the install queue".
host tests: not run | nro: not built | switch: pending (tags in each view and category, queue the same game twice)

## v0.14.502 — WebDAV folders found by PROPFIND; Switch 2 content attributes (from Fire 1.1.2)
WebDAV stat asks PROPFIND Depth 0 first: a folder without a trailing slash is no longer taken for a file (HEAD answered 200), 404 gives "not found" and 401/403 "no access"; other answers still fall back to HEAD. Ownfoil's control lookup and the ticket cleanup pass the content's own attributes, which Switch 2 fs needs (it rejects the All mask).
host tests: not run | nro: not built | switch: pending (WebDAV browse into folders, Ownfoil installed list on Switch 2)

## v0.14.501 — NSZ/XCZ install: last zstd output no longer lost, less memory in applet mode, no lost-wakeup hang (from Fire 1.1.2)
The decompressor now drains output zstd still holds after the input ends (the end of the last block could be dropped: hash mismatch or short NCA), fails on a block that ends inside a frame and resets per block. Applet mode uses 2 ring slots and 1 MiB buffers, and the zstd context is made only for NCZ (it reserved ~40 MiB up front). Pipeline waits time out after 100 ms and threads wake their peers on exit; a tiny NCZ with no block header near the end keeps its last bytes.
host tests: not run | nro: not built | switch: pending (NSZ and XCZ install as app and as applet, MTP NSZ install)

## v0.14.500 — Switch 2: game delete, archive, move and save create/extend shown; save auto backup can be turned on
Games and game details on Switch 2 now offer Delete, Archive, Move to SD/NAND (game and components), mods folder, Create save, Create save slot and Increase save size (Fire 1.1.2 runs delete, archive and save create there). Still hidden there: edit, send to another console, repack, compress, force language, restrictions, romfs.bin packing, Open in file browser (keys, ES, sigpatches or Atmosphere). Save auto backup runs on Switch 2 when turned on; Settings → Saves → Auto backup is shown and off by default there.
host tests: not run (menu gates only) | nro: not built | switch: pending (delete, archive, move, create/extend save, auto backup)

## v0.14.499 — Progress box: time and "Done" under the job bar
With two bars ("Done: N / M" job), the time left, the speed and "Done:" now sit on one line under the job bar ("Done:" left, time right). In a box opened from a background job (NUP hashing) the time line overlapped the job bar.
host tests: not run (draw code only) | nro: not built | switch: pending

## v0.14.498 — Web browser works with Nextendo off
Before the browser opens, nim asks `bvc-hac-lp1.cdn.nintendo.net` for the browser version list. Kefir's dns_mitm sends it to 127.0.0.1 on the emuMMC ("This function is unavailable"); the real CDN answers "update the system"; only the Nextendo server lets the browser in (seen in `dns_mitm_debug.log`, 2026-12-03). With Nextendo off on the emuMMC, the Hub now keeps `<Nextendo IP> bvc-hac-lp1.cdn.nintendo.net` in the hosts file dns_mitm reads (`emummc.txt`, else `default.txt`) and updates the IP with the server refresh. After a hosts change, opening a page offers Restart / Open anyway. `romfs_metadata.bin` (Atmosphère's own LayeredFS cache) is no longer a Nextendo file: the Hub deleted it on every start with Nextendo off and asked for a restart. 2 new strings, all languages.
host tests: pass (quick) | nro: not built | switch: the hosts line verified by hand on 23.0.1 (browser opens); Hub code pending (Nextendo off: line written, restart box, browser opens after restart)

## v0.14.496 — Switch 2 dump and .nup: base and DLC RomFS read through the data storage (the game's data, not only its code)
OpenFileSystemWithId gives 2002-6001 on Switch 2, so every dump and .nup held the ExeFS only (Metroid .nup: 24 MB). The base RomFS is now the raw storage of its Program NCA (fsp-srv 206), a DLC the storage by data id, both read through their own RomFS tables (romfs_index.hpp + test); 2002-1004 gets an es license first (export rights context as KaiDump documents). An update RomFS still cannot be read (fs merges it only for the running game; KaiDump has the same limit), so a .nup holds the base data and the update ExeFS. A base or DLC cached without RomFS is hashed again; a game whose base has no RomFS is not listed. Host tests: pass (test_romfs_index); nro: built (Switch 2); switch: pending.

## v0.14.495 — Switch 2: the NUP hash collector finds the games again, so the MTP Games drive lists .nup files
The collector starts with the Hub, before any menu opens ns and ncm, so it found "0 games to hash" and no .nup was ever listed (only Mods). It now holds title::Init itself. Host tests: not run; nro: built (Switch 2); switch: pending.

## v0.14.494 — Switch 2 card game keeps its name with the card out; GC badge replaces Base for card content
The Switch 2 control read walks every base and update that ncm lists for the game (the update id is not always id|0x800), so a card game with only its update installed keeps its name and icon. Base, Update and DLC badges count only microSD and NAND content; the card's own content is the GC badge. A failed title cache write is logged. Host tests: pass (quick); nro: built; switch: verified on Switch 2 (Zelda card out).

## v0.14.493 — MTP Games drive: game cards follow card swaps; Switch 2 lists only .nup
The Games drive scans again when a game card goes in or out (GameCardWatch on each listing, ncm card handles reopened), so a card game is listed and dumped like an installed one (Switch 1: NSP in Merged/Separate; Switch 2: .nup). Switch 2: no NSP, Separate, Forwarders or Dump format option; the drive root holds one .nup per game, a game hashed later appears on the next listing, and a card put in while MTP runs starts the hash collector. New readme string in all languages. Host tests: pass (quick); nro: built (both consoles, as 0.14.492 code); switch: pending.

## v0.14.492 — Tools: Firefox (SwitchFox) removed on Switch 1 and Switch 2; the browsers are App Store apps now
The Firefox row (Switch 1 Tools) and tile (Switch 2) are gone with switchfox.cpp and the L-button target. SwitchFox and Chromium NX are in the Emu Radar Store (manual.json, category tool) for Switch 1; Chromium NX is in brewstore and Cheese for Switch 2 (SwitchFox has no Switch 2 build).
host tests: see release | nro: built | switch: pending

## v0.14.491 — i18n: 44 new strings in all languages (Switch 2, NUP, saves, compress)
Filled with tools/i18n-translate before the 0.14.491 release; test_i18n_deployment_contract passes. host tests: i18n contract pass, nro: built, switch: pending.

## v0.14.490 — App store (Switch 2): the app page shows the catalog description
brewstore and Cheese catalogs have only "description"; the page body read "details", so it was empty for every Switch 2 app. An empty "details" now takes "description". host tests: not run, nro: built (Switch2), switch: pending.

## v0.14.489 — Games: Switch 2 games go into the title cache (a card game keeps its name and icon with the card out)
libnxtc refused icons over 128 KiB; Switch 2 icons are ~200 KiB, so no Switch 2 game was ever cached and a card game showed "Corrupted" with its card out. The cap is 512 KiB now (configure-time patch in sphaira_dependencies.cmake).
host tests: not run (no logic change) | nro: built (Switch2) | switch: pending

## v0.14.488 — Games: a card swap really refreshes the list
The game card ncm handles opened at start die on a swap (0xE401 in the log), so the rescan saw the old card. Now the card event reopens them (title::ReopenGameCard) and the list rescans again 2 s later, once the new card is mounted.
host tests: not run (no logic change) | nro: built (Switch2) | switch: pending

## v0.14.487 — Games: a game card game with its card out keeps its name and is not "archived"; the list follows card swaps
Games seen on a card are remembered (/config/kefir/card_titles.txt, card_titles.hpp): with the card out they show GC + Base on a dimmed cover, not the cloud and "-". Names: ns CacheOnly is the fallback when the storage read fails, and a decoded NACP v2 name is cached with titles_data_format 0 on Switch 2 (it was never cached, so every start read the card). The list watches the card event (gamecard_watch.hpp) and rescans on insert/remove.
host tests: pass (test_card_titles) | nro: built (Switch2) | switch: pending (take the card out, swap it with the list open; Switch 1 as well)

## v0.14.486 — web server: saves: paths are refused while "Saves in web server" is Off
The saves: device stays mounted for FTP, so web_fs OpenFs now sends a saves: path to the card fs (which rejects it) when the web option is Off.
host tests: pass (quick) | nro: built (Switch 1) | switch: pending (web option Off + FTP Show Saves On: a direct saves:/ URL in the web manager fails)

## v0.14.485 — FTP and web server: saves section (Switch 1)
New devoptab device "saves:" (saves:/<game>/<type>/<files>, same tree as the MTP Saves drive): read, write, replace, rename, delete; each closed write is committed; mounts are shared with the MTP proxy (released and retried on conflict). FTP lists `saves` with Network → FTP → Show Saves; the web file manager lists Saves with Network → Saves in web server (both default Off). Web delete falls back to DeleteDirectory for stdio folders.
host tests: pass (test_save_tree_path) | nro: built (Switch 1) | switch: pending (FTP/web list, upload/replace/delete/rename in a save, commit seen in game, MTP connected at the same time, FTP restart on toggle)

## v0.14.484 — Switch 2: NUP tab gets options (layout, sort, search, default launcher, delete); the fit pill no longer covers RM/SR
START opens the options as in installed games: List/Icon/Grid/HB Menu layouts, sort by name/size/fit and order, search, a default launcher (Ask / N Launcher / NX2 BreRun; A uses it, Y always asks), delete (the NUP and every part of a split one, nup_launch::SameDump). In the List row RM/SR stand left of the Fits pill.
host tests: pass (test_nup_launch 31) | nro: built (Switch2) | switch: pending (layouts under the tab row, delete of a split NUP, default launcher)

## v0.14.483 — Switch 2: Games has tabs (Installed | NUP); NUP rows show icon, path, RM/SR vs the donor; choose the launcher
Shared tab row (MenuBase::SetTabBar, MenuFlag_TabBar; saves draw the same tab_bar::Draw), the grid layouts move down under it. The NUP tab reads each NUP's title, icon and main.npdm from its raw meta facts (nup_preview.hpp, ported from BreRun's nup_preview) and marks Fits / Too big against the donor (the game the Hub runs in; SR rule from BreRun lfs_donor.h). A asks: N Launcher direct start (its .runtime loader, once N Launcher prepared the game), Open N Launcher, or NX2 BreRun. N Launcher's games= folder is scanned too.
host tests: pass (test_nup_preview, test_nup_launch) | nro: built (Switch2) | switch: pending (tabs L/R/tap, icons, Fits pill, N Launcher direct start; split NUPs show "-" for RM/SR)

## v0.14.482 — Switch 2: game details show RM and SR (memory sizes from main.npdm)
The Memory row of an installed game (it replaces the Tickets dash on Switch 2) reads the two sizes at +0x10 and +0x14 of main.npdm (the update's if installed): "RM 128 MiB · SR 64 MiB". The meaning of RM/SR is inferred from NX2 BreRun's code.
host tests: test_npdm_memory pass | nro: built (Switch2) | switch: pending (open a game's details: Memory row, compare with the owner's list)

## v0.14.481 — Switch 2: no CPU boost (cause of the exit hang)
The console hung when the host game was closed after the Hub ran. Cause: the CPU boost request (appletSetCpuBoostMode) stays active on Switch 2. `App::SetBoostMode` is now a no-op there. Everything else (FTP, nxlink, HDD/USB host, MTP, NTP, update check, nifm:a) is back and follows the settings; 0.14.481 also uses nifm:u only on Switch 2. host tests: not run | nro: built (Switch2) | switch: 0.14.480 verified (no hang, with nifm:a); 0.14.481 pending

## v0.14.478 — Switch 2: exit hang gone (bisect build)
On Switch 2 the Hub skips: CPU boost, usb:hs host stack, haze/MTP at boot, FTP/nxlink/HDD servers, NTP and server-IP refresh, update check; nifm:u only; the exit lock is back. The console no longer hangs when the host game is closed (user-verified). Cause is one of the skipped items: re-enable them one by one. host tests: not run | nro: built (Switch2) | switch: verified (no hang)

## v0.14.477 — Switch 2: watcher for the main thread (hang hunt)
A watcher thread logs `[watch] main thread stands still ... in <stage>` (appletMainLoop, poll, update, draw, swap) when the main loop stops for 1 s or more. Switch 2 only. host tests: not run | nro: built (Switch2) | switch: pending — start the Hub, close the host game from HOME, read /config/kefir/log.txt.

## v0.14.476 — Switch 2: no exit lock, as the Homebrew Launcher
The Hub no longer calls appletLockExit/appletUnlockExit on Switch 2 (Switch 1 unchanged), to find out if the lock hung the console when the host game was closed from HOME after the Hub had started a program. host tests: not run | nro: built (Switch2) | switch: pending — start Hub from the launcher, start a program, go HOME, close the host game.

## v0.14.475 — Switch 2: NUP hash cache and .nup on the MTP Games drive
A badge hashes every game in the background (only while MTP and its Games drive are on) into /config/kefir/nup; the Merged folder then lists <game>.nup built from the cache, without reading the game first. NUP dump writes the same cache. Host tests: pass; nro: built (both consoles); switch: pending (upload failed, console off).

## v0.14.474 — shops: speak as a CyberFoil client, show the shop's own refusal
Shop requests (Ownfoil page fallback: AeroFoil sections, Tinfoil index) send User-Agent "cyberfoil", so CyberFoil-compatible shops answer JSON instead of their web panel. A refused connect now shows the shop's {"error"} text (e.g. Ghost eShop "Invalid hauth" → "This shop accepts only Tinfoil-signed clients") instead of the Ownfoil handshake error. Ghost eShop still cannot open: it needs a Tinfoil HAUTH signature from a closed blob that CyberFoil does not publish.
host tests: quick pass, nro: not built, switch: pending (Ghost eShop shows the hauth message; a plain CyberFoil shop lists files)

## v0.14.473 — Switch 2: the USB 3.0 badge shows the same flag as the switch
The status bar read Atmosphère's system_settings.ini, which the Switch 2 does not have, so it said USB 3.0 while the Settings switch (the console's Usb30DeviceEnableFlag) said Off. Both now read the console flag.
host tests: quick pass, nro: built (Switch 2), switch: 0.14.473 starts; pending (badge and switch agree)

## v0.14.472 — Switch 2: USB 3.0 switch in Settings → Network
Switch 2 only: row "USB 3.0" in place of "PC Install on connect". It reads and writes the console's own system flag Usb30DeviceEnableFlag (set:sys, no Atmosphère there); Off = the USB port links to a PC at USB 2.0 only; asks to reboot.
host tests: quick pass, nro: built (Switch 2), switch: 0.14.472 starts; pending (the row shows the real flag, the write is allowed, after a reboot the PC link is USB 2.0: log "[USBDS] speed: 3")

## v0.14.471 — MTP: Switch 2 no longer drops the PC; the Firefox label fits
MTP is stopped for a Detached USB port only after the link was up once (or when the cable is out): on the Switch 2 the port reads Detached for ~0.5 s after MTP starts, and the Hub took that for an unplugged PC. The tool is called "Firefox" (the "(experimental)" did not fit the tile; the warning before start still says so).
host tests: quick pass, nro: built (Switch 1 + Switch 2), switch: 0.14.471 starts on the Switch 2; pending (MTP on the Switch 2 at 192.168.0.179; MTP on the OLED still connects; an L-button shortcut saved as "Firefox (experimental)" must be set again)

## v0.14.470 — Switch 2: NUP games (Games → R) start through NX2 BreRun
Games → R lists the NUP games in BreRun's folders and /dumps (split parts as one game); A starts BreRun with `--nup=<hex path>`, and downloads it to /switch/nx2-brerun/ first when it is missing. Default loader room only (a room set in BreRun's own settings is not passed).
host tests: quick pass (test_nup_launch), nro: built (Switch 2), switch: pending (A on a NUP starts the game; download of BreRun; ldr:ro in the Hub session)

## v0.14.469 — No "update the game?" prompt for a game whose update is already installed
At start-up the Hub resets (avm launch version 0) every game whose launch-required version is above its newest installed base or update: the system raises it by itself (version list after going online, a firmware update). Log: [launch version].
host tests: quick pass, nro: built (Switch 1), switch: pending (a game that asks to update after a firmware update: start the Hub, then the game)

## v0.14.468 — Compress game: engine 1.5.6, key, firmware and free-space checks
Engine hacBrewPackLZ re-pinned 1.4.2 -> 1.5.6; the bridge now uses its 1.5.6 options (copy read back and checked) and skips parts that stay as they are. Before reading a game: firmware 12.0.0+ and good prod.keys, else the key-dump offer (also for an engine keys error); after the estimate: free space on the game's storage = new copy + 2% (min 64 MB), else needed/free/how much to free (hbp_checks.hpp, test_hbp_checks).
host tests: quick pass, nro: built (Switch 1), switch: pending (game without update, with update, with DLC; no-room box; dump offer without prod.keys)

## v0.14.467 — Switch 2: the Firefox tile fetches SwitchFox2.nro, not the Switch 1 build
On Switch 2 the tile downloads /switch/SwitchFox/SwitchFox2.nro (the name SwitchFox's own Switch 2 updater uses). SwitchFox does not publish it yet, so the download fails with "It may have no Switch 2 build yet." Switch 1 unchanged. New key in en/uk only; the other 24 languages need tools/i18n-translate before a deploy.
host tests: quick pass, nro: not built, switch: pending

## v0.14.466 — Self-update per console: kefir-hub.nro (Switch 1), hub-switch2.nro (Switch 2)
A Switch 2 build updates only from the release asset hub-switch2.nro and offers no update when a release has none (robot releases); a Switch 1 build never takes it. Older Switch 1 clients still pick kefir-hub.nro: the Switch 2 name has no "kefir"/"sphaira", so their unchanged ScoreAsset ranks it lower (test_auto_update_asset). Deploy skill builds and attaches both.
host tests: quick pass, nro: built (Switch 1 + Switch 2), switch: pending (Switch 2 self-update from a release with both assets)

## v0.14.465 — Switch 2: Firefox (SwitchFox) tile on the Tools tab
Switch 2 has no Tools tile, so Firefox (experimental) is a tile of its own after App Store (new globe icon assets/embed/icons/browser.png). It downloads SwitchFox.nro and starts it, as the Switch 1 Tools row does.
host tests: quick pass, nro: built (Switch 1 + Switch 2), switch: pending (Switch 2 launch of SwitchFox is untested)

## v0.14.464 — Firefox (SwitchFox) replaces Chromium NX in Tools
Tools → Settings: the row Chromium (experimental) is now Firefox (experimental). It downloads /switch/SwitchFox/SwitchFox.nro from github.com/ipungsx/SwitchFox and starts it; SwitchFox gets its image switchfox.ext4 (about 490 MB) itself. The old /switch/chromium-nx/ folder is not deleted. An L button set to Chromium now has no target.
host tests: quick pass (full run: the same 3 failures as v0.14.463 — EN/UK key parity, archive.org http fixture, [[WEB]]/[[B]] doc labels), nro: built (Switch 1 + Switch 2), switch: pending (Switch 1 and Switch 2)

## v0.14.463 — Switch 2 app store: icons, changelog, installed apps and size from the GitHub release
Switch 2 catalogs have no icon or changelog: the icon is read from the installed .nro, else cut from the release .nro (range requests); the changelog is the GitHub release text. An app put on the card by hand (e.g. /switch/dusklight.nro) is found by file or app name and shows as installed. Size = download size.
host tests: pass, nro: built (Switch 1 + Switch 2), switch: pending

## v0.14.462 — A newer Kefir Hub copy in the apps list is launched, not offered for delete
A on a Kefir Hub copy newer than the running Hub launches it; the startup "second copy" prompt also skips newer copies (both consoles).
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — launch 0.14.462 from /switch/kefir-hub while an older /hbmenu.nro runs.

## v0.14.461 — Switch 2: no Kefir Updater tile and no update guide
The homebrew list no longer adds the Kefir Updater stub tile on Switch 2, so its "how to update" guide cannot start there either (Switch 1 unchanged).
host tests: pass | nro: built (Switch2; Switch 1 not rebuilt, the change is a Switch 2 constant) | switch: pending — tile gone.

## v0.14.460 — Switch 2 dump the KaiDump way (extracted or NUP); Dump acts on the selection
Game details: one Dump for the ticked Content rows (or the cursor row), the whole game on other tabs (both consoles; Switch 1 NSP dump keeps only those rows). Switch 2: Dump in the games list and details asks Extracted or NUP; ExeFS via fsp-ldr OpenCodeFileSystem (update registered in the LR registered location for the open), RomFS via OpenFileSystemWithId / WithPatch; output /dumps/<ASCII title> [APPID]/{base,game,dlc/<ID>/0}/{exefs,romfs} or one .nup (new sw2_dump.cpp, nup_layout.hpp + host test). Not yet: DLC update, multi-program index, es license prepare, NUP meta blocks.
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — Hollow Knight DLC, a base game, SmileBASIC update; both formats.

## v0.14.459 — Dump submenu (base, update, DLC) in game options and game details; Switch 2 dump probe
Game options and Game details → Game actions both show Dump with All / Application / Patch / DLC / DLC update (only what the game has); on Switch 1 this replaces "Dump all components". Switch 2: Dump and the Content tab's Dump NSP are shown, write to SD /dumps/NSP only, and log es, keys, tickets and NCA reads instead of stopping (a missing ticket gives an NSP without it).
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — dump of a small DLC/update, ticket log.

## v0.14.458 — Content tab finds DLC updates; Switch 2 details show version and languages
The Content tab searched a DLC update (DataPatch) under its own id instead of its game's id and failed (0x59F9); it now uses the game's id (this list only, both consoles). Switch 2: when ns has no control data, game details read version, languages and save sizes from the installed Control NCA (title::LoadNacp).
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — Hollow Knight DLC update, version/languages.

## v0.14.457 — Switch 2: Content tab reads the game's files
Switch 2: the content list read each file's rights id with the All attribute mask, which Switch 2 fs rejects (0x2EE202), so every game showed an error badge and an empty Content tab. It now passes the file's own attributes, and a failed rights id read no longer drops the entry (tickets are not shown there).
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — Content tab rows, badges.

## v0.14.456 — Switch 2: game details read base, update and DLC from ncm
Switch 2: ns cannot list a game's content, so the content list comes from the ncm database of each storage (Game Card, NAND, SD). Game details show Content and Saves tabs (no Tickets); the badges (Base, Update, DLC, SD, NAND, GC) now come from ncm.
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — Content tab, badges, sizes.

## v0.14.455 — Switch 2: Games and Saves tiles, kaiHEN mods folder, only the Saves tab, one Cemu
Switch 2: the Tools page has Games and Saves tiles instead of Game Tools; the mods folder is /kaihen/contents/<id> (kaiHEN LayeredFS); game details show only the Saves tab (Components and Tickets read "-"). App Store lists an app once when two catalogs ship the same file (same SHA-256) under other names.
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — tiles, Zelda mods folder, details tabs, one Cemu.

## v0.14.454 — Switch 2: game names from compressed NACP titles; update-only games
Switch 2 NACPs keep titles deflated in lang_data ({u16 size; data}, TitlesDataFormat 1); Hub decoded them at a guessed offset 0x3215 and showed the title id. A game with only its update installed takes the control data of the update.
host tests: not run (Switch 2 only code) | nro: built (Switch2) | switch: pending — names in Games and game details.

## v0.14.453 — Switch 2: control data opened with the content's own attributes
Switch 2 game names: fs refused the All attributes mask with InvalidArgument (0x2EE202); Hub now reads the Control content's attributes from ncm (as KaiDump does) and passes them to fs.
host tests: not run (Switch 2 only code) | nro: built (Switch2) | switch: pending — game names and icons.

## v0.14.452 — Switch 2: hide what cannot work, safer App Store, game names from ncm
Switch 2 hides game install, dump, move, delete, edit, mods, forwarders, PC Install, Install and Dump settings, MTP install and NAND drives, theme creation and payload launch; Switch 1 is unchanged. App Store on Switch 2 needs a SHA-256 and a safe name and target for every entry. Game names on Switch 2 try control data from ncm content paths (logged as `[sw2 control]`).
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — game menus show only Launch and meta records; names; settings lists.

## v0.14.450 — Switch 2: one entry per app, Cheese icons, no save auto backup
Switch 2 App Store lists an app once when brewstore and Cheese both have it (brewstore wins: 158 → 120) and shows Cheese icons from its artwork.bin (icons 35 → 83). Save auto backup and its settings folder are off on Switch 2. Games and saves still show "Corrupted" on Switch 2: ns gives no control data there (open).
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — App Store: no doubles, icons; Hub start does not back up saves.

## v0.14.449 — Switch 2 build (ounce-devkit, kaiHEN) with its own App Store
New `Switch2` preset: nanovg on GLES3/EGL instead of deko3d; Kefir, themes, Updater, Tools, cheats, emulators, shops and every game install path (file browser, USB, MTP, FTP, web, Ownfoil, forwarder) are off on Switch 2. The App Store tile on Switch 2 lists brewstore + IZ2S Cheese catalogs, installs .nro/.zip with a SHA-256 check, keeps its own cache, sources and records; Switch 1 store unchanged.
host tests: pass | nro: built (Switch2 + Switch 1 check) | switch: pending — Switch 2 under kaiHEN: start, App Store list, install/update/remove one .nro and one .zip app.

## v0.14.448 — auto backup: no doubled title, no wait when nothing changed
The box no longer shows its name twice; the line under it says "Looking for changed saves", then "Waiting for the clock sync". The clock wait (up to 40 s) now comes after the scan and only when a save needs a copy.
host tests: not run (libnx code) | nro: built | switch: pending — start Hub with and without changed saves, open the badge.

## v0.14.447 — auto backup leaves out saves without data
After the user partition is formatted (a compressed emuMMC) the save records stay but the data is gone; the auto backup now checks that first (the same check as the Saves page offer) and copies nothing for them.
host tests: not run (libnx code) | nro: built | switch: pending — fresh compressed emuMMC, first start: no auto backup of the old saves.

## unreleased — every ReleaseWithInstall build refreshes the Kefir package
CMake option `KEFIR_PACKAGE_DIR` (preset ReleaseWithInstall: `/mnt/d/git/dev/_kefir/kefir`) copies kefir-hub.nro there as hbmenu.nro after each build; DocsDemo turns it off. Kefir hbmenu.nro now = 0.14.446.

## v0.14.446 — the opened background box (auto backup) shows the overall bar
The expanded badge box now has the pair of bars (current item, whole job) like the modal box; it was hidden for a detached box.
host tests: not run | nro: built | switch: pending

## v0.14.445 — top bar: during an install the target drive alternates free / total and written / size
The drive that receives the package shows "free / total" and the package's "written / size" (amber) in turn, sliding down and in from above every 2.5 s.
host tests: not run | nro: built (Switch 1) | switch: pending (check the slide on the console)

## v0.14.444 — translations for the auto backup dialog and the component move
5 new strings in all 24 languages (the contract test failed on them; the deploy was blocked).
host tests: i18n contract pass | nro: not built | switch: pending

## v0.14.443 — auto backup waits for the clock sync, so archives get the right date
The auto backup started before the time server fixed the clock, so copies were named 2026-01-01. It now waits up to 40 s for the sync (`ntp::IsSynced`); an offline console starts after the wait.
host tests: not run | nro: not built | switch: pending

## v0.14.442 — auto backup also copies BCAT saves
The auto backup skipped the 8 BCAT saves (Smash, Tetris 99, Online classics), so a manual backup made them again ("created 8"). Found from the console's autobackup.txt and /dumps (8 `_B_` archives, none in the state).
host tests: not run (one-line list change) | nro: not built | switch: pending

## v0.14.441 — opening saves during the auto backup asks: wait or stop
Entering the saves while the auto backup runs now shows two buttons: "Wait until it ends" and "Stop auto backup". The waiting box (and its screensaver) now shows the real overall progress instead of a frozen bar and graph.
host tests: pass (--quick) | nro: not built | switch: pending
Entries without a detail line are commit titles only; their verification state was not recorded.

## v0.14.440 — HOME shows an edited game name and icon (19.0.0+ stage cache)
The user saw the new name and icon in the Hub but the old ones in HOME, also after a reboot. ns 19.0.0+ has a second control cache (cmd 418 InvalidateApplicationControlCacheOfTheStage, switchbrew) that cmd 404 leaves. `ns::InvalidateApplicationControlCache` now also sends 418 on 19.0.0+ and logs both results (`[NS]`); used by game edit/restore, forwarder install and game move.
host tests: pass (quick) | nro: built (0.14.440) | switch: pending — open the edited game, Edit name and icon → Save once more; HOME must show the new icon (after a reboot at worst); log line `[NS] ... stage cache 0x0`.

## v0.14.439 — move only the selected game components
Game details → Content → START: new "Move selected components to SD / NAND" moves only the ticked rows (or the row under the cursor), not the whole game; "Move to NAND/SD" still moves the whole game. A multi-component move checks free space first. If the record update fails, the old record is pushed back, so the game still starts from its untouched source copy.
host tests: pass except 2 unrelated docs/http fixture checks | nro: built (0.14.439) | switch: pending (move one DLC/update SD→NAND, cancel mid-copy, game must still start)

## v0.14.438 — translations for the newest strings
Eight strings already in the code (Show Saves, the Nextendo sign-in hint, the parental-control PIN note, "Update Kefir now", the Tools → Software hint, the speed-test question, the first-start download note) and "update %s: update Kefir Hub" are now in every language (proxy translation).
host tests: i18n deployment contract pass | nro: built (0.14.438) | switch: pending

## v0.14.437 — Nextendo page: one release row, rows and hold-A boxes grow to fit their text
Kefir Settings → Nextendo: the newest-Prelude, server-version and Versions rows are gone. "Release in this Hub" shows the tag this Hub carries; when git.nextendo.network has a newer Prelude release, the same row adds "update vX: update Kefir Hub" with a red lamp, and A explains where to update. The server health request is removed. Rows of the Nextendo page get taller when a description needs two lines (it ran past the row frame); the hold-A confirm box grows in height to fit its text and shrinks the font only when the text is taller than the screen.
host tests: pass (quick) | nro: not built | switch: pending (Nextendo page rows; Nextendo on sysNAND hold-A box with the account note; release row with and without an update)

## v0.14.395.1 — Prelude-Nextendo v5.0.2 (robot)
Hosts +0/-0 lines, patch folders +0/-0.
host tests: pass (quick) | nro: built | switch: pending

## v0.14.436 — translate the Nextendo version and account strings and the Updater Update all strings
19 strings (16 of v0.14.434, 3 of v0.14.435) in the 24 other languages, through the translate proxy; %s kept, no other key changed. i18n deployment contract: pass.
host tests: not run (i18n only; deployment contract pass) | nro: not built | switch: pending

## v0.14.395 — Prelude-Nextendo v5.0.2 (robot)
Hosts +0/-0 lines, patch folders +0/-0.
host tests: pass (quick) | nro: built | switch: pending

## v0.14.435 — Updater: Update all (Y), updates first, pipensx and NXThemesInstaller
Apps tab: Y updates every app with an update; apps with an update are listed first and only they have the accent name colour; pipensx (GitLab) and NXThemesInstaller get update info like the other Kefir package apps.
host tests: pass (quick) | nro: built (0.14.434 tree) | switch: pending — Y on the Apps tab; pipensx and NXThemesInstaller rows show a Newest version; NXLoad must be at /switch/NXLoad/NXLoad.nro to be listed.

## v0.14.434 — Nextendo: versions on the page, account list with marks
Kefir Settings → Nextendo shows three versions: the Prelude release this Hub carries (compiled in), the newest Prelude release read from git.nextendo.network and the version the Nextendo server announces (nextendo.network/api/health has no version field today: "Not announced"). Read when the page opens, at most once an hour; a lamp and a Versions row show green (same), red (a newer release exists: A explains, update Kefir Hub in Updater → Apps) or grey (not read). Seen on 2026-11-23: Hub v5.0.1, forge v5.0.2. The Hub never rewrites the card on a version difference: patches and the server address come only with a Hub release. Sign in uses a Hub profile list instead of the console selector: each profile shows Not linked / Linked to Nextendo / Linked to another account; the profiles the Hub signed in are remembered (`nextendo/signed_in_uids`). Rules in `nextendo_versions.hpp`, `nextendo_accounts.hpp`. 16 strings, EN and UK only.
host tests: pass (quick; new test_nextendo_versions) | nro: not built | switch: pending (open Nextendo page: versions fill in; Sign in: list with marks; sign in a profile, reopen: Nextendo mark; the sign-in screen on an unlinked profile was never checked on a console)

## v0.14.432 — forwarder icon at most 32 KB, control data read back after install
A forwarder for sotn.nro (icon 111 KB at JPEG quality 100) gave a grey HOME tile that never loads and 2137-7403 on start; DBI (19 KB) works. `install_forwarder` now saves a bigger icon again at a lower quality (`ImageFitJpeg`, moved from game_edit), then reads the control data back from ns and fails with its code. The size limit is a guess: the cause is not proven.
host tests: pass (quick) | nro: built (0.14.432) | switch: verified 2026-11-24 on 0.14.434 — sotn.nro forwarder made again: log `[OWO] icon 112466 -> 27940 bytes`, `0584557ACA74C000 control read back: 0x0, 44324 bytes`; the icon loads and the game starts (the first start and the exit were slow). The 2137-7403 box says "cannot connect to server": HOME asks the server for control data it cannot read locally.

## v0.14.431 — game icon: new one in the Hub at once, HOME refresh, Default icon
A changed game reloads through ns (the manual Control NCA read gave the old icon, seen in the console log), so the Games list, details and title cache show the new icon. After a patch or restore the game record is pushed again unchanged, so the HOME menu gets an update event. The icon dialog gets **Default icon** (from the kept original). "Default icon" translated into all languages via the proxy; docs drafts on Games EN/UK.
host tests: pass (quick) | nro: built (0.14.431) | switch: pending — change an icon: list, details and HOME menu at once without a restart; Default icon + Save; a game edited before 0.14.431 keeps the old icon in the Hub cache until it is saved again.

## v0.14.430 — B on the first-start page opens the language list again
The first-start page gets **B** Language next to **A** OK: a wrong language can be chosen again. The list then focuses the current language, and B closes it without a change. Docs drafts on index EN/UK.
host tests: pass (quick) | nro: built (0.14.430) | switch: pending — first start (delete `/config/kefir/config.ini` language or use a fresh card): pick a language, B, pick another, OK.

## v0.14.429 — translate the new strings into all languages
42 strings that were English-only (game edit, Hub copy question, game actions and older ones) are translated into the 24 other languages through the translation proxy (`tools/i18n-translate`).
host tests: i18n parity pass | nro: not built | switch: pending — the new menus in a few languages.

## v0.14.428 — Game details and the Games list offer the same game actions
Game details → Game Actions gets Create save, List meta records, Archive and Delete (the screen closes after Archive or Delete, then the list rescans). The Games list → + (one game) gets Create repack, Compress game, mods folder, Pack into romfs.bin, Delete mods, Force language and Restrictions. The shared actions live in `game/game_actions.cpp`; docs drafts on Games EN/UK.
host tests: pass (quick) | nro: built (0.14.428) | switch: pending — from details: Create save, Archive, Delete (with and without mods), the list after it; from the list: repack, compress, mods, language, restrictions.

## v0.14.427 — Hub copy delete: the HOME icon is repointed safely
`PointHubForwarderAtHbmenu` (used by the hbmenu copy question, the Homebrew list delete and Replace hbmenu on exit) opens ns itself (without it the icon read as "not installed" and the copy could go while the icon still pointed at it), waits for the start-up forwarder check, and skips the reinstall when the Hub runs from that icon as /hbmenu.nro.
host tests: pass (quick) | nro: built (0.14.427) | switch: pending — start from the Hub HOME icon (as /hbmenu.nro) with a copy in /switch: Delete works, the icon still starts; start from Album: the same.

## v0.14.426 — build checkpoint for 0.14.424–425
Fixed the link: `game_edit.cpp` was not in the sphaira source list (undefined `ShowEditGame`, `AddEditGameEntries`, `ShowGameLanguage`, `ShowGameRestrictions`).
host tests: pass (quick) | nro: built (0.14.426) | switch: pending — the items of 0.14.424 and 0.14.425.

## v0.14.425 — Started as /hbmenu.nro, the Hub offers to delete its copy in /switch
When Kefir Hub runs as the Homebrew Menu and `/switch/kefir-hub.nro` (or `/switch/kefir-hub/kefir-hub.nro`) is also Kefir Hub, a dialog at start offers Cancel / Delete / Don't remind (`[hub_copy] no_remind` in config.ini). Delete first points the Hub HOME icon at /hbmenu.nro, as the Homebrew list delete does.
host tests: pass (quick) | nro: not built | switch: pending — start from Album with a copy in /switch: dialog; Delete removes it and the HOME icon still starts; Don't remind stops the dialog.

## v0.14.424 — Edit an installed game's name, publisher, version and icon
Games → START (Game Options) and Game details → Game Actions get "Edit name and icon": one screen for the name, publisher, version and icon (written into the Control NCA, so the HOME menu shows them; needs sigpatches), with rows for Language and Restrictions. A tap on the icon in Game details opens it. The first change keeps the original NCA in `/config/kefir/control_original/`; "Restore original name and icon" puts it back. A big picture is re-encoded until it fits the game's icon slot; NACP v2 games (name in the newer format) change only the icon and version.
host tests: pass (quick) | nro: not built | switch: pending — edit name + icon, check the list, details and HOME menu (after a restart); restore; a NACP v2 game (BotW); a picture from SteamGridDB and from the file browser.

## v0.14.423 — build checkpoint: earlier uncommitted work goes into the build
Commits the tree changes that were only in local builds: Applet Mode shows the Title Mode help for the web browser instead of hanging, with a DNS/exit-reason log before and after the browser; Settings folder rows draw their lamp (Nextendo) right after the label; the Ownfoil empty-list text wraps in a box; the downgrade fix script calls `reboot_ofw()`. Also the first build with v0.14.416, .419, .421, .422 and NXLoad.
host tests: pass (quick) | nro: built (0.14.423) | switch: pending — Applet Mode: Tools → Web browser shows the help, no hang; Settings → Kefir: Nextendo lamp after the label; Ownfoil with no servers; downgrade fix end; plus the pending items of 0.14.416, .419, .421, .422 and NXLoad.

## v0.14.422 — File Browser: no media player installed -> offer SwitchWave
Opening a video/audio file with no player on the SD now asks to open the AppStore to install SwitchWave (before: nothing happened). New i18n key in en/uk; other languages need tools/i18n-translate.
host tests: not run, nro: not built, switch: pending (open an .mkv with NXMP and SwitchWave removed)

## v0.14.421 — File Browser: SwitchWave is listed before NXMP for video/audio files
The "Launch option" list sorted launchers by name, so NXMP came first. SwitchWave is now first (after RetroArch/TICO grouping is unchanged); NXMP stays in the list.
host tests: not run, nro: not built, switch: pending (open an .mkv/.avi/.ts: SwitchWave is the top entry)

## v0.14.420 — FTP listener pauses while a web transfer runs
FTP slowed LAN receive 3-6x while its listener ran (core and priority do not matter; 0x3F priority is invalid). Now the listener closes for the whole web upload/install/part session and reopens after it; an FTP transfer in the last 2 s keeps it open. The FTP thread starts on core 1 (core 2 fallback).
host tests: not run, nro: built, switch: console LAN pull with FTP on 1.6/2.1 -> 5.1/11.4 MB/s (1/4 conns); web install of a 21 MB DLC ok with 1, 4 and Auto connections; abandoned tab keeps FTP paused until the next part=new (30 s)

## v0.14.419 — File Browser: "Install all from folder" reads a folder like DBI Backend Qt reads a release
"Install recursively" is now "Install all from folder". A folder with only packages works as before. A folder with a port (NRO + files or archive), a mod (LayeredFS), game data, a console cache or a save is analysed by a C++ port of the backend's release analyser (`release_plan.hpp`, `release_choice.hpp`): a side panel with one tick per option (defaults as in the backend, language packs by Hub language), then the install queue gets the packages (a mod's own update instead of the newest one) and one row per ticked option. Loose files go through a tar made on the fly (`tar_stream_layout.hpp`) into the unchanged `sd_bundle::Receive`/`ReceiveSave`; an archive on the microSD is extracted in place by its rules (`sd_bundle::ExtractLocal`, new `archive::List`). A file that is already its own target is left alone.
host tests: pass (quick; new test_release_plan, test_tar_stream_layout; full run: the 3 old failures — 24 languages miss keys (now +12, run tools/i18n-translate), http fixture, 4 old doc labels), nro: not built (console glue is uncompiled), switch: pending (mod with its own update; port NRO + archive on microSD and on a USB drive; zip/7z/rar listing time; cache and save options; a folder already in /switch; several folders at once; network location)

## v0.14.418 — FTP server thread no longer slows the other sockets
FTP thread moved from core 2 / PRIO_PREEMPTIVE to core 0 / lowest priority. Measured on the console (libcurl LAN download, 4 connections): FTP on 2 MB/s -> 8.4 MB/s, FTP off 9.4 MB/s.
host tests: not run, nro: built (with a temporary diagnostic route, removed), switch: pending (clean build not measured)


## v0.14.417 — Web upload: Auto number of connections (default), up to 6, 8 server workers
The page starts with 2 connections and adds one while the speed grows by 8%, drops one when it no longer pays 4% (re-probes every 12 s); `?conns=N` in the address forces a fixed number. Measured on Wi-Fi (PC to console): 1 connection 5.5–5.8 MB/s, Auto 7.7–9.5, plateau ~10 from 3 connections; SD write is only ~10% of it, a smaller receive window is worse, a bigger one is much worse (2 MB: 2.6 MB/s).
host tests: pass | nro: built | switch: pending — cancel mid-file, tab closed, an install with Auto, Applet Mode (1 connection)

## v0.14.416 — Footer hints: one button order in every window (left before right, A rightmost, B next to it)
`ui/footer_order.hpp` orders every footer row: arrows, −, +, ZL ZR, L R, L3 R3, ZR+Y, Y, X, B, A; a two-row footer no longer splits a left/right pair; the fan curve lost its own sort mode. Dialogs: sysMMC install warning is Back / Don't show again / Install, SteamGridDB key is Back / Remove / Replace, two "OK" on B became "Close". Icon crop hints moved into the footer (translated). DBI "Skipped during the queue": Resolve moved from X to + (hint text in all languages).
host tests: pass (test_footer_order) | nro: not built | switch: pending — fan curve, DBI queue (L3/R3), file browser two-row footer, icon crop, the three dialogs. Docs screenshots not redone.

## v0.14.415 — top bar: service badges centered over the bars
The MTP/FTP/WEB badges are centered over the two storage bars, not over the whole labels + bars + values block.
host tests: not run | nro: built | switch: pending

## v0.14.414 — Settings: Web server in the background (option, default Off) + WEB badge
Like FTP: starts when the console is online, rebinds after sleep, stops on an IP change and starts again; closing the server window no longer stops it. The top bar shows a WEB badge.
host tests: not run | nro: built (0.14.414) | switch: pending — turn it on, check the WEB badge, sleep/wake, an upload and an install without the window, Applet Mode untouched.

## v0.14.413 — Speed test runs 20 s each (the speed had no time to ramp up)
Console result of 0.14.412: HTTP 18.8, HTTPS 18.7, 4 connections 24.0 MB/s (peak 27) — the internet link is fast, so the 7 MB/s web upload limit is in the Hub's receive path.
host tests: not run | nro: built (0.14.413) | switch: pending

## v0.14.412 — Speed test: finished 25 MB file is requested again until 8 s end
The first console run ended at once with no bytes: the server refuses a 1 GB file. Now 25 MB files in a loop, errors show their curl text.
host tests: not run | nro: built (0.14.412) | switch: pending

## v0.14.411 — Tools: Internet speed test
Tools → Internet speed test downloads from Cloudflare for 3 × 8 s (HTTP 1 connection, HTTPS 1 connection, HTTP 4 connections) and shows average, peak and first-byte time, to find what limits the Wi-Fi.
host tests: speed_test pass | nro: built (0.14.411) | switch: pending

## v0.14.410 — Web install: a package arrives over several connections and installs in order
With Upload connections on (2/3), a game dropped in the browser is sent in 1 MB parts over several connections. `POST /upload?part=new&install=1` answers at once and installs on that worker; parts (`PUT ?part=<item>&offset=N`) go into a 6 MB in-order window (`web_part_buffer.hpp`, host test) that yati reads as a stream; the page polls `GET ?part=<item>&state=1`. Off or applet mode: 403, the page uses the old single PUT. `RunDirectInstall` is now shared by both paths. NCAs stay sequential: the three pipeline threads (read, decompress, write) already use the three cores.
host tests: quick green | nro: built (0.14.410, see below) | switch: pending — install an NSP and an NSZ with Off, 2, 3 and compare speed; cancel in the browser mid-install (page shows Cancelling… until the console stops); cancel from the console; a part retry.

## v0.14.409 — Web server: upload one file over several connections (option, default Off)
Settings › Network › Upload connections (Off / 2 / 3). On: the browser creates the file at its final size (`POST /upload?part=new`), sends 1 MB parts in parallel (`PUT /upload?part=<id>&offset=N`) into one shared handle, then `done=1`; incomplete → file deleted; Off: server answers 403 and the page uses the old single PUT. Direct game install is unchanged (one connection). Web workers 3 → 5. New: `web_part_upload.cpp`, `web_part_range.hpp` (host test).
host tests: quick green | nro: built (0.14.409; also holds the uncommitted ownfoil/settings_internal/settings_kefir/system_tools_menu/web.cpp changes of earlier work) | switch: pending — measure Off vs 2 vs 3 on Wi-Fi (speed in the browser queue), cancel mid-file, tab closed mid-file (file removed after 30 s on the next upload), card full, applet mode, status page while uploading.

## v0.14.408 — L button setting: no list rebuild per frame
The Settings row value is drawn every frame; `l_button::Label()` now resolves the choice once per saved id and language instead of rebuilding the group list (and reading the Kefir version file) each frame.
host tests: quick green | nro: built (0.14.408, 20:31, clean; also holds the uncommitted ownfoil.cpp, settings_internal.cpp, settings_kefir.cpp, system_tools_menu.cpp, web.cpp and tegra changes) | switch: pending (same items as v0.14.407)

## v0.14.407 — L button on the main screen opens any menu or action
Settings › General › L button on the main screen picks what L does on the main screen (default Off: L turns the page as before). The page lists the Tools tiles (Game Tools, Software, Tools and Console Transfer open a page of their rows, with "The whole menu" first) and Install & Share (the panel, Web Server, MTP and FTP on/off, PC Install, Ownfoil); the footer shows "L <name>". Rows come from the menus' own lists (`TileItems`, `GameToolItems`, `SystemToolItems`, `BuildSoftwareItems`, `ConsoleTransferItems`, `InstallShareItems`); the choice is saved as `<group>/<en key>` (`l_button_targets.hpp`, host test). Remove parental controls is not offered (it acts without a question). 9 new strings in all languages (written by hand: the translate proxy was down).
host tests: quick green, i18n contract ok; full run has 2 failures that were there before (EN/UK key parity: 3 extra UK keys at HEAD; the archive.org http fixture) | nro: built (in the 0.14.408 build) | switch: pending — the row value, the picker and its sub-pages, a pick closes both pages, the footer L after leaving Settings, Off brings back the page turn, MTP/FTP toggles with the notification, Web Server offline.

## v0.14.406 — Marks: ZR+Y in every footer, square mark box, tap flips a mark, Delete for backups, Wi-Fi delete icons
Every Y "Invert" footer also shows ZR+Y Select all / none (added once in `Widget::SetAction`, footer-only); the Backups tab no longer says "Select all / none" on Y: Y now inverts the group under the cursor (behaviour change from v0.14.340, where Y selected all or none of the group), R2 + Y the whole list. `gfx::drawCheckbox` (tiles, extract tree, PopupList check lists) is a highlight_1 square outline with a filled inner square when marked, on an opaque backing; list rows keep `drawMarkedRow`. While marks exist a tap on any row flips its mark and the cursor stays (games, homebrew, saves, file browser, users, Wi-Fi, user backups/NAND/restore lists; not System Tools, not the cheat list). Saves → Backups → + has Delete (to the Trash, with the confirm box); Wi-Fi Delete selected / Delete network have the Delete icon. 1 new string in all languages.
host tests: quick green, i18n contract ok | nro: built (0.14.406, 12:44; also holds the uncommitted ownfoil.cpp, settings_internal.cpp, settings_kefir.cpp, system_tools_menu.cpp, web.cpp and tegra changes of the tree) | switch: pending — saves tiles: mark box look and contrast on artwork and in light themes; tap with marks toggles, without marks opens; Backups: Y inverts one group, ZR+Y all, + → Delete; footer width in the file browser with ZR+Y; Wi-Fi delete icons.

## v0.14.405 — Remove parental controls also stops NS Parental Control
When NS Parental Control is installed and on, Remove parental controls stops it now (`pmshellTerminateProgram`) and deletes its `flags/boot2.flag`; the files and limits stay, the message says so. Manage parental controls on a stopped install asks "Turn on": the flag is back and the module starts (`pmshellLaunchProgram`), or the box asks for a restart. A stop protects nothing (Module Manager, safe mode, a PC), so no PIN question. 3 new strings in all languages.
host tests: quick green, i18n contract ok | nro: built (0.14.405, 11:18; also holds the uncommitted ownfoil.cpp, settings_internal.cpp, settings_kefir.cpp, system_tools_menu.cpp browser and web.cpp changes of the tree) | switch: pending — Remove with NS Parental Control on: limits stop at once and after a restart; Manage → Turn on: limits work again without a restart (or after one).

## v0.14.404 — Remove parental controls works; Manage parental controls installs NS Parental Control
Tools → Maintenance → Remove parental controls (was "Coming soon") deletes the console's parental-control settings and the phone-app link at once, no question (`parental_controls.cpp`: pctl 1941 DeletePairing, 1043 DeleteSettings), then re-reads IsRestrictionEnabled for the message. New row Manage parental controls: explains NS Parental Control (github.com/TristanIsrael/NSParentalControl, sysmodule 4200000000003103 + Ultrahand overlay, own PIN A A A A), Download takes the latest release zip from the GitHub API and unpacks only the sysmodule folder and the overlay (`parental::MapZipEntry`), then asks for a restart; when installed it only shows how to open it. UK by hand, other languages by a translator subagent.
host tests: quick green, test_parental_zip_map 15 checks ok (full run: the EN/UK key parity check fails, 3 uk-only keys already at HEAD) | nro: built in 0.14.405 | switch: pending — Remove with a PIN set (HOME settings ask no PIN after), with a phone-app link; Manage: download, restart, overlay Parental Control opens, a limit blocks a game; Manage again shows only the how-to.

## v0.14.403 — Kefir Updater tile shows the way to Tools → Updater, then leaves the list
A on the Kefir Updater tile (stub or a real kefir-updater.nro) no longer opens the Updater at once. `ui::UpdaterGuide` (first_run_hint.cpp, timeline in `ui/updater_guide_timeline.hpp`): the screen dims, the R hint in the footer is framed and pressed, the page slides to Tools with the Updater tile focused, the tile pulses three times and is pressed, then the Updater opens (about 3.3 s; A or B skips to the end). Then the stub leaves the list for good (`[homebrew] kefir_updater_hidden=1`); Options on the stub has `Remove` for the same without the animation. A real kefir-updater.nro is never deleted. Tools tile frames now come from `tools::Menu::TileFrame` (tour and guide).
host tests: quick green, test_updater_guide 22 checks ok | nro: built (0.14.403; may include the uncommitted ownfoil.cpp, settings_internal.cpp and settings_kefir.cpp changes of the tree) | switch: pending — A on Kefir Updater: R framed and pressed, slide to Tools, Updater tile pulses, Updater opens; back from it: Tools with Updater selected, the Apps tab has no Kefir Updater tile (also after a restart); A during the animation skips to the Updater; a fresh config: + on the tile → Remove hides it at once.

## v0.14.402 — MTP: the Games "Install to SD/NAND" folders take whole folders too
With Install folders in Games on, a folder dropped into `Install to SD` / `Install to NAND` works like on the Install drive (v0.14.401): every NSP/XCI/NSZ/XCZ inside installs to the folder's target, `<Mods>/<name [TID]>/...` files go to /atmosphere/contents/<TID>/ (replacing), other files are skipped, a lone non-game file is still refused. The parser now gives the whole path inside the install folder (`..` = Invalid); FsGameProxy remembers the created folders and classifies each file with `mtp::ClassifyInstallDrop`.
host tests: test_mtp_games_path 148 checks ok; full run has only the 2 old failures (EN/UK key parity, archive.org demo fixture) | nro: built from this code with label 0.14.401 (includes the uncommitted ownfoil.cpp change) | switch: pending — with Install folders in Games on: drop the `Злиті` folder into `Install to SD`: all games install to the microSD card, no error for Прочитай.txt, mods and cheats are back in /atmosphere/contents/<TID>/; drop a plain folder of NSPs into `Install to NAND`: they install to the system memory.

## v0.14.401 — MTP: a folder dropped on the Install drive installs; Games "Merged" gets a Mods folder
Install drive (`Install (NSP, XCI, NSZ, XCZ)`): folders are accepted (CreateDirectory was NotImplemented, so Explorer stopped at the first folder). Every NSP/XCI/NSZ/XCZ at any depth streams to the installer as before; other files inside a folder (Readme.txt) are accepted and discarded; a lone non-game file at the root is still refused. Files under `<Mods>/<name [TID]>/...` (Merged layout) or `<name [TID]>/<Mods>/...` (Separate layout; `Mods` or the locale's `Моди`) are written to `/atmosphere/contents/<TID>/...` on the SD card, replacing an existing file; the TID comes from the folder name, so the game need not be installed. Games drive: `Merged` (the root in the Compatible layout) has a `Mods` folder with one `<name [TID]>` folder per installed game that has /atmosphere/contents/<tid>; read, write, rename and delete work like the Separate `Mods` folders. Pure logic `mtp::ClassifyInstallDrop` / `ModsDropSdPath` / `TitleIdFromName` in mtp_games_path.hpp. Not done: the `Install to SD/NAND` folders of the Games drive (Install folders in Games on) still take single files only.
host tests: test_mtp_games_path 133 checks ok; full run has only the 2 old failures (EN/UK key parity, archive.org demo fixture) | nro: built at 18:39 from this code with label 0.14.399 (includes the then-uncommitted v0.14.400 keys code and the uncommitted ownfoil.cpp change) | switch: pending — check: (1) Games → Злиті shows `Моди` with your modded games, their romfs/exefs/cheats inside; (2) copy the whole `Злиті` folder to the PC: the NSPs and `Моди` both copy; (3) delete one mod file from the SD card, then drop that `Злиті` folder into the Install drive: every game installs one after another, no error for Прочитай.txt, the mod and cheat files are back in /atmosphere/contents/<TID>/ (your Ukrainian translation mods load in game); (4) drop one plain folder of NSPs: all install; (5) a single .txt at the Install drive root is still refused.

## v0.14.400 — keys check: firmware key generation from SystemVersion; DocsDemo skips the check
The start-up check of v0.14.399 took the key generation from exosphere (splGetConfig 65000). On Mariko that is the newest key Atmosphère knows (22 on firmware 20.5.0 and on 23.0.1 alike, per the console logs), so a healthy console would be asked to dump the keys on every start. Now the needed generation is the NCA key generation of SystemVersion 0100000000000809 (ncm, BuiltInSystem). DOCS_DEMO builds skip the check (the Eden fixture card has no keys). The dump hook in title_nsp (v0.14.399) is removed: parse_keys fails there only with the eTicket code, which the start-up check already reports, so the question came only from installs.
host tests: quick green | nro: built (same code, by the parallel session from this tree at 16:39, version label 0.14.399; the NRO has the new "[keys] firmware key gen" log line) | switch: pending (first: a healthy console shows no question, log "[keys] firmware key gen N: ... state 1"; then rename /switch/prod.keys: question at start, Yes → reboot, Lockpick dump, console boots, next Hub start says the keys are dumped; Not now → MTP Games readme starts with the keys note)

## v0.14.399 — keys check at start: "Dump the keys now?", result on the next start, MTP Games note
At start (before MTP/FTP) `keys_dump::CheckAtStartup` checks /switch/prod.keys: file present, current-firmware keys (master index from exosphere 65000), eTicket key fits this console, and SPL confirms the file's key area key on a probe block. No Atmosphère or a service error = Unknown, no message. Bad keys → one question per start (what breaks: game dumps, MTP Games, some installs) with [Not now | Yes, dump the keys]; Yes = the v0.14.369 hekate autokeys reboot plus marker /config/kefir/keys_dump_requested; the next start says "The keys are dumped..." or, if still bad, update Kefir/Lockpick and no second question. Dump failures with a keys result (title_nsp parse_keys) ask too. The MTP Games readme starts with a keys note while the keys are bad. 6 strings in all 26 languages (written by hand: the translate proxy was down); the old "Reboot and dump the keys?" string is gone.
host tests: test_keys_dump ok; full run has only the 2 old failures (EN/UK key parity, archive.org demo fixture) | nro: not built | switch: pending (healthy console: no question and log "[keys] ... state 1"; rename /switch/prod.keys: question at start, Yes → reboot, Lockpick dump, console boots, next Hub start says the keys are dumped; Not now → MTP Games readme starts with the keys note)

## v0.14.398 — PC Install (USB) no longer drops the first package
The review poll analysed new PC rows on a copy of the queue and then wrote the copy back; an "Install selected" pressed during that analysis lost its install flags, and the install loop only re-plans rows after the active one, so row 0 was skipped with no status to the PC (seen: Zelda TOTK, 1 of 21, PC report "not reached"). New rows are now analysed first and merged into the live queue under one lock. A ticked row that still does not install is logged ("[DBI] ticked but not in the install plan").
host tests: quick green | nro: built (with the uncommitted Ownfoil change in the tree), not sent | switch: pending (PC preset with unticked rows, press A right after connect: the first file installs; console log has no "ticked but not in the install plan")

## v0.14.397 — Saves wait for the running auto backup
Opening a saves list (Saves hub tiles, Tools → Saves, a game's Backup and restore) while the auto backup of changed saves runs now shows a wait box ("Auto backup of saves is running. Wait until it ends."); the list opens when the auto backup ends, B gives up. Before, a manual backup started then failed. New string in all 26 languages.
host tests: quick green; full run has 2 old failures, not from this change (EN/UK key parity 4324 vs 4327 at HEAD; demo http fixture archive.org/.../Best NES Games.zip/index is not JSON, unchanged since Oct 31) | nro: built (with the uncommitted Ownfoil empty-list text box fix in the tree), not sent: the console did not answer | switch: pending (start the Hub with changed saves, open Saves → Installed Games at once: the box waits, then the list opens; B closes the box)

## v0.14.396 — download progress no longer jumps back after a resumed retry
After a retry with Range resume libcurl reports only the rest of the file (dlnow from 0, dltotal = remainder; checked with libcurl 8.5 on the real 19.9 MB release NRO), so the Silent update header bar went 80% -> 0% -> 100% and back and forth on every retry. DownloadInternal now adds the bytes already on disk to both values before any OnProgress (Silent bar, ProgressBox, download jobs).
host tests: quick green | nro: built, sent to the console (nxlink) | switch: pending (Silent update on weak Wi-Fi: the bar only grows; log has "[CURL] download attempt N failed" when a retry happened)

## v0.14.395 — "What's new" (Y) in the Hub update prompts
Ask prompt: "<installed> -> <new>" line, rows [Skip this update | What's new] / [Later | Update]; Silent restart prompt: [What's new] / [Later | Restart Kefir Hub]. Y opens AboutBox in What's new mode: GitHub release notes of every release after the installed one up to the new one (releases?per_page=30, newest first, English); B returns to the prompt. OptionBox::SetExtra; auto_update::ReleaseNotesBetween (host test). i18n "What's new" in 26 languages.
host tests: quick green | nro: built, sent to the console (nxlink) | switch: pending (Ask prompt Y → notes → B back to the prompt; Silent restart prompt Y; D-pad between the rows; a range of several releases)

## v0.14.394 — save backup drops idle MTP Saves mounts first
A writable MTP mount of a save may lock the backup's read-only open; the backup now calls ReleaseSaveMounts() first (a save the PC has open stays locked). Note on the journal limit in WriteFile. Correction to v0.14.393: tests/run.sh has 2 failures that already fail at v0.14.392 (EN/UK key parity: 3 extra UK keys; archive.org demo fixture is HTML, not JSON); all other suites pass.
host tests: quick green; full: only the 2 old failures | nro: built (local compile check; release NRO from CI) | switch: pending (back up a save the PC browsed over MTP; a file larger than the save journal fails on the PC)

## v0.14.393 — MTP Saves drive is writable again
The Saves drive (decrypted saves) was read-only since v0.13.864. Saves now mount writable (read-only fallback when the open fails); create, write, resize, rename and delete inside a save commit at once; a write handle commits after close, and a failed commit shows "MTP: a save file was not written" on the console (the PC already got OK). Toggle renamed to "Show saves"; the old read-only label/description keys are replaced in all 26 languages.
host tests: pass except the old archive.org demo fixture (HTML instead of JSON, unrelated) | nro: built (local compile check; release NRO from CI) | switch: pending (copy a file into Saves/<game>/<user>, overwrite, rename, delete; start the game and see the change; running-game save is read-only)

## v0.14.392 — MTP Games: delete one update or DLC in a Separate game folder
Deleting an NSP inside Separate/<game> answered GeneralError (Windows: "device stopped responding"); it now removes only that component through title::DeleteComponent (as Game Details). Deleting an update also resets the launch-required version. Merged entry of the game is rebuilt.
host tests: pass (quick) | nro: built (local, sent by nxlink) | switch: pending (select UPD + DLC in Separate, delete, base stays and starts; Separate and Merged listings correct)

## v0.14.391 — Prelude-Nextendo v5.0.1 (robot)
Hosts +0/-0 lines, patch folders +0/-0.
host tests: pass (quick) | nro: built | switch: pending

## unreleased
chore: robot releases keep the released version and add an index (0.14.395 -> 0.14.395.1; a 4th number because the update check reads only numbers, "-1" would look like the same version); the version floor from dev is gone. Tests: sync contract robot_version, version_compare 4-part cases.
chore: branches dev (work) and master (released only). prelude-sync numbers its release one above master and dev, then merges master into dev (`tools/dev/merge_master.py`: higher version wins, both CHANGELOG entries kept, any other conflict stops); deploy skill moves master to dev. Merged the robot release 0.14.395 (Prelude v5.0.2) into the local branch with the script.
docs: drafts for Edit name and icon (v0.14.424, Games EN/UK) and the hbmenu copy question (v0.14.425, Getting started EN/UK); 2 coverage rows. Label check: my labels known (4 old unknown: [[WEB]], [[B]]); strict build aborts on the old [[WEB]] in settings.md. Shot games-edit-name-icon not taken (needs a DocsDemo build).
docs: L button on the main screen (v0.14.407) drafts on Settings › General, the main screen tabs and Getting started (EN, UK); coverage row. Label check 0 unknown, strict build OK; shot settings-l-button not taken (needs a DocsDemo build).
chore: prelude-sync clones the Prelude tag with git when the Forgejo archive download fails (HTTP 500 for v5.0.1 on 2026-11-15). Fallback run locally on v5.0.1: checks pass, only the tag changes.
docs: Homebrew (EN, UK) draft: back from an app on the same folder and row; apps that exit to HOME, HOME → Close and games end the Hub.
docs: Kefir Settings → Nextendo written out (EN, UK): account, switch on/off, page rows, files, Semi-stock warning, Status messages. Label check 0 unknown, strict build OK; shot kefir-settings-nextendo not taken.
docs: MTP shot markers and video 02 (script + subtitles) name the Games drive instead of the removed Install (NSP, XCI, NSZ, XCZ) drive.
docs: firmware shots retaken (confirm prompt in the UI language, the manual picker inside a dummy firmware folder from fixtures); shoot.ps1 turns the Hub log off for shots.
docs: drafts for DBI cache/save tars (install/usb), Update now moved to Updater → Apps (settings, updater); video 06 scenes 3-8 rewritten for the Updater tabs (re-record); guide site (switch-hub, kefir-hub) steps for the tabs.

## v0.14.390 — header: the title starts 40 px from the left edge, as the status block ends 40 px from the right
The version, title, counter and sub heading started at x=80, the clock/battery block ends at x=1240: the left margin was twice the right one. Now both are 40 px (title_x = SCREEN_WIDTH - bar_right). Docs shots show the old header until retaken.
host tests: pass (quick) · nro: built · switch: pending (look at the header).

## v0.14.389 — Users: a profile whose link status cannot be read can be unlinked
Seen after Nextendo was switched off: the profile showed "Link status unavailable", Link said "All user profiles are already linked." and Unlink said "No linked profiles to unlink.", so nothing could fix it. Unlink now takes such profiles too (rollback copy kept); Link says the status could not be read and to unlink first. New key in all 26 languages (translated by hand, proxy down); docs draft EN/UK.
host tests: pass (full, except two checks that fail at HEAD too: the archive.org http fixture; EN/UK parity, uk has 3 keys en lacks) · nro: not built · switch: pending (unlink the "Link status unavailable" profile after Nextendo off, then link again).

## v0.14.388 — 0.14.387 icon loader change reverted
A new icon made from 0.14.387 still hung after a game, and testers then found that after Zelda BotW, Mario Kart 8 or Mario Odyssey no application starts at all (other games too), while after Stardew Valley the Hub starts: the hang is not in the Hub or its loader. The hbl heap is back to nx-hbloader's rule (96 MiB kept only for automatic gameplay recording).
host tests: pass (quick) · nro: not built (hbl back to the 0.14.386 source) · switch: pending.

## v0.14.387 — icon loader leaves 96 MiB free, as sphaira does (test for the hang after a game)
The HOME icon of the Hub hangs on a black screen when it opens after a game (two testers; video capture off did not help); sphaira's own icon does not. The icon loader (hbl) took all application memory but 2 MiB since 0.13.528; now it always leaves 96 MiB free and no longer reads its nacp through ns. Only a NEW icon gets the new loader; existing icons are not remade yet.
host tests: not run (hbl is not host-tested) · nro: built (hbl exefs/main and owo.o rebuilt) · switch: pending (make a new icon, open it after a game).

## v0.14.386 — Nextendo: switching it on says that an account is needed
The hold-A box of Nextendo on emuMMC / on sysNAND adds, only when switching on: online play needs a free Nextendo account, sign up and sign in after the restart in Kefir Settings → Nextendo → Nextendo account. A hold-A box with a long text now shrinks the font to fit.
host tests: pass (quick, i18n/doc contracts); nro: built; switch: pending (switch Nextendo on: the box shows the account note; switch off: no note; the text fits the box)

## v0.14.385 — Back from an app: the Apps tab opens on the same folder and row (owner, 2026-11-14)
An app started from Apps returns to the Hub through the loader (checked on .69: a test NRO that returns after 3 s brings the Hub back in 0.6 s). The Hub now saves the folder and the app path before the launch (`homebrew/return_path`, `return_folder` in config.ini) and, at the first scan after the restart, opens that folder and puts the cursor on that app. Not fixable in the Hub: apps that exit to HOME themselves (`__nx_applet_exit_mode = 1`, DBI does this) and HOME → Close end the whole loader process; a game started from the Hub replaces it.
host tests: pass (--quick) | nro: built | switch: pending (launch an app from a folder and from the top level, exit it with its own Exit: the Hub returns on that row)

## v0.14.384 — Auto backup page: skip fresh backups, upload, size limit, excluded games
Saves → Auto backup is a page: the switch, Auto-sync after backup (shared), Upload auto backups, Size limit, Excluded games (game + All/Account/Device, `/config/kefir/autobackup_exclude.txt`). A save with a fresh manual backup is not copied again; device saves are copied too. Upload uses the save sync location and deletes the older auto copy there; a failed upload is not retried.
host tests: pass (quick, test_save_auto_backup_state, i18n/doc contracts); nro: built; switch: pending (page, add/remove game, upload to WebDAV, size limit).

## v0.14.383 — Auto backup: fixed badge with two bars, one copy per save
The minimized badge of a job with an overall count (the auto backup) has a fixed size: game name, "N / M", the bar of the current save and the bar of all. The auto backup first finds the changed saves, then copies them; the new automatic copy replaces the old one (deleted, not moved to the Trash). Setting text changed, "Older automatic save copies" removed, all 26 languages; docs drafts.
host tests: pass (quick + i18n contract + doc labels + docs draft contract) · nro: built (ReleaseWithInstall) · switch: pending — badge size stays fixed, two bars, N / M; one auto copy per save.

## v0.14.382 — Auto backup: an empty save keeps the last copy
When a changed save is empty now (a game wiped it), the auto backup keeps its last automatic copy in /dumps and does not move it to the Trash.
host tests: pass (quick) · nro: built (ReleaseWithInstall) · switch: pending — with 0.14.381.

## v0.14.381 — Trash, action journal, auto backup of changed saves
Deleted save backups (Delete, Delete older backups, Delete backups), deleted or replaced profile packs, Delete user (a profile pack and a copy of every save first) and Clean system junk → Saves of removed users (a copy first) go to `/config/kefir/trash` instead of being erased. Tools → Trash lists them with Restore, Delete forever (hold A) and Empty the Trash; items go after 30 days or, oldest first, below 1 GB free. Every delete and restore is written to `/config/kefir/actions.log`. On each Hub start a background badge copies the saves whose commit id changed (`/config/kefir/autobackup.txt`, option Saves → Auto backup of changed saves, on); the older automatic copy goes to the Trash; stops below 2 GB free; an MTP/network install stops it and starts. 19 new strings, all 26 languages; docs drafts (saves, users, system-tools EN/UK); guide backup-saves. Not covered: file browser, MTP, FTP, web deletes, NAND backups, homebrew.
host tests: pass (quick incl. test_trash, test_save_auto_backup_state + i18n contract + doc labels) · nro: built (ReleaseWithInstall) · switch: pending — trash restore of a backup and of a deleted user's saves, Empty the Trash, first auto backup run time, MTP install during auto backup.

## v0.14.380 — Delete user: backups first, warning, hold A last; backup offer before Unlink
Users → Delete user asks first about the profiles backup and the saves backup, then shows the hold-A confirm; a skipped backup puts "Warning: there is no backup..." on top of it. Unlink Nintendo Account first offers the profiles backup (it keeps the link). 1 new string, all 26 languages; docs drafts (users EN/UK); guide: Nextendo and link-account warnings.
host tests: pass (quick + i18n contract) · nro: built (ReleaseWithInstall) · switch: pending — Delete user order and warning; Unlink offers the backup.

## v0.14.379 — Nextendo account: QR to the sign-up form, Sign in switches Nextendo on
The QR code goes straight to nextendo.network/register (the form walks through the account, the console link and the first game). Sign in while Nextendo is off on the emuMMC offers Switch on: Kefir Hub stores the setting, writes the files and restarts; after the restart the link reminder leads back to Sign in. No patch for the firmware, sysNAND without Semi-stock and Semi-stock get a box with the reason (Semi-stock keeps its own warning). 2 new strings and "Switch on" back, all 26 languages; docs drafts.
host tests: pass (quick + i18n contract + doc labels + docs draft contract) · nro: built (ReleaseWithInstall) · switch: pending — Switch on from Sign in, one restart, then Sign in opens the Nextendo link screen.

## v0.14.378 — MTP: the Install drive is back by default; "Install folders in Games" is an option
The drive `Install (NSP, XCI, NSZ, XCZ)` returns with Show Install folder and Install folder name; there Install location decides. New option Install folders in Games (off): on, the Games drive gets Install to SD / Install to NAND and the Install drive is hidden. 2 new strings + 5 restored, all 26 languages; docs drafts (install/mtp, sharing).
host tests: pass (quick + i18n contract) · nro: built (DocsDemo) · switch: pending — Install drive installs; the option moves the folders to Games and hides the drive.

## v0.14.376 — Updater → Apps: the Software link apps and the RetroArch nightly
UAModDownloader, UAPlay, ModCD and SimpleModDownloader come from one list (GITHUB_APPS) for Tools → Software and Updater → Apps; the Updater checks their GitHub release tag (only for the apps on the card) and downloads the same nro. RetroArch: the Hub records the nightly's Last-Modified on install; the Updater compares it with a HEAD of the buildbot archive and shows build dates.
host tests: pass (quick), nro: built (DocsDemo), switch: pending

## v0.14.375 — Nextendo account: sign-up QR and Sign in
Kefir Settings → Nextendo has a "Nextendo account" row; it and the reminder's "Link through Nextendo" open one box: a QR code to wiki.nextendo.network/setup/create-account, Later and Sign in. Sign in (Nextendo on for this boot only) opens the user selector, then the console's own account link screen (psel EnsureNetworkServiceAccountAvailable); a linked profile is told to unlink first; a failed open shows the System Settings steps. The v0.14.373 unlink-on-switch-on flow (Profiles for Nextendo) is removed. 7 strings in all 26 languages; docs stay drafts until a console test.
host tests: pass (quick + i18n contract + doc labels + docs draft contract) · nro: built (ReleaseWithInstall) · switch: pending — Sign in opens the Nextendo link screen; already-linked profile box; QR scans to the sign-up page.

## v0.14.374 — Software: UAPlay for the Ukrainian language
Tools → Software has UAPlay (Ukrainian films and series, github.com/Small182/UAPlay-nx) after UAModDownloader, shown only with the Ukrainian Hub language; downloads to /switch/UAPlay.nro (the path its NSP forwarder starts), icon from the NRO. Docs drafts EN/UK; shot software-list not retaken.
host tests: pass (quick + i18n contract), nro: built (DocsDemo), switch: pending

## v0.14.373 — Nextendo account linking: QR to sign-up, profile choice on switch-on
Startup link reminder: the Minus button is now "Link through Nextendo" (a box with a QR code to nextendo.network/register and the three account steps); "Don't remind again" moved behind Later. Switching on Nextendo on emuMMC first shows the account steps with the QR; with linked profiles it offers "Profiles for Nextendo" (PopupMultiSelect), then switches Nextendo on, unlinks the ticked profiles and restarts once. `CreateQrImage` (web.cpp) is public now. 8 strings in all 26 languages; docs drafts (users, kefir-settings), shots users-nextendo-guide and kefir-settings-nextendo-account [USER]. Nextendo links are not told apart from donor links yet. With Nextendo active the reminder's default button is "Link through Nextendo" (one A press no longer links donors), and the ntp thread makes one DNS query for accounts.nintendo.com at launch so DNS-MITM loads the hosts file before a System Settings link (as Prelude-Nextendo does). Nothing ticked in the list = Nextendo is only switched on.
- host tests: pass (full run: only the older DocsDemo http fixture `Best NES Games.zip/index` fails; docs draft contract ok; strict docs build ok) · nro: built (ReleaseWithInstall) · switch: pending — reminder → Link through Nextendo shows the QR box; Later → Don't remind again; Nextendo switch-on with/without linked profiles, unlink + one restart, then System Settings link with a Nextendo account.

## v0.14.372 — install counter counts only the ticked packages
The screensaver and the transfer page show "package N / M" over the packages the queue installs, not over every file of the PC list (34 files with one ticked read "1/34"; now "1/1"). Bar and time left already used the ticked packages only.
- host tests: pass (quick) · nro: built (DocsDemo) · switch: pending — PC install with part of the list ticked: counter M = ticked count.

## v0.14.371 — Updater → Apps: one Kefir Hub row
Started as /hbmenu.nro, the Hub row now points at /hbmenu.nro (0.14.370), so a leftover /switch copy named "Kefir Hub" is skipped instead of shown as a second row.
host tests: pass (quick) · nro: DocsDemo built · switch: pending (Updater → Apps with a stale /switch/kefir-hub copy shows one Hub row)

## v0.14.370 — self-update replaces the started file; app delete with its folder works
Update target = the file the Hub was started from (`InstallDestinationFor`): started as /hbmenu.nro it updates /hbmenu.nro and no longer prefers or creates /switch/kefir-hub/kefir-hub.nro (the update then ran from there). Homebrew → Delete with folder called the stdio `fs::DeleteDirectoryRecursively` stub (always 0xFFFF, "Delete failed!" after the .nro was already gone); it now uses the native SD call.
host tests: pass (quick; test_auto_update_asset covers the destination) · nro: DocsDemo built · switch: pending (update started from /hbmenu.nro writes nothing to /switch; delete an app with its folder)

## v0.14.369 — keys error offers "Reboot and dump the keys?"
Every install path ends in `yati::InstallFromCollections`; a keys result (missing NCA key area, title KEK, master key, eTicket device key) arms one question, shown after the error box closes and the install stops (MTP/FTP: 5 s quiet). Reboot deletes `/config/autokeys.bin`, so Kefir's hekate (patch 0001 autokeys) runs Lockpick_RCM on the next autoboot and boots on; no Lockpick_RCM.bin or `/config/autokeys.disable` → a message, no reboot. Not the reboot-to-payload path: its fallback (payload.bin swap / hekate_ipl.ini autoboot) has no restore and would start Lockpick on every boot. `keys_dump.hpp` + host test; 4 strings in all 26 languages; docs draft install/index#problems, shot install-keys-dump [USER].
host tests: pass (full run: only the older DocsDemo http fixture `Best NES Games.zip/index` fails) · nro: DocsDemo built · switch: pending (key dump through hekate autokeys, MTP once after the batch)

## v0.14.368 — Games list: Nextendo "Online N" badge
Installed games that Nextendo Network supports get a green Online badge with the current player count (grid, list, details cover), only while Nextendo is in use on this boot. Counts from nextendo.network/api/online-counts in the background, at most once a minute, 15 s timeout, last good counts kept; no request while Nextendo is off. Parser `nextendo_online.hpp` + host test; "Online" in all 26 languages; docs drafts (games, kefir-settings) + shot marker games-online-badge.
host tests: pass (quick; the full run fails only on the older EN/UK key parity check, 3 stale uk.json keys) · nro: DocsDemo built · switch: pending (badge on a console with Nextendo on, count updates, no badge with Nextendo off; console shot games-online-badge)

## v0.14.367 — install screen: three rows, labelled package numbers, header keeps free / total
Header EmuNAND/microSD always show free / total (an install no longer replaces it). Install rows: queue (package, overall, installed, failed); average speed + remaining (game / queue); game title left with fixed-width "Written" / "Package size" on the right, no NCA name. Top bar = current game. Docs rows text + 4 shots retaken.
host tests: pass (quick) · nro: built (DocsDemo) · switch: pending

## v0.14.366 — build fix
homebrew_scan.cpp: enum and int mixed in a conditional (-Werror=extra) in the v0.14.365 folder fingerprint.
host tests: pass (quick) · nro: built · switch: pending

## v0.14.365 — Homebrew menu refreshes after files change elsewhere (file manager, MTP, FTP, HTTP)
On return to the Apps tab and every 5 s while it is open, the menu lists the scanned folders (no .nro opened) and rescans when an .nro was added, deleted, renamed or replaced.
host tests: pass (quick) · nro: not built · switch: pending (delete an app in the file manager → back to Apps; MTP/FTP delete while Apps is open; no scroll stutter every 5 s)

## v0.14.364 — the 53 new strings translated in every language; docs drafts for the Updater tabs and the Software menu
Translations written by Claude subagents (the i18n proxy was down); stale doc labels fixed (battery, emulators). Merged origin/master (Prelude-Nextendo v5.0.0).
host tests: pass (quick) · i18n contract: pass · doc labels: 0 unknown · docs site: built en+uk · shots: updater-main/-changelog/-apps, software-list (en, uk) · nro: built · switch: pending

## v0.14.363 — DBI installs a game's cache and user save from the PC (Just Dance offline mod)
New queue files `<game> - <option> <TID>.kefir-cache.tar` / `.kefir-save.tar`: the Hub creates or grows the game's cache storages (`.kefir/sizes`) and the user save, writes with journal commits; the account is asked once, the queue goes on and the save waits at the end.
host tests: pass · nro: built · switch: pending (Just Dance 2025 cache 0…8 + OfflineSaveNx.txt, account pick with 2 users)

## v0.14.362 — Kefir tab status lines; Software menu: translated title, UAModDownloader for Ukrainian only, app icons
The Kefir tab shows the state ("You have the latest Kefir installed"), then Available and Installed on their own lines in one size, and a hint to scroll the changelog down. The Software menu title is translated; UAModDownloader shows only with the Ukrainian Hub language; UAModDownloader, ModCD and SimpleModDownloader show their own NRO icons (romfs:/theme/*.jpg) instead of the download arrow.
host tests: pass · nro: built · switch: pending (Kefir tab lines, Software title, icons, UAModDownloader with uk only)

## v0.14.360 — the Kefir changelog in the Updater scrolls by finger drag
KefirChangelogBox moves the text with a touch drag (AboutBox pattern), clamped like the buttons; a tap on the button still installs.
host tests: pass · nro: built · switch: pending (drag up/down, tap on the end button)

## v0.14.359 — the Vietnamese font and the Kefir Updater icon load from romfs
Both were read while romfs was not mounted (Hub mounts it only around reads); now each read has its own romfsInit/romfsExit.
host tests: pass · nro: built · switch: pending (Vietnamese letters, Kefir Updater tile icon)

## v0.14.358 — Vietnamese letters through a fallback font
The shared fonts have no Vietnamese letters (ế, ệ, ơ, ư...); `romfs:/fonts/vietnamese.ttf` (a 9 KB Lato subset, OFL) is a fallback of the standard font.
host tests: see build log · nro: built · switch: pending (Vietnamese UI text shows all letters)

## v0.14.357 — Kefir Updater tile: icon through the theme loader, the hint wraps in two lines
- Tile icon loads with `nvgCreateImage("romfs:/theme/kefir_updater.jpg")` (the theme icon path) and logs a failure; in the detailed grid "Run to update Kefir" wraps over the author and version lines instead of scrolling.
- host tests: pass (quick), nro: built, switch: pending (tile icon, two-line hint)

## v0.14.356 — Updater Apps tab: Kefir Hub, DBI and every Homebrew app with its newest version; A updates
- Apps tab: Kefir Hub from its GitHub release (progress box in every auto-update mode, job state on the row), DBI from DBIPatcher with the language on the card (recorded in `/switch/DBI/translation.lang` on install; asked once when no record), other apps from the App Store sources matched by nro path. Settings → Auto-update loses "Update now". Kefir Updater tile: Kefir icon, "Run to update Kefir", no file name or "Removed". Kefir page button 420×64.
- host tests: pass (quick + test_kefir_apps_state), nro: built, switch: pending (Apps tab rows/updates, DBI language kept, Hub update from the tab, tile, button)

## v0.14.355 — the Updater has tabs: Kefir (its changelog as a page, the button at the end) and Firmware
- Kefir tab: the version on offer and whether it is an update, the changelog in the page, and Install/Update/Reinstall at the end of the text; A before the end shows a notice to read to the end. L/R or a tap switch tabs. Firmware tab: the firmware list without section headers. The Hub deletes `/config/kefir/safemode_notice.flag` (hekate 0013 writes it on a safe-mode boot, the Ultrahand on-boot block shows and deletes it).
- host tests: pass (quick), nro: built, switch: pending (tabs, Kefir page scroll/button/notice, firmware list, install from the page)

## v0.14.354 — the first-run peek at Tools is the real page slide, without the green edge line
- Owner (0.14.353): swipe and tour look right; the peek drew a green line between the pages that a real swipe does not have. The line is gone, so the peek looks the same as a swipe.
- host tests: pass (quick), nro: built, switch: pending (the peek)

## v0.14.353 — main screen ↔ Tools swipe follows the finger; Tools tour frames each tile; Kefir Updater tile opens the Updater
- Main screen: a sideways drag moves the page with the finger and eases to the nearer page on release (a fifth of the way is enough); R / L and a tap on the new page dots slide too. After the first "press R" hint the page peeks at Tools once. First-start page shows the Hub icon.
- Tools first run: a 4-step tour (Game Tools, Updater, Software, Tools) with a spotlight frame around each tile, not one big popup (owner: the 0.14.352 frame filled the tile). Ownfoil left Software (it lives in Game Tools).
- The Kefir Updater stub tile keeps its icon and name and opens the Hub Updater, no popup; the page title is "Updater"; "Latest Kefir: unknown" offline says "Connect to the internet". In Kefir safe mode (exosphere config item 65014) the Hub asks once per start to update Kefir. NTP time sync also writes hekate's `nyx.ini` timeoffset (`hekate_clock.hpp`, test `test_hekate_clock.cpp`).
- host tests: pass (quick), nro: built, switch: pending (swipe, tour frame, safe-mode notice, hekate clock; tour and dots seen working in 0.14.352)

## v0.14.351 — battery transfer: the notice and the confirm box say to hold R and open the Album
- Console check of 0.14.350 (owner, 2026-11-12): the whole way worked. emuMMC → Semi-stock on → sysMMC → match → Semi-stock off → emuMMC. After it `/config/semistock` holds only `restore.te`, `emummc.ini` has `enabled=1`, `exosphere.ini` has `blank_prodinfo_sysmmc=1`, `Return_to_emuMMC.te` and `/config/ultrahand/romfs` are gone, `hop_to=0`.
- Owner: "open Kefir Hub" is not enough, the user may never reach it: in the sysMMC there is no Kefir Hub icon on the HOME Menu. On Kefir the Album alone opens the album: the Hub starts only with R held while the Album opens (`override_key=R` in atmosphere/config/override_config.ini), and the first wording missed that (owner). For a hop to the sysMMC the boot notice (Ultrahand) now says "hold R and open the Album. Keep R held until Kefir Hub starts", and the confirm box adds the same line. For a hop to the emuMMC the notice adds "No icon? Hold R, open the Album, keep R held until Kefir Hub starts."
- A failed match in the other MMC now offers the way back too (before: only "try again", with no word that Semi-stock was on).
- host tests: pass (quick), nro: built, switch: pending (the new texts; the file steps are verified)

## v0.14.350 — battery transfer: the Hub turns Semi-stock on by itself for the sysMMC and off on the way back
- Owner (2026-11-11): after 0.14.349 A on step 4 still ended in "turn Semi-stock on yourself". Now `hop::PickWay` (battery_hop.hpp) chooses the way into the other MMC: to the sysMMC with `emummc.ini enabled=1` and Kefir's `/config/semistock/restore.te` on the card → Semi-stock on; to the emuMMC with both `/config/semistock/*.bkp` → Semi-stock off; anything else → the hekate entry code as before (it cannot run today: the `[api]` / `[hekate-payload-api]` marker mismatch is still open).
- `SemiStockOn` / `SemiStockOff` (battery_hop.cpp) leave the card exactly as Kefir's "Semi-Stock Status" package does (same backups, `Return_to_emuMMC.te`, `lyt` and Nextendo stash), so the package, the TegraExplorer script and the Hub can undo each other. "On" saves and size-checks the backups and the rescue script before anything live changes, moves the Nextendo patches and `lyt` away, writes `blank_prodinfo_sysmmc=0` and `enabled=0` last, and puts everything back on any failure. "Off" restores the two ini files first (and forces `enabled=1`), then moves the stash back. The restart is a plain reboot (hekate autoboot → Atmosphere → emummc.ini).
- The confirm boxes say that Semi-stock gets turned on / off; "Stay here" in the sysMMC says how to end Semi-stock later. When the card is switched but the console does not restart, the hop state stays and the box says to restart by hand.
- host tests: pass (quick), nro: built, switch: pending — check on the console: A on step 4 in the emuMMC → sysMMC starts, the Hub matches and offers the way back; "Restart" → emuMMC starts; `/emummc/emummc.ini` and `/exosphere.ini` equal to before; `/atmosphere/contents/0100000000001000/romfs/lyt` and the `nextendo_*` patch folders are back; `/config/semistock` holds only `restore.te`.

## v0.14.349 — battery transfer: the hop does not pick a stock hekate entry; first-run hint keeps the footer legend
- Owner's screenshot (2026-11-11, Kefir 929): step 4's A said "This hekate cannot start a payload for one boot". Two causes, none in hekate. (1) The Hub chose Kefir's "Full Stock" entry (fss0 + emummc_force_disable=1 + stock=1) for the sysMMC; with stock=1 hekate loads no Atmosphère kernel or modules, so the Hub cannot run there and the transfer could never end. `hop::FindEntry` now skips stock=1 entries, and the box says that hekate has no entry that starts Atmosphere in the sysMMC and to turn Semi-stock on (Kefir's way into the sysMMC: the Semi-Stock Status package) and open the Hub there.
- (2) Open, not changed: `isHekatePayloadApiSupported` (utils_reboot.cpp) wants the section `[hekate-payload-api]`, and Kefir's hekate writes `[api]` (payload_handoff.c), so the one-boot request path has never run on any console; every reboot to a payload uses the payload.bin swap. Turning it on changes TegraExplorer launches too and needs a console test first.
- First-run hint on the main screen (owner): the footer legend was gone and the frame's fill covered the R button. `HintBox` takes the page's footer row, draws all of it above the dim, and draws the frame before the button, around the drawn glyph and label.
- host tests: pass (quick), nro: built, switch: pending

## v0.14.348 — battery: a calibration page longer than the screen scrolls; the report lists only this calibration's switch-offs
- Owner's screenshot of the report on 0.14.346 (2026-11-11): the lines ran over the road map, over the footer and past the screen. `calib_ui::Page` had no limit: it now cuts its lines at its room (above the road map or the footer), scrolls with the d-pad or a stick, and shows a scroll bar when the lines do not fit.
- The report listed five switch-offs, three of them of older runs (2026-11-08, 11-09) named "Calibration cycle 1/2 (1/4)" to "(3/4)": since 0.14.338 it reads calib-log.csv.old too, and it never dropped the runs before the reset. It now keeps the switch-offs at or after `reset_at`.
- The calibration of 2026-11-10/11 ended: zero 3.086 V, FullCap 4686 mAh against 4667 mAh design, 4456 mAh counted by QH from cycle 2's switch-off (3.098 V, gauge 0 %) to full; both report checks passed. The chip learned the full by itself in both cycles.
- host tests: pass (quick), nro: built, switch: pending

## v0.14.347 — first-run hints: the main screen (R = Tools), Tools and Kefir Settings
- Three one-time hints for users who come from the old pack. Main screen: a dimmed frame around the **R** footer button, "Press R to open Tools." Tools: a list of its pages. Kefir Settings: where the old Ultrahand items are, and that DBI and the Homebrew App Store are in Tools → Software. Each hint closes with A or B and shows once (`hints` section in the config: `main_shown`, `tools_shown`, `kefir_settings_shown`).
- Hub Settings → General → "Show first-run hints again" clears the three flags.
- New: `sphaira/source/ui/first_run_hint.cpp` (`HintBox`, `hint::TakeFirst`, `hint::ResetAll`). Hints 2 and 3 reuse OptionBox. English and Ukrainian strings added; other languages follow the translator run.
- Docs: "First-run hints" section in `docs/site/en` and `docs/site/uk` getting-started (drafts).
- host tests: pass (tests/run.sh --quick); nro: built (WSL, ReleaseWithInstall); switch: pending (owner checks the three hints on a console, and the reset option).

## v0.14.346 — battery: the charge page says why it opens well over the percentage of the switch-off
- Owner's run on 0.14.338 (2026-11-11): cycle 2 switched off at 1 % (3.10 V, 23:07, the charger in with its input cut), and a minute after the power-on at 11:36 the page showed 19 %. Nothing was written: the gauge's own QH counter rose by 1826 (913 mAh, 19.3 % of 4732 mAh) between the last drain tick and the Hub's start, and the cell stood at 4.10 V under 2 A, as it did at 20 % the day before. The charge came in before the system started (the Hub's cut of the charger input does not hold where the Hub does not run).
- The charge page now says it in its status line when 3 % or more came in before its first sample (`ChargedOffNote`, battery_drain_sample.cpp): the amount in mAh and percent, "The console charges while the Hub does not run. That is expected and does not harm the calibration." `QhIn` (battery_calib_state.hpp) is the counter's difference, shared with the report's second capacity measure.
- Cycle 2's drain on 0.14.338: the sleep lock was taken (rc 0) and the console passed HOS's sleep voltage (psm state 1 at 3.19 V) awake with the charger in, then switched off by itself at about 3.10 V with the gauge at 0 - 1 %. The experiment of 0.14.335 holds.
- host tests: pass (quick), nro: built, switch: pending

## v0.14.345 — MTP: games install from the Games drive folders "Install to SD" / "Install to NAND"; the Install drive is gone
- `Games` root (every Dump format) lists `Install to SD` and `Install to NAND`; a NSP/NSZ/XCI/XCZ copied there streams to the background installer (`haze_game_proxy_install.cpp`, same callbacks as the microSD root drop) and the folder forces the target (`InstallQueuePath` / `InstallTargetFromPath` → `ConfigOverride::sd_card_install` in `RunInstall`). Storage `Install (NSP, XCI, NSZ, XCZ)`, its options `Show Install folder` / `Install folder name` and `FsInstallProxy` removed. microSD root drop unchanged (uses Install location). host tests: quick green, nro: not built, switch: pending (one drop of 19 games into Install to SD; one into Install to NAND).

## v0.14.344 — MTP Games drive: deleting a game removes it from the console; the drive is named "Games"
- `FsGameProxy::DeleteFile` (Merged / Forwarders NSP) and `DeleteDirectoryRecursively` (Separate game folder) call `DeleteApplicationKeepSave` (as the Games menu: content + record, saves stay) and drop the game from the drive caches. Single update/DLC files stay undeletable. Storage `Games (read-only)` → `Games`, toggle `Show Games` (all 26 languages). host tests: quick green, nro: built, switch: pending (delete 19 games, then one MTP drop of all 19).

## v0.14.343 — install names the system call it waits in; exit no longer waits forever for a stuck worker
- Hellblade (13.5 GB, MTP) stalled after `register'd all ncas`: one of ncm db Set/Commit, ns PushApplicationRecord, avm push never returned (UI fine). Now a `[yati] ...` line precedes each call. `TeardownWorker` waits 5 s for the install thread on exit, then leaves it (before: endless wait, the system killed the Hub). host tests: not run (libnx code), nro: built, switch: verified — Hellblade (retry), DOOM Eternal (33 GB), Dead Space 2 installed over MTP, the stall did not reproduce (each IPC < 70 ms). Open: the stuck v0.14.342 worker did not block exit (join passed in 0.3 s), so the stall was not an endless IPC on that thread.

## v0.14.342 — MTP install: the receive buffer has a hard cap (the Hub aborted mid-install)
- v0.14.342 on hardware: 16 games in a row over MTP, peak unread 32 MB, no "device stopped responding".
- Owner's report (2026-11-10): the Hub stopped during an MTP install and closed with an error. Log: `begin userAppExit` without `begin app exit` = abort() on a worker thread. Cause: `Stream::Push` accepted data after a 500 ms wait without limit, so the buffer grew by the USB-minus-SD rate (41 vs 35 MB/s measured: ~400 MB for a 2.8 GB game) until operator new failed. Now unread data stops at 32 MB (Push waits in 500 ms slices, fails the write after 15 s with no progress); the reserve (72 MB) covers the vector, so it never reallocates. `[Stream::Disable]` logs peak unread MB and hard waits per file. Trade-off: when the SD is slower, USB parks in short pulses (watch for "device stopped responding"). host tests: not run (libnx code), nro: built, switch: batch install of 18 games pending.

## v0.14.341 — screensaver: a finished install shows a full bar and 100 %
- Owner's report (2026-11-10): after an install the screensaver said "Finished" over an empty bar at 0 %. The finished session has reset its byte counters; the screensaver now draws the bar full and 100 % when the session is complete (also with errors; the Failed row stays). host tests: not run (draw code only), nro: not built, switch: pending.

## v0.14.340 — Backups tab: Y selects the group under the cursor, R2 + Y the whole list (in the footer)
- Owner's request (2026-11-10): Y on the Backups tab selected both the Kefir Hub and the DBI group. Now Y ([[Select all / none]]) marks all or none of the section under the cursor (by backup source); R2 + Y ([[Select all]]) marks the whole list and is shown in the footer (a display-only action). Other tabs keep Y = Invert. Docs drafts in docs/site/{en,uk}/saves.md. host tests: quick pass, nro: not built, switch: pending.

## v0.14.339 — batch restore: two backups of one save no longer stop it; no copy question when no save is on the console
- Owner's run on 0.14.337 (2026-11-10, one user, no saves): all games selected, Restore, 33 checks for 32 archives in /dumps, then "This user already gets another backup of this game..." in a loop. One game had a second backup in a DBI/JKSV/Checkpoint folder, and both went to the same slot. Now the newer backup is restored and the other is left out with a log line (`[RESTORE] ... two backups for one save`); the message and its i18n key are gone. The restore queue is logged (`[RESTORE] queue:`).
- The batch question (No / Without a copy / Restore) asks about a copy only when a save of the selected games is on the console; otherwise it is No / Restore. A new slot never gets a safety copy. host tests: pass (3 old fails: battery i18n keys, EN/UK parity, HTTP fixture), nro: not built, switch: pending.

## v0.14.338 — battery: a cycle is counted when the drain log turned over; an uncounted cycle says why and asks
- Owner's run on 0.14.335 (2026-11-10): cycle 1 drained to the switch-off (3.086 V), the zero was written, the charge ended at 19:05 with the chip's own learning (FullCap 0x2476 -> 0x24F9 = RepCap, RepSOC 100 %, the charger done), and the Hub said "This cycle was not counted... The log says why" in a toast, every time the cycle was opened. Cause: calib-log.csv passed 4 MB in the charge, the next open of the page kept it as .old and started a new file, and the cycle count read the new file only, so it found no switch-off. `ReadLog` (battery_calib.cpp, now shared with the report) reads the .old file and then the one in use.
- A charge that ends with no switch-off of its drain in the log opens a dialog (the reason, [[Back]] / [[Drain again]]) in place of the toast. A new drain of a cycle drops the capacity noted by an older charge of that cycle (`StartDrain`), or the next charge would end at the first 100 %.
- The forced full write is not needed on this console: the chip marked the full by itself.
- host tests: pass (quick), nro: built, switch: pending

## v0.14.337 — save restore: a bad backup is named and can be skipped; unaligned and empty saves restore; NACP v2 junk names
- Owner's restore of 2026-11-10 into a new emuMMC stopped on "Save slot sizing is invalid or unaligned." (Resident Evil 6: the console's own size 0x472bf, from the game's NACP) and "Invalid or corrupt save backup archive." (BioShock Remastered: the save holds only an empty "/BACKUP/" folder), with no game or file named and no way past it. Now the size is rounded up to 16 KiB (create, extend, archive and JKSV-folder checks), an archive with folders only is admitted, and the box says game + file + reason, logs `[RESTORE] ... rc=`, and in a bulk restore offers Skip / Stop. save_restore_route.cpp was 643 lines before this change (over the 600 limit).
- Two backups had binary junk as the game name (folders like /dumps/AJa2uEBT1Hhm...): a NACP v2 name read as v1 when it was longer than one letter. title::IsRawNacpName (broken UTF-8, control bytes, ≤1 letter) now triggers the v2 decode, re-reads such cache entries, and falls back to the title id. Host tests: pass (title_export_name; 3 old failures: 11 i18n keys missing from the battery work, EN/UK parity, an HTTP fixture) · nro: built · switch: pending.

## v0.14.336 — MTP: a copy to the PC obeys the PC's cancel; the copy box gets the screensaver
- Owner's log of 2026-11-10 (0.14.335): Explorer stopped a copy from "Games" with "There is insufficient disk space"; its class Cancel Request was read by the console only after the file ended (`setup packet: type=21 request=64`, both control stages timed out, 0xEA01), the next file hung, and six minutes later HOS's `usb` module aborted (fatal 2162-0002, report 01794321598_0100000000000006) and the console restarted. Cause: a send (console -> PC) waited for its bulk URB only, the control endpoint was watched on a receive alone. libhaze patch 26 (patch_libhaze_recover.cmake): the send waits for the setup event too, a Cancel / Device Reset Request retires the URB and ends the operation with no response phase. That the stale control stages caused the `usb` abort is a hypothesis, not proven.
- The log line "Transfer Finished" now carries "(aborted)" and the bytes sent.
- The detached transfer box (MTP copy, queue install, auto update) starts the screensaver after the blank timeout of the settings, as the install page does; Minus starts it at once. A box without input (minimised, a dialog over it) ends the screensaver (`ProgressBox::StopSaver`, called by `App::Update`).
- host tests: pass (quick), nro: built, switch: pending (copy a file to the PC, cancel it in Explorer: the box must close and the next copy must work; leave a copy idle for the blank timeout)

## v0.14.335 — battery drain: the page says that the console slept (not a cut-off) and asks to take the charger out near empty
- Owner's run on 0.14.332 (2026-11-10): the drain reached 3.19 V at 12:44, HOS put the console to sleep, took the Hub's cut of the charger input back (REG00 04) and charged for 28 minutes to 4.04 V; on wake the Hub logged "a sleep, the drain goes on", set the cut again and showed a toast the owner never saw, so the drain starting over looked like a missed cut-off. It was the second such sleep in one boot (also 2026-11-09 23:54), so "the low-voltage sleep fires once per boot" is wrong: it comes back after a charge. With the charger in, a drain can never reach the switch-off.
- The drain page now keeps a status line after such a sleep (`SleptNote`: the voltage, "not a switch-off, so the zero was not set", whether it charged, and "Take the charger out..." while the charger is in). Near empty the page asks to take the charger out now, or, on battery, says that the screen goes dark at about 3.2 V and POWER wakes the console. `OnSleptAwake` moved to battery_drain_sample.cpp (battery_drain.cpp was at 600 lines). A sleep in which the console charged also opens a dialog with the same text.
- Experiment: the drain page holds the applet sleep lock (`appletRequestToAcquireSleepLock`, released when the page closes) to see whether it holds HOS's low-battery sleep off; if it does, the drain reaches the real switch-off with the charger in. Unverified: the log line `sleep lock rc` and the next drain past 3.20 V tell.
- host tests: pass (quick), nro: built, switch: pending

## v0.14.334 — battery: the zero needs a boot after the cut-off line; a charge that ends below 100 % waits instead of a dead end
- Second review of the calibration flow. A cut-off line of the drain log is a real switch-off only when this boot began after it (`SwitchedOff`, battery_calib_log.hpp; used by `Resume` and by the zero's `ZeroCutoff`). Before, a Hub closed at a low battery and opened again on the charger in the same boot, or a drain page that saw the charger in the dock after 90 % of a cycle, wrote that line's voltage as the zero without any switch-off. The dialog for the dock case now says so ("The console has not switched off by itself in this drain...").
- End of the charge: the capacity is noted only when the charger ended the charge and the console shows 100 % (`Measure::Waits` otherwise). On 2026-11-06 the charger ended at a gauge 89 % and the chip never set FullCap = RepCap; with 0.14.320 - 0.14.333 that charge noted a stale FullCap, then the cycle count failed for the missing 100 % line ("This cycle was not counted") with no way on. The charge page now waits and says why; `LogLearning` (battery_write.cpp) logs VFSOC, RepSOC, RepCap, FullCap, FullCapNom, Current, AvgCurrent, FullSOCThr, ICHGTerm, dQacc, dPacc, QH and LearnCFG every two minutes near the top of the charge and when the charger ends it, so the next charge shows whether the chip marks the full by itself. If it does not, the forced full write is the owner's decision.
- psm's battery voltage state also goes to the drain log as a V line (`<time>,V,<state>,<mV>,<mA>`; no sample, no cut-off), since log.txt is cut at every Hub start.
- Known and left: a drain page left by closing the Hub at 3.40 V or lower, followed by a restart of the console for another reason, still reads as a cut-off; so does a low-battery sleep that ends in a forced power-off.
- host tests: pass (quick), nro: built, switch: pending

## v0.14.333 — battery: the restore from a backup restarts the capacity learning; psm's voltage state goes to the log
- Review of every gauge write after the QH0 fix. "Restore from the last backup" (`RestoreParams`, battery_write.cpp) wrote FullCap / FullCapNom and left dPacc / dQacc as they were (BDF's Y does the same), so the chip's next rest took FullCapNom back to the ratio of its old accumulators. It now writes dPacc = 200 % and dQacc = FullCapNom / 16 after the parameters, as HOS's own restore does (Atmosphere powctl `WriteInternalState`).
- Drain page: the saver that starts while the load is below 100 % gets the level's brightness at the next poll (`StartSaver`; it stayed at full brightness until the level changed). The drain logs psm's battery voltage state when it changes: HOS put the console to sleep at 3.20 V in five drains (once at a gauge 30 %) and let it pass awake once after a sleep in the same boot; the next drain's log tells which state does it. Docs draft: the sleep at about 3.2 V and the wake.
- host tests: pass (quick), nro: built, switch: pending

## v0.14.332 — battery reset: the chip learns the real capacity; the drain load goes down gradually
- Root cause of the 8069 mAh FullCap (and the 7370 / 7672 mAh before): the factory init wrote a second VFSOC read to QH0 (0x4C), copied from BDF. The chip learns FullCapNom from QH0 - QH at the next rest, so it counted 12944 mAh for a 2785 mAh drain (dQacc 0x0247 -> 0x0570, FullCapNom 4667 -> 8428 mAh before any charge). The init now writes QH (0x4D) there, as HOS boot does (`Src::Qh`, battery_init.hpp); the same drain then gives 4545 mAh. A calibration started before this build must be started again from the reset.
- Drain load (`battery_drain_load.hpp`, host-tested): no hard cut at 3.5 V under load (that was a real 22 %). The level follows the cell's rest voltage (voltage + current x 125 mOhm; the gauge showed 2 % and 38 % at the real 10 %): 100 % down to a real 10 %, 30 % at a real 1 %, 0 at the cut-off. CPU threads duty-cycle, GPU circles and brightness scale with it; `g_load` is the level, the drain log's load column too. The level is not latched: a console that charged in a sleep gets the full load and the white saver back.
- host tests: pass (quick), nro: built, switch: pending (reset + 2 cycles: FullCap near 4500 mAh; load chip 100 % -> 30 % -> Off below 3.55 V rest; white saver while the load is on).

## v0.14.331 — R2 + Y marks all or none in every X / Y list
- `marks::OnY` (ui/marks.hpp) is the one Y handler: Y inverts, hold R2 + Y marks every row, or clears the marks when all rows are marked (`marks::All`; R2 is read once, `marks::WholeList` in app.cpp). All 17 Y callers use it, popups, cheat list and archive tree included. The file browser's R2 + X (the same "all or none") moves to R2 + Y; X there only marks and steps on. Docs: getting-started, file-browser (EN, UK).
- host tests: pass (quick), nro: built, switch: pending (R2 + Y in the file browser, Homebrew, Choose games, cheat list, Extract Options).

## v0.14.330 — Tools: Chromium (experimental) starts Chromium NX
- New row [[Chromium (experimental)]] under [[Web browser]] (`chromium_nx.cpp`): Applet Mode shows the Title Mode help; Title Mode warns (experimental, full memory, ~430 MB first-start download), then downloads `/switch/chromium-nx/chromium-nx.nro` from github.com/shodowlo/chromium-nx latest release when missing and starts it; Chromium NX gets its own image and updates. i18n: 7 new keys, plus 57 keys that were missing from 24 languages. Docs: drafts in system-tools (EN, UK).
- host tests: i18n pass; run.sh FAILED on older checks (archive.org fixture, 6 doc labels), nro: built, switch: pending (Applet Mode block; warning; download + start; Chromium NX first start).

## v0.14.329 — cheat list, tick popups and the archive tree use the same X / Y marks
- `cheat_download_menu.cpp` (nx-cheats-db): X [[Select]] marks and steps on, Y [[Invert]], A [[Download]] the marked cheats or the one under the cursor (was A Toggle, X Select All, Y Download); the mark is drawn with `gfx::drawMarkedRow` (was "[X]"); CheatSlips [[Preview]] moves from X to R. `popup_multi_select.cpp` (Choose games / Choose files / Add-on content): X marks and steps on, Y inverts, A or B close (was A tick, X All, Y None); a tap marks the row; drawn with `drawMarkedRow`. `zip_extract_box.cpp`: X steps on; A on the tree goes to the extract rows (was a second toggle). Docs: cheats, console transfer, software (EN, UK).
- host tests: pass (quick), nro: built, switch: pending (cheat list X/Y/A; Choose games X/Y, tap; Extract Options X steps, A goes down).

## v0.14.328 — one X / Y selection handler for every list (`ui/marks.hpp`)
- New `sphaira/include/ui/marks.hpp`: Toggle (X marks and steps to the next row that takes a mark), Invert (Y), SetAll, Count, Marked, Targets (marked rows, else the cursor row). Homebrew, file browser, save menu, games, game components, DBI queue, system tools lists, Wi-Fi, users, backups, NAND library, restore lists, save picker and the image viewer now call it instead of their own loops. Behaviour now the same everywhere: X steps over rows that take no mark (folders, headers, failed DBI rows); Y clears such rows; game components' Y is [[Invert]] (was Select all) and X steps on; the image viewer keeps the picture on X. Left out: archive tree checkboxes (zip extract) and the cheat list (A toggles there).
- host tests: pass (quick, new test_marks), nro: built (labelled 0.14.327), switch: pending (X/Y in homebrew with folders, file browser files vs folders, game components, DBI queue).

## v0.14.327 — battery pages: the current is labelled "Into the battery" / "From the battery"
- The drain/charge page and the saver label the gauge's Current by its sign (the value stays without a sign); it is the cell's own current, the console's supply from the charger does not pass the sense resistor.
- host tests: not run (UI labels only), nro: built (labelled 0.14.326), switch: pending.

## v0.14.326 — ROM downloads: a one-set item opens its files; X moves on; A with marks asks
- `rom_download.cpp`: an item that is one set opens straight into its files; the [[Filter by words]] row only with more than one file; inside a set START says "Download the listed files one by one" and "Download the archive as one packed file" (was "Download all" / "Download the whole archive") and offers Keep / Remove the collection. `system_tools_menu.cpp`: X moves the cursor to the next row; A on a file while other files are marked asks: all marked or only this file; A on the filter row with marks opens the filter.
- host tests: pass (quick), nro: built, switch: pending (Perfect NES item opens its files; X then A on another file asks; START labels).

## v0.14.325 — PC Install (USB) question: once per cable connection, whatever the answer
- `app_usb.cpp`: the flag is set when either "A PC install app is waiting." question is shown, not only on "No". Before, PC Install (USB) → Back re-enabled MTP, DBI Backend dropped its marker again and the question came back with the cable still in. Unplug resets the flag again (v0.14.324's "until restart" is undone); the plug-in probe is skipped while the flag is set.
- host tests: pass (quick; app_usb.cpp is libnx-only, no host test), nro: not built, switch: pending (answer once, open and leave PC Install (USB) and the save menus: no second question; unplug and plug in: the question comes again).

## v0.14.324 — "No" to PC Install (USB) holds until Kefir Hub restarts
- `app_usb.cpp`: a "No" (or B) to either "A PC install app is waiting." question no longer resets on unplug; the plug-in install probe is skipped (MTP starts at once) and the backend's marker is removed without a question until the app restarts.
- host tests: pass (quick; app_usb.cpp is libnx-only, no host test), nro: not built, switch: pending (No → unplug → plug in again with DBI Backend running: no question, MTP starts).

## v0.14.323 — bulk save restore: one question, first; the check runs right before the restore
- The answer to [[Saves to restore: ]] (Restore / Without a copy) now goes with the restore as an argument (std::optional<bool> copy through StartRestore → RestoreBackupGroups → PromptBatchRestoreTargets → RestoreSaves → ShowRestoreConfirm), not as the member m_batch_restore_copy that was reset before the async "Checking backups..." box ended; so no second confirm after the check. A batch that shrinks to one save keeps the answer; "Restore for a specific user" with several saves asks the same question first.
- host tests: pass (quick), nro: not built, switch: pending (bulk restore with Restore and with Without a copy: no question after the check).

## v0.14.322 — one screensaver frame for every view: the inside is separate from the frame
- ui/saver_frame.hpp (FitSaverFrame) is the frame of every screensaver: the drifting, stick-moved centre and the rectangle kept whole on the panel. ui/screensaver_views.cpp is the inside: each view (transfer, battery calibration) gives its size (Measure) and draws in the rectangle it gets (Draw). screensaver.cpp keeps only what is the same for all: brightness, drift, stick, switch-on, the brightness note, the hint line; the brightness note now shows on the transfer saver too.
- host tests: pass (quick, new test_saver_frame), nro: built (0.14.322), switch: pending.

## v0.14.321 — screensaver block stays inside the screen on every side
- One rectangle per view (transfer: 840 px x the visible rows; battery: 660 x 335 px) is clamped to the panel with a 10 px margin; the stick offset gives back what the edge took, so it does not wind up. Before, the transfer view had no horizontal limit and went off the left and right edges.
- host tests: not run (UI only), nro: not built, switch: pending.

## v0.14.320 — battery calibration: only the zero is written; a sleep is never a cut-off
- A sleep (S line) is never a cut-off: Cutoffs() skips the gap before an S line, the drain page goes on (no tail, no marker cut_mv). The zero = the last drain line before a real switch-off. The full battery writes nothing in cycle 1 either (WriteFactoryFull and PlanCounters removed): the reset set the factory capacity, the chip learns its own; FullCap is noted for the report.
- host tests: pass, nro: built (before the bump, the binary says 0.14.319), switch: pending.

## v0.14.319 — battery calibration: a sleep with a charge is not a cut-off; no 1 % on a charged cell
- 2026-11-09: the drain slept at 3.20 V (gauge 0 %), charged on USB to 4.19 V, and the Hub wrote the zero with the counters at 1 %. Now such a sleep starts the drain over (new drain time, no zero); WriteZero writes 1 % only at ≤ 3.70 V (zero::CountersAtOnePercent).
- host tests: pass, nro: not built, switch: pending. i18n: en + uk only (translation proxy was down).

## v0.14.318 — Add to / Remove from Nintendo Switch Online (LayeredFS overlay) in the ROM list and file manager
- Writes the ROM, covers and an edited lclassics.titlesdb to /atmosphere/contents/<NSO tid>/romfs; only entries the Hub added can be removed. N64 without a tested config is experimental and warns.
- host tests: pass, nro: built, switch: pending (RomFS read needs prod.keys; covers, SNES sfromsig, GBA, Genesis PNG, Virtual Boy and N64 untested on a console).

## unreleased
- docs: NSO mod format specs (docs/dev/NSO-*.md): NES/SNES, Genesis/GB/GBA, N64/Virtual Boy, cover xtx; proven on PC against existing mods, nothing run on a console.
- chore: NSO core (sphaira/include/nso/*.hpp): ROM wrapping, titlesdb editor, entries, add/remove plan, xtx; host tests pass; not wired into the UI, nothing run on a console.
- docs: SaltyNX research and translation-repack metadata design.

## v0.14.317 — game facts appear live; Get RetroArch / Get Tico rows; Add to RetroArch/Tico in the file manager
- The pane refreshes its facts when the download ends (no cursor move); the labels are translated on the UI thread. Emulators page: rows Get RetroArch / Get Tico (only when the emulator is missing) open the Homebrew App Store, B returns to the page. File manager: Add to RetroArch / Tico in /roms/<console> on the SD.
- host tests: pass (quick); nro: built; switch: pending. NSO (Cave) not done: closed Windows tool, mods are LayeredFS romfs + lclassics.titlesdb JSON + converted ROM + xtx.z cover.

## v0.14.316 — ROM list: game facts, 1 GB cover cache, full-screen cover, Add to RetroArch / Tico
- Pane shows year, publisher, players, genre (libretro metadat, cached in /config/kefir/cache/meta); cover cache capped at 1 GB (oldest first); RIGHT then A shows the cover full screen; START: Add to RetroArch (.lpl playlist + cover in thumbnails) and Add to Tico (cover only). No game description: no free source. Review fixes: unreadable playlist is never overwritten, facts also fetched when the cover is cached.
- host tests: pass (quick); nro: built; switch: pending (RetroArch playlist + cover, Tico cover folder, fullscreen, facts after the first fetch)

## v0.14.315 — the Ultrahand boot notice "open Kefir Hub" closes when the Hub opens
- The Hub writes /config/ultrahand/notifications/kefir.dismiss at start (account_restore::DismissShownReopenHint); Kefir's Ultrahand (fork: libultrahand branch kefir-dismiss c1e570a, Ultrahand 91b09072, also a libnx 4.12 build fix) checks once a second, fades the notice named "kefir" and deletes the file; a new notice deletes a stale one. ovlmenu.ovl rebuilt into _kefir/kefir/switch/.overlays.
- host tests: not run (no logic in tests); nro: built (0.14.315); switch: pending (needs the new ovlmenu.ovl on the card: boot after a cut-off, open the Hub, the notice fades)

## v0.14.314 — battery: the zero accepts 2.80 V; a failed zero drains again; the zero page goes on to the charge in 10 s
- Owner run 2026-11-08: the first cut-off fell under 3.00 V (2990 mV read at the restart, load off below 3.5 V), WriteZero refused it and sent the user to the steps. zero::MIN_MV 3000 → 2800; every "zero not written" box ends with "OK starts the drain again." and OK starts the drain (DrainAgain); "Empty battery is now 0 %" does Go on by itself after 10 s (cu::Page::AutoA, a button press cancels).
- The Ultrahand boot notice cannot be closed from the Hub: Ultrahand has no command for a shown notice (duration 0 = until tapped). host tests: battery pass, quick run fails in test_rom_library.cpp (another session's work); nro: not built; switch: pending (a zero refused → OK drains; the zero page counts 10 → charge)

## v0.14.313 — build fix
- filebrowser_assoc.cpp: GetNewPath was a Menu method, now fs::AppendPath in the free loader. Build was clean after it (the 0.14.312 build is the first one with the cover search).
- host tests: pass (quick), nro: built (0.14.313 not rebuilt), switch: pending

## v0.14.312 — ROM lists: the cover is found by a loose name; A on a downloaded game starts it in an emulator; screensaver stays on the panel
- Cover: the file name "Aladdin (U).smc" now finds "Aladdin (USA)" on thumbnails.libretro.com (box art, else screenshot) by its words and region; the server's name list is kept per system. "On the card" list: A opens the emulators (file browser list), the pane shows the cover; delete stays on START. Also: transfer box shadow + dim, MTP write refreshes Homebrew, screensaver block clamped to the panel.
- host tests: pass (quick), nro: not built, switch: pending (cover for old-style names; A starts the game; shadow/dim look)

## v0.14.311 — battery: the report checks the capacity and the zero; Tools > Battery shows before / now
- Report: the QH charge from cycle 2's cut-off to full (marker qh_cap2) against the learned FullCap (within 7 %, less the cut-off %), and the gauge at cycle 2's cut-off (≤ 3 % = the zero is right). Both passed: a low capacity is real wear. Ledger "good" = report::Good (no AboveFactory, no 20 % inconsistency, no failed check).
- Start calibration saves calib-before.cal; Tools > Battery gets "Before the calibration (date) / now": capacity, cycles, the nine model values. host tests: pass (quick), nro: not built, switch: pending (cycle 2 log "QH counted N"; report "The checks"; before / now after a new start)

## v0.14.311 — ROM file lists: a pane with the game's screenshot and facts
- Collection and archive file lists show on the right the libretro-thumbnails screenshot of the game under the cursor (NES, SNES, N64, GB, GBC, GBA, Genesis, Master System, Game Gear), the size, the system and the folder. The screenshot loads after the cursor rests 0.5 s (PreviewPane::DWELL_MS) and is cached in /config/kefir/cache/thumbs/.
- host tests: pass (quick), nro: built, switch: pending (does a screenshot appear after a pause; do names without a match show "No screenshot")

## v0.14.310 — ROM file lists: wide name column, one filter cell, A downloads the marked files
- File lists of a collection and of an archive give the name 80 % of the row; the filter is one cell; A with marked rows downloads them; "Keep the collection" has a description.
- host tests: pass (quick), nro: not built, switch: pending (speed of a single file out of a zip is archive.org's: not changed)

## v0.14.309 — Add a collection: no ticks, Back returns one step, an item opens without being saved
- The console and way lists are menu-style (no tick on the first row); B in the way list reopens the console list. A result row opens the item's files at once; saving is "Keep the collection" in the options ("Remove" only for saved ones).
- host tests: not run, nro: not built, switch: pending (Add a collection > SNES > Popular > a set > A: files open, nothing saved; B goes back)

## v0.14.309 — battery drain: the minimum starts below 3.5 V, not 3.2 V
- SOFT_MV 3200 → 3500: the full load and brightness above 3.5 V under load, no load and brightness 0.01 below it; the status line and the docs drafts say 3.5 V. host tests: pass (quick), nro: not built, switch: pending

## v0.14.308 — battery drain: full load and brightness down to 3.2 V, a manual restart is not a cut-off
- Every drain (calibration and plain) runs at the full load and the full brightness (HIZ cut with the charger in, bright saver) until 3.2 V under load; only below it the load goes off and the brightness goes to 0.01. The 35 % gentle mode, the 3.3 V "your brightness" mode and the tail's minimum are gone.
- A new boot with no low line in the drain log (a restart by hand at 69 %) no longer counts as a cut-off: the drain goes on at the full load. host tests: pass (quick), nro: not built, switch: pending (calibration drain shows load Maximum and brightness 100 % above 3.2 V; log "[Battery] ... mV under load" only near 3.2 V)

## unreleased
- docs: drafts for the report checks and the Tools > Battery before / now section (v0.14.311).
- docs: battery calibration drafts: the drain is full load and brightness down to 3.2 V (v0.14.308).
- docs: drafts for Settings > Screensaver > "Screen type" (v0.14.307) on the EN and UK settings pages.
- Game names from a NACP v2 (Zelda BotW showed "E"): The title cache took its own language entry from the raw NACP, which in v2 is junk; Hub now writes the decoded name into the copy it caches, also tries v2 when ns gives a one-letter name, and reloads a cached one-letter name. host tests: pass (quick), nro: not built, switch: pending (Games: BotW tile shows the full name; log has "[nacp v2] decoded name" for 01007EF00011E000 on the first launch)
- Phase Z paused until hacBrewPackLZ 1.5.0: "Compress on install" code parked in scratch/hbp-phase2/ (it compressed mid-session, before an update arrived); dropped its stray CMake line.

## v0.14.307 — Settings > Screensaver: "Screen type" Auto / OLED / LCD
Auto is the hardware type (Switch OLED only); OLED or LCD is for an aftermarket panel the Hub cannot see. It decides the lit drain saver and the screensaver's brightness (App::IsOledModel).
host tests: pass (quick), nro: not built, switch: pending (Auto shows "(OLED)"/"(LCD)", OLED on an LCD console lights the drain saver)

## v0.14.306 — Battery calibration: the lit drain saver is for an OLED only, near white; an LCD gets full brightness
The drain under load starts the saver as the readout page at full brightness whatever the blank mode (Dim / backlight off drained less). Only an OLED (Aula, by the hardware type) gets the lit background, now near white (HSL lightness 0.9, every subpixel at 80 %+) in drifting tints, with the readout drawn dark on it, no plate. Aftermarket OLED panels are not detected (Exosphère keeps the panel id).
host tests: pass (quick), nro: not built, switch: pending (OLED: near-white moving tints, dark readout; LCD: black saver at 100 % brightness)

## v0.14.305 — Battery calibration: the drain's screensaver lights every pixel in drifting colours
On an OLED a black saver drew almost no power. Under load (on battery, not the tail or the charge) the saver is now a full-screen two-hue gradient, a hue turn in two minutes, so nothing burns in; the readout sits on a dark plate.
host tests: pass (quick), nro: not built, switch: pending (OLED drain: bright moving colours, readout legible; charge and tail stay black)

## v0.14.304 — Battery drain: the CPU / GPU load is a live chart from the right edge, its names are not translated
The load lines keep a fixed step from the right edge, so the first minute no longer squeezes to the left; voltage, power and temperature still keep the whole drain. The chart says "CPU / GPU", the legend "CPU-1", "CPU-2", "CPU-3", "GPU" in every language (owner: short, no rescale); the keys Core, CPU, GPU, "CPU / GPU load" are gone.
host tests: pass (quick), nro: not built, switch: pending (load chart scrolls right to left from the first second)

## v0.14.303 — Battery calibration: a full battery is also a high cell that takes no current on the charger
HOS does not leave the charger's CHRG_STAT at 11: the charge ended at 23:28 (4.2 V, 0 mA, 100 %) and the page still waited at 10:45. Full = CHRG_STAT done, or a cell at 4.15 V+ with |avg current| under 50 mA and the charger in.
host tests: pass (quick), nro: not built, switch: pending (cycle 1 charge ends by itself at the top, cycle 2 drain follows)

## v0.14.302 — Battery calibration: the charge page gives the charger input back, a zero near empty keeps the chip's %
The drain page's input cut stayed on under the charge page (HizTick renewed it): the battery drained there, "charger disconnected", arrow down (v0.14.301). The zero writes the counters at 1 % only when the chip says more than 10 % (5 % after the sleep goes on from 5 %).
host tests: pass (quick), nro: not built, switch: pending (charge page after the zero: voltage rises, arrow up, green; zero at 5 % keeps 5 %)

## v0.14.301 — The install queue never waits for a question; a Resolve page after the queue
DBI queue (USB, local, Install recursively): "Reinstall?", an update older than the console's and Ask-mode duplicates no longer show a box; the file goes to the end of the queue at once ("Asked after the queue"). After the queue the page "Skipped during the queue" lists one row per game (on the console / in the queue, A Change, X Resolve, B Skip all; default keeps the console), then the chosen files install without questions. MTP/FTP/web cannot defer: the box waits 10 s (now also for "Reinstall?", which waited forever). test_update_choice drives whole queues through the page.
host tests: pass (quick; full: same 3 failures as before — en/uk parity 2 old uk keys, http fixture, 6 old doc labels), nro: not built (build stopped by the user), switch: pending (Resolve page look and buttons, USB queue with a deferred file)

## v0.14.300 — Several updates of one game: the queue order, the 10 s question and the console check are host-tested
The queue order (DeferQueue), the question timeout (UpdateAskStep), the queue decision (ResolveQueuedUpdate) and the USB live-queue index moved from dbi_local/dbi_usb/dbi_session/dbi_internal into update_choice.hpp; behaviour unchanged. test_update_choice runs whole queues with a fake console: v3+v6 both orders, Ask with a pick, no answer then answers at the end, the only older update deferred then yes/no, all older than the console, MTP no answer, one update from the DBI Backend.
host tests: pass (quick), nro: built (checkpoint with these sources), switch: pending (not needed for these cases)

## v0.14.299 — Games: "Send to another console" in the list menu and in Game Actions
Select games, press + (or one game's Game Actions) → "Send to another console" → USB cable / Wi-Fi; the existing Console Transfer send runs with these games (no "Choose games" step). The receiver still opens Console Transfer → Receive games (plan E.2 popup-on-receiver not done).
host tests: pass (quick), nro: not built, switch: pending (two consoles, USB-C cable: sender enumerates as host and waits, receiver installs base + update + DLC; Wi-Fi path)

## v0.14.298 — Battery drain: the CPU / GPU load chart scrolls (the last minute), not the whole drain
The other charts still keep the whole drain.
host tests: pass (quick), nro: not built, switch: pending (load chart scrolls left, power/voltage/temperature charts unchanged)

## v0.14.297 — Several updates of one game: the newest installs, a question no longer stops the queue
Settings > Install > "Several updates of one game" (Newest, default / Ask; `update_choice.hpp`, test_update_choice). Newest: of the ticked updates of one game in a DBI queue (USB, local, Install recursively) only the highest version from the file name installs; the old order rule (last file alphabetically wins) is gone. Ask: each asks until one is picked. An older update than the console's that is the only one of its game is asked about in both modes (translations need it). Questions wait 10 s, then the file moves to the end of the queue and the next one starts; at the end the Hub waits. MTP/FTP/web: 10 s, then the console's newer update stays and the box closes. Fix: a stream session reused the first Reinstall answer for every later file.
host tests: pass (quick), nro: built (checkpoint, no fixes needed), switch: pending (local queue v3+v6, Ask mode, older-only update + no answer -> deferred, MTP older update + no answer; USB live queue with a deferred file)

## v0.14.296 — Restore of several saves asks first, then scans the backups
"Saves to restore: N" (No / Without a copy / Restore) comes right after the Restore choice; the backup scan runs after the answer and the restore starts without a second question (a user picker on the way still asks again at the end).
host tests: pass (quick), nro: not built, switch: pending (several saves: question before the wait, no second question)

## v0.14.295 — Battery calibration: the zero sets the counters to 1 %, a battery charged in the sleep ends the drain, charging is green
The zero writes V_empty and the counters at 1 % (the chip said 91 % at a 3.18 V cut-off). HOS sleeps at the empty battery and the charger input opens in the sleep: a voltage 0.4 V+ higher after the gap ends the drain (zero from the voltage before the sleep, then the charge) instead of a second tail drain from 97 %. The charge level is green and its ripple runs up (also on the screensaver).
host tests: pass (quick), nro: not built, switch: pending (zero -> 1 %, sleep at the cut-off on the charger, charge colour)

## v0.14.294 — Battery calibration: the "zero" page is "Empty battery is now 0 %" and starts the charge by itself when the charger goes in
The page names the cycle (1/2) and the step; the old text about measuring the capacity and the report is gone. i18n also carries translations of keys another session added (game compression).
host tests: pass (quick), nro: not built, switch: pending (zero page -> plug the charger -> the charge page opens by itself)

## v0.14.293 — Game Actions > "Compress game" (hacBrewPackLZ engine): estimate the saving, then LZ4-compress the installed game
Engine built from hacBrewPackLZ v1.4.2 (pin b32546855b; was wrongly noted as 1.4.3) as a static lib (sphaira/cmake/hbp, bridge in source/hbp_bridge.cpp); a power cut mid-compress is finished or undone at start-up. Needs FW 12.0.0+, sigpatches, prod.keys; official updates no longer install over a compressed game. License: the author agreed to relicense (GPL-2.0-only upstream, change pending).
host tests: pass (quick), nro: built before the bridge moved to source/, not rebuilt since, switch: pending (estimate, compress, play, power-cut recovery)

## v0.14.292 — Battery calibration: cycle 2 is a required step again (drain and charge, nothing written), then the report
Cycle 1 no longer jumps to the report; pages say "Calibration cycle 1/2" and "2/2"; charge texts say the charger ends the charge (no more "measures the capacity"). A marker already at Report stays there: Actions > Check runs the same cycle 2.
host tests: pass (quick), nro: not built, switch: pending (cycle 1 -> cycle 2 -> report on the console)

## v0.14.291 — Updater tags and DBI download text translated, DBI menu has a Languages header
INSTALL/UPDATE/DOWNGRADE, section names KEFIR/FIRMWARE/OTHER and "Downloading DBI..." go through i18n (en+uk); the DBI language list starts under a "Languages" header instead of a blank gap.
host tests: pass (--quick), nro: not built, switch: pending (check Updater and DBI screens in uk)

## v0.14.290 — Battery calibration writes only facts: zero = cut-off V_empty, full = charger done → factory capacity, cycle 2 writes nothing
No measured capacity is written (a 7066 of 4667 mAh FullCap came from counters set by a QH difference); FullCap never above factory; "larger battery" verdict replaced by "above factory = wrong gauge value"; Battery type lists LiPo and LiHV.
host tests: pass (quick), nro: not built, switch: pending (calibration cycle 1+2, battery type menu, report on a console with FullCap above factory)

## v0.14.289 — RAR via UnRAR (solid RAR4, RAR5, split sets), multi-volume archives, clear archive errors
Archives: .rar goes through UnRAR 7.3.2 (browse, extract, install from inside); 7z/tar split sets (.001, .partN, .r00) open from any part; errors say what is wrong (damaged, missing part, unreadable drive, out of memory, encrypted, solid). LICENSE: UnRAR is not GPL-compatible, decision pending.
host tests: pass (quick + rar fixtures); nro: built; switch: pending (open/copy/install from solid RAR4, RAR5, split sets).

## v0.14.288 — Updater stays without Kefir and offers INSTALL instead of UPDATE; only Kefir Settings is hidden
Without /switch/kefir-updater/version the Kefir pack row is tagged INSTALL and the firmware prompt button says Install.
host tests: not run, nro: not built, switch: pending

## v0.14.287 — README refreshed (current screenshots, 26 languages, not Kefir-only); Updater and Kefir Settings hidden when Kefir is not installed
Tools tab hides both items when `/switch/kefir-updater/version` is missing. update-docs skill and AGENTS.md now include README.md.
host tests: not run, nro: not built, switch: pending (Tools tab on a console without Kefir)

## v0.14.287 — rar / 7z / tar open like a folder; install from inside an archive
New FsArchive (libarchive) next to FsZip on a shared FsVirtualTree; files are read straight from the archive (no unpack), NSP/XCI install as a forward-only stream, install dialog warns it is slower than a plain file.
host tests: not run, nro: built, switch: pending (open a rar, copy a file out, install an NSP from a rar)

## v0.14.286 — archive extraction errors say what is wrong
Rar/7z/zip extraction now reports: unsupported or multi-part archive, damaged archive, drive read failure, out of memory (4 new codes, plain text in 26 languages, no support link).
host tests: pass (--quick), nro: not built, switch: pending

## v0.14.286 — Battery calibration step 5: one button "Transfer now" (hekate hop into the other system, Ultrahand notice there, wizard ends by itself)
The transfer page no longer tells the user to switch systems by hand; after the match in the other system the marker is set to Finished.
host tests: not run (i18n contract: pass), nro: not built, switch: pending (hop + Ultrahand notice need a console test)

## v0.14.285 — Battery charge page: tells the user to leave the page open (the Hub measures the capacity itself at full)
The old text said to come back at 100 %, but the Hub already measures by itself while the page is open; en/uk edited by hand, the other languages by translate.py.
host tests: not run (i18n contract: pass), nro: not built, switch: pending

## v0.14.287 (origin robot, merged in v0.14.364) — Prelude-Nextendo v5.0.0 (robot)
Hosts +0/-0 lines, patch folders +0/-0.
host tests: pass (quick) | nro: built | switch: pending

## v0.14.286 (origin robot, merged in v0.14.364) — Prelude-Nextendo v4.0.21 (robot)
Hosts +0/-0 lines, patch folders +0/-0.
host tests: pass (quick) | nro: built | switch: pending

## v0.14.285 (origin robot, merged in v0.14.364) — Prelude-Nextendo v4.0.19 (robot)
Hosts +0/-0 lines, patch folders +0/-0.
host tests: pass (quick) | nro: built | switch: pending

## v0.14.284 — i18n: the 43 missing strings (battery calibration, Nextendo) translated in every language
Filled by tools/i18n-translate for the release; the deployment i18n contract passes. Verification: host tests: not run, nro: built, switch: pending.

## v0.14.283 — Saves: no crash with many selected backups; tab switching keeps the backup cache
The "crash" after Backups > Y > START was deko3d aborting when one frame's draw calls overflowed nanovg's 128 KiB command buffer (a full grid of selected tiles). `cmake/patch_nanovg.cmake` gives the command buffer an add-memory callback that takes more chunks from the data pool on demand (freed after the next fence wait), so there is no fixed limit. `OnFocusGained` no longer drops the backup cache; backup, restore, sync and "open in file browser" drop it instead. Verification: host tests: pass (--quick), nro: built, switch: pending (192.168.50.22).

## v0.14.282 — Kefir Settings: USB 3.0 row gets the switch, the title is translated (UK "Налаштування Кефіра"); Nextendo Status row only when Nextendo cannot work
USB 3.0 uses `SettingsItem::tri` like the other toggles; `KefirSettingsMenu` title goes through i18n; a switch/lamp-only row reserves 90 px, not 224, so descriptions stop wrapping early; Nextendo Status shows only with no ssl patch or mode Other. The owner's backup-restore crash (Saves > Backups, Y, START) is not fixed: no crash report and the crash session log was overwritten. Verification: host tests: pass (--quick), nro: not built, switch: pending.

## v0.14.281 — Kefir Settings: toggle rows show a tri-state switch, the Nextendo Status row shows a lamp (owner, 2026-10-31)
Every `MakeKefirToggle` row draws a rounded switch (knob right + green = on, left + red = off, middle + grey = waits for a choice, only when a row sets `KefirSetting::pending`), with a short slide; Status uses a green/red/grey lamp (`SettingsItem::tri`/`lamp`, drawn by `DrawSettingsIndicator` in both draw sites). Docs drafts on EN/UK kefir-settings. Verification: host tests: pass (new test_settings_switch; the one CRLF-checkout failure test_nand_archive_contract is a worktree artefact), i18n contract: pass, nro: built, switch: pending (look at the switch, the slide and the lamp on the console).

## v0.14.280 — Nextendo off in the Hub no longer undoes the Prelude app (owner, 2026-11-03)
The Hub hosts file now ends with `# managed by Kefir Hub`. A Nextendo file without it (the Prelude app, or a Hub before this version) is `Foreign`: with Nextendo off the Hub leaves it, the PRODINFO key and the DNS keys alone (before, every Hub start deleted it, set `blank_prodinfo_emummc=1` and the DNS defaults, so Prelude seemed not to switch); with Nextendo on the Hub writes over it with no backup. The one-time "keep on" check runs only when no choice is stored (`OptionBase::IsStored`), so a stored "off" stays off.
host tests: pass (--quick) | nro: not built | switch: pending (Hub off + Prelude in Nextendo mode: restart, start the Hub, emummc.txt and blank_prodinfo_emummc=0 stay)

## v0.14.279 — Battery calibration: one cycle
Reset, one cycle (drain to the cut-off, the zero, charge until the cell takes no more current, the capacity measured), report, transfer: four steps instead of five. A second cycle only taught the chip. Actions has Check the calibration: one more cycle after the report, which then shows the gauge's percent at the switch-off. A marker left in cycle 2 without a cycle-1 capacity finishes that cycle and goes to the report. Texts no longer say to wait for 100 %. host tests: pass (quick; the known CRLF nand-archive failure) | nro: not built | switch: pending

## v0.14.278 — Battery calibration: the charge ends only when the capacity is measured; 99 % while current still flows
On 2026-11-03 cycle 2 began at 4.195 V with 1 A still going in: the console's early 100 % plus a charger out for a moment ended the charge, and cycle 1 kept no capacity. Now the charge page goes on only after the measure (on the charger, the taper), a cycle counts only with its capacity, and the big battery shows 99 % while the battery takes over 100 mA. host tests: pass (quick; the known CRLF nand-archive failure) | nro: not built | switch: pending

## v0.14.277 — Battery drawing: waves and an arrow
The big battery of the drain page and of the screensaver has a wavy level edge that ripples up while charging and down while draining, and an arrow (up: charging, down: draining) set from the live current. The approximate sign before the percent is gone. host tests: not run (drawing) | nro: not built | switch: pending

## v0.14.276 — Battery drain page: the status text no longer runs over the Load and Brightness chips
The status of the drain with the cut input is two lines instead of five; the chips and the figures under the status move down by its height (24 px at most). The reset page says the percent right after the reset comes from the voltage and can be too high while the charger charges. host tests: not run (layout and texts) | nro: not built | switch: pending

## v0.14.275 — Battery calibration: the charge page waits for the current to fall before it calls the battery full; audit fixes
At 100 % shown with the current still flowing, the battery stays blue and the page says the Hub waits for the current to fall, measures the capacity and goes on by itself. Audit: a cut-off is 3.40 V at most (was 3.50); a gauge with two different capacities is not a good calibration for the other systems; a charge that did not count its cycle opens the steps instead of the same drain again; a start without the charger after the cut-off clears drain_started; the old align offer stays quiet during a calibration; after a gauge restart the zero writes V_empty only. host tests: pass (--quick) | nro: not built | switch: pending

## v0.14.274 — Nextendo: switching it on writes the patch files (owner, 2026-11-02)
`InstallPatches` read `romfs:/nextendo/sd/` without mounting the romfs, so switching Nextendo on failed with "path not found" (0x202) and the start-up install failed silently: hosts and PRODINFO were set, the patches were not. It now mounts the romfs around the copy.
host tests: not run (libnx code) | nro: not built | switch: pending (switch Nextendo off and on: no error, `nextendo_*` folders appear)

## v0.14.273 — Battery calibration: the texts agree with the drain that leaves the charger in (the reset page, the intro, the step list, the charge page no longer say to take the charger out)
The reset-done page, the intro, the cycle row and the full-charge notice now say the charger can stay in; the Hub cuts its input. The pages also say that the user opens Kefir Hub himself after the switch-off (only then the zero is written), that the console may need 10 to 15 minutes to start, and the screensaver time reads in seconds or minutes (30 sec, not 0:30 min). The road map is gone from the drain and charge page (it lay over the charts); the step pages keep it. The cut check reads the live battery current (the average still showed the old charge and set the cut again 11 times at the start). The cut is a lease of 3 s that the drain page renews every second; a watchdog thread gives the input back when the page is closed, covered or the Hub is in the background. While it is on, the header battery indicator and the screensaver show a charger that is not charging. host tests: pass (--quick) | nro: not built | switch: pending

## v0.14.272 — Calibration drain: below 3.3 V the load goes off and the user's screen comes back (owner, 2026-11-01)
The calibration's drain keeps the full load only down to 3.3 V under load (`SOFT_MV`, 5 polls in a row); then the CPU/GPU load is off for good and the brightness and auto-brightness go back to the user's own, so the console cuts off at a light load and the zero is a voltage near the battery's own (the last run cut off at 3.09 V under about 1 A). Log: `[Calib] <mV> under load: the load is off`. Not kept over a Hub restart: the load comes back until 3.3 V again.
host tests: pass (--quick) | nro: built (0.14.272) | switch: pending (a calibration drain: the load goes off at 3.3 V; the cut-off voltage in the zero)

## v0.14.271 — ROMS: downloaded files can be selected and deleted, the section is grouped by system; a new Network Tools icon (owner, 2026-11-01)
Emulators → ROMS is grouped by system (the console table's order): its collections, then `On the card` (`rom_files.*`) which opens the files in `/roms/<console>/` with a filter, X/Y marks, A on a file and START asking to delete (one file, the marked ones or all shown; a folder goes with its content; the question comes first). The Network Tools tile has a flat cyan icon in the style of the others (a globe and a download badge) instead of the dark one with text. Picking single ROMs out of a set was added in 0.14.252 (A on a set in a collection, X/Y, START).
host tests: pass (--quick) | nro: built (0.14.271) | switch: pending (delete a downloaded set; the system groups)

## v0.14.270 — Shops: an AeroFoil shop and an ordinary Tinfoil shop open from the Ownfoil page (owner, 2026-11-01)
When the server that answers is not an Ownfoil one, the Hub reads it as a shop (CyberFoil's way): `/api/remote/sections`, then `/api/shop/sections` (AeroFoil), else a legacy Tinfoil index at the address itself with the indexes of its `directories` (`utils/remote_shop_fetch.*`, pure helpers `remote_shop.hpp`, test `test_remote_shop`). The shop page lists nsp/nsz/xci/xcz files with a filter row, A installs one, X/Y mark several, START installs the marked or every file shown; every install goes through the install queue. Not yet: AeroFoil title details and screenshots, cheats, save sync, offline database.
host tests: pass (--quick) | nro: built (0.14.270) | switch: pending (add a Tinfoil shop and an AeroFoil server in Ownfoil; install a file)

## v0.14.269 — Leaving the Hub asks while an install runs or waits (owner, 2026-11-01)
`App::ConfirmExit` asks `Installs are still running. Exit anyway?` before the exits the user starts (Minus on the main screen, B on the main menu, B at the root of Homebrew) when the install queue is busy or a transfer runs; restarts and launches are not asked.
host tests: not run (UI only) | nro: built (0.14.269) | switch: pending (start an Ownfoil install, press B on the main menu)

## v0.14.268 — From upstream sphaira 1.0.9: an install queue for Ownfoil (owner, 2026-11-01)
Titles installed from Ownfoil go through `InstallQueue` (`ui/install_queue.*`): one install runs at a time as the app's transfer box (R3 puts it in the corner badge), the next ones wait and start by themselves; Options → `Install queue` lists them (remove a waiting one, cancel the running one, clear the finished). Built on our `App::PushTransfer`, not on upstream's `Detach` of the box. A finished or failed install reports from the queue (a failure in the badge is a notice with the code), and the Ownfoil catalog asks the console again.
host tests: pass (--quick) | nro: built (0.14.268) | switch: pending (install two titles in a row from Ownfoil; R3 during the first; cancel the running one)

## v0.14.267 — A cancelled MTP install fails instead of registering a broken game (2026-11-01)
When the PC cancelled an MTP copy mid-file, the install read thread took the empty read as the end of the NCA, so Hub registered the half-written NCAs, said `success!`, and the game failed to start from HOME. Now every NCA read must return the full size it asked for (`ThreadData::Read`, `Result_StreamUnexpectedEof`): the install fails, the placeholders are deleted, nothing is registered, and the notification says the source stopped sending data. The same check covers every install source (file, USB, HTTP, FTP, game card). No host test: the read path needs libnx.
host tests: pass (--quick) | nro: not built | switch: pending (cancel an MTP copy of an NSP halfway: no game on HOME, failure toast; then a full copy installs)

## v0.14.266 — From upstream sphaira 1.0.9: a save zip wrapped in one folder restores; Archive for games (owner, 2026-11-01)
A save backup zip that holds everything inside one folder (re-zipped by hand) is read and restored as if the folder was not there: only when the meta file is inside that folder and nothing lies outside it (macOS leftovers apart), so a save that really holds one folder is never changed (`save_zip_wrapper.hpp`, test `test_save_zip_wrapper`; the zip filter and the metadata reader share it, our own recovery zip stays on the plain filter). Games → Options → `Archive` removes the content of the selected games and keeps the record, icon and saves (`nsDeleteApplicationEntity`); an archived game shows a cloud on its icon and says so when launched; titles on a game card are left alone. Game Tools gets a `Shops` tile that opens the Ownfoil servers page (it was only in Install & Share and Software). Not taken: the per-game launch language (the game details page already has it).
host tests: pass (--quick) | nro: built (0.14.266) | switch: pending (restore a zip with a wrapper folder; Archive a small game, launch it, reinstall)

## v0.14.265 — Battery calibration: the report in plain words (capacity against the factory value, what it means, what to do), it opens by itself; bigger road map ticks
The report says how many percent the battery is below or above the factory capacity, Like new / Normal wear / Noticeably worn / Very low / Larger, with the reasons and the choices (start over, a new battery). The switch-offs are told in a sentence each. The report opens at the Hub start when both cycles are done, and right after the last charge. The road map's dots and ticks are twice as big. host tests: pass (--quick) | nro: not built | switch: pending

## v0.14.264 — Battery calibration: the drain runs with the charger left in (its input is cut), the cycle goes on by itself after the capacity is measured
The calibration's drain cuts the charger's input (bq24193 EN_HIZ) while the charger is plugged in; unplugged: the input is given back; plugged in again: cut again (set again when the plug reset the chip, or when the battery is charged all the same; log lines [Charge]). A full charge with a measured capacity goes on to the next step by itself, the charger may stay in. Not in a dock. host tests: pass (--quick) | nro: not built | switch: pending (the cut-off with the charger in; unplug and plug during the drain; the start after the switch-off)

## v0.14.263 — From upstream sphaira 1.0.9: Themezer empty search, WebDAV base path, GameCard export errors, error hints (owner, 2026-11-01)
Taken by hand (no merge): Themezer shows `Empty!` for a search with no result (page count 0 was an error); a WebDAV mount with a base path (`https://host/base`) no longer lists the folder as a child of itself, and an escaped base path is not encoded twice (`webdav_path.hpp`, test `test_webdav_path`); GameCard export reports errors, and the `Continue` callback of the trimmed-card question no longer captures the dead local `do_dump` by reference; the error box explains full storage, missing keys, an NCZ that fails to unpack and an empty card. Already ours: the MTP SendObject trailing-packet fix (libhaze cleanup patch), game export errors, USB error codes. Not taken: Ownfoil queue, game archiving, per-game language, save restore of a zip wrapped in a folder (our restore verifies and stages; needs its own change).
host tests: pass (--quick) | nro: built (0.14.263) | switch: pending (WebDAV mount with a base path; GameCard dump)

## v0.14.262 — Battery: the cut-off test with the charger's input cut (bq24193 EN_HIZ), hiz_cutoff.run -> hiz_cutoff.txt
At the next Hub start the drain page opens with the charger in but its input cut (REG00 bit 7), full load, until the console switches off. The page writes hiz_cutoff.txt every 5 s; the start after the switch-off logs REG00/REG05/REG08 (did the cut survive?) and puts the input back. The input is also put back when the page is left or the Hub closes. Tested before (0.14.261): the cut works, the battery gives about 1 A with the charger in. host tests: pass (--quick) | nro: built | switch: running its first night

## v0.14.261 — Battery: a diagnostic for the charger chip's input cut (bq24193 EN_HIZ), hiz_test.run -> hiz_test.txt
The test reads REG00..0A, cuts the input for 30 s under load, watches the battery current, puts REG00 back. Charging off through psm was tested on the console (v0.14.260): the battery does not give current with the charger in. host tests: not run (a diagnostic only) | nro: not built | switch: pending

## v0.14.260 — Battery: the capacity is measured whenever the Hub sees a full battery, not only on the charge page; Actions > Stop charging / Resume charging (psm)
The capacity measure runs at the Hub's start and on the charge page, with the charger in (CV tail) or out (cell still at 4.15 V or more). Charging off: a flag file, switched on again at the Hub's start and end. A diagnostic: /config/kefir/battery/charge_test.run makes the next Hub start run a test (charger in, charging off, load) and write charge_test.txt. host tests: pass (--quick; test_nand_archive_contract fails only on the CRLF script in the worktree) | nro: not built | switch: pending

## v0.14.259 — Battery calibration: the Hub measures the battery capacity itself (the charge from the cut-off to the full battery) and writes it as FullCap and FullCapNom
On the charge page, at the constant-voltage tail (4.19 V, 350 mA or less), QH minus the QH note of the cut-off becomes the capacity (50-125 % of the design, no gauge restart); backup first, counters to 100 %, this system's copy saved. The chip's own learned FullCapNom (137 % of the design on the owner's console) is no longer trusted. host tests: pass (--quick; test_nand_archive_contract fails only on the CRLF script in the worktree) | nro: not built | switch: pending (the log line [Cap]; FullCap and FullCapNom after a charge; does HOS keep the value after a reboot)

## v0.14.258 — Battery calibration: after the cut-off the Hub opens the charge page (it asks for the charger when it is out); Actions > Start the calibration over
No more slow drain after a switch-off on battery (the old tail mode stays only for an old marker). The intro and the drain page texts follow. Start over: backup, a fresh marker, step 1 (the reset) again. host tests: pass except test_nand_archive_contract (CRLF script in the worktree, not this change) | nro: not built | switch: pending

## v0.14.257 — Battery drain page: the GPU load grows to 100 %, the frame rate may fall (not below about 14 fps)
The circle count rises 2 per sample while nvgpu reads under 95 %, up to 80; a frame over 70 ms takes 2 back. host tests: not run, nro: not built, switch: pending (does the GPU chart reach 100 %, does the page stay usable)

## v0.14.256 — Battery drain page: voltage level with the battery, chips apart from the status text, the charts show the whole drain squashed into the width, the screensaver time in the text is the one from the settings
The chart history halves (neighbours merge) when a chart is full. Other languages show the English screensaver text until i18n-translate runs. host tests: not run, nro: not built, switch: pending

## v0.14.255 — Nextendo is off by default; it is used only after the user switches it on (owner, 2026-10-31)
`nextendo/emu_enabled` now defaults to off. A fresh Kefir Hub changes nothing on the card: no hosts file, no `nextendo_*` patches. A choice the user already stored in the config is never overwritten, and a card that already runs Nextendo (our hosts file is there) stays on: the first start stores "on" once (`nextendo/default_off_done`), so the update does not switch it off. The status help text and the docs say so; the new string is translated in 24 languages.
host tests: pass (--quick, i18n contract) | nro: not built | switch: pending (a fresh config shows Nextendo off; switch it on, restart, check hosts and patches; switch it off, check they go)

## v0.14.254 — X/Y selection: a filled row with a bar at the left, no checkbox; the drain page and its screensaver run at 60 fps (owner, 2026-10-31)
Battery drain page: the GPU load was 80 big gradient circles a frame, 125 ms a frame (log: `[frame] 7.8 fps` from the drain start), so the screensaver moved in steps with the left stick. The circle count now follows the frame time (starts at 8, drops on a slow frame, grows after 10 s of fast ones), so frames stay at 60 fps with the GPU as busy as before; the page animation runs by time, not by frame.
`gfx::drawMarkedRow` (the ROM file list look) replaces the left checkbox and the translucent tint in every list with X/Y select: File Browser, games/homebrew/saves/users list layout, Wi-Fi, users backups and restore lists, the DBI queue, game components, System Tools. Icon grids keep the tile checkbox; the extract tree keeps its checkboxes.
host tests: pass (--quick) | nro: built (0.14.254) | switch: pending (mark rows in the File Browser and the games list)

## v0.14.253 — 40MB Memory hides by the Atmosphère version; the Nextendo page reads in one line a row (owner, 2026-10-31)
Kefir Settings → `40MB Memory` shows only on firmware 20.0.0–22.x, or on 23.0.0+ with Atmosphère below 1.12.1 (read via spl 65000; it was the Kefir version file, which a 23.0.1 + AMS 1.12.1 console still failed). Nextendo: shorter descriptions (the ssl ID shows its first 16 digits), and `Required Notice: Copyright 2026 Nextendo Network` sits at the bottom of the page above the buttons instead of in the Release row.
host tests: pass (--quick) | nro: built (0.14.253) | switch: pending (23.0.1 + AMS 1.12.1: no 40MB row; Nextendo page)

## v0.14.252 — ROMS: a Filter by words row opens every file list, small sets open too (owner, 2026-10-31)
The first row of a collection's file list and of a set's inside is `Filter by words`: A types words, the list shows only the names that hold them (1000 rows at most; the filter reaches the rest), so a game is found among thousands, then picked with A, or X/Y for several, or START for all. A zip, 7z or rar opens into its games from 32 MB, or from 1 MB in an item of 20 archives or fewer; a catalogue of many small archives still downloads one game per A. The filter redraws the page from the list already read (no second request).
host tests: pass (--quick) | nro: built (0.14.252) | switch: pending (a real set: the filter, one game out of a zip, 7z and rar)

## v0.14.251 — Prelude-Nextendo v4.0.18 (robot)
Hosts +3/-0 lines, patch folders +1/-0.
host tests: pass (quick) | nro: built | switch: pending

## v0.14.251 — Emulators: Popular lists real sets, a second progress bar, the GitHub row is gone, Keep opens the files (owner, 2026-10-31)
`Popular on archive.org` now asks for the sets of the console only: its name in the title, the title calls it a set, a collection or a pack, no login-only items, no emulators, BIOS packs, 3DS CIAs or sets that name another system of the table (checked live on all 57 consoles). Typed search keeps the looser match and also skips login-only items. A download of several files has a second bar for the whole list, by bytes. The BIOS page no longer ends with a non-clickable `github.com/Abdess/retrobios` row. In `Add a collection`, choosing a set now saves it and opens its files at once (`Keep and open the collection`), where a set opens into its games.
host tests: pass (--quick) | nro: built (0.14.251) | switch: pending (the second bar on a BIOS download; Popular for NES, SNES, PSX, GC)

## v0.14.250 — battery calibration: a full battery is written as 100 %, a charge during the sleep is counted from the cut-off; the charge page is titled Battery charge (owner, 2026-10-31)
Console log of the night: the drain cut the console off at 3193 mV, it slept on the charger, and at 4200 mV / 276 mA (chip 99 %) the zero wrote 54 % from the QH difference since the Hub's start the evening before. Now a battery full by voltage and current (4.15 V or more, 600 mA or less) is written as 100 % (this is the part that gives 100 %: the counter formula divides by FullCapNom, which on this console is larger than FullCap, so even a perfect baseline stops near 76 %). The QH baseline is the drain page's last tick on battery, kept in the marker every 30 s and at a sleep gap, so a charge during a sleep or a switch-off is counted from the cut-off. On cycle 1's charge page only, a chip below 90 % with 4.19 V or more and an averaged current of 350 mA or less gets its counters set to 100 % once (repairs a console already at 54 %; cycle 2 is never touched). The header says `Battery charge` during the charge; the intro and the drain page say the console may not start for about 20 minutes on the charger.
host tests: pass (--quick) | nro: built (0.14.250) | switch: pending (cut-off, then the charger overnight: the log line `[Zero] ... (full)` and 100 % on waking; the 54 % console: the heal line `[Calib] full by voltage`; WriteFull itself is unverified on hardware)

## v0.14.249 — ROMS: single files out of a whole-set zip, 7z or rar; restricted items are refused with a warning (owner, 2026-10-31)
In a collection a zip, 7z or rar of 32 MB or more opens on **A** into the list of its files (archive.org's "View Archive" page, `<download url>/`); each file is served on its own, so one ROM is taken without the set. Rows: size, "on the card"; **X**/**Y** mark; START: download marked, all, `Filter by words`, `Download the whole archive`. Files go to `/roms/<console>/` by base name, a repeated name in a batch is skipped, only the size is checked. A restricted item (`access-restricted-item`) is refused with a warning in `Add a collection` and on opening a saved collection; files marked `private` are not listed; a 401/403 on the list shows the same warning.
host tests: pass (--quick) | nro: built (0.14.249) | switch: pending (a real 7z and rar item over Wi-Fi; a big list on the console)

## v0.14.248 — ROMS: a live catalogue, searched on archive.org (owner, 2026-10-31)
`Add a collection` → console → `Popular on archive.org` (the software items whose title or subject names the system, most downloaded first, 50 rows), `Search archive.org` (the same with the typed words, typed on the console or sent from a phone) or `Enter an item id`. A result row shows the title, the size, the download count and the id; **A** reads the item and offers `Keep the collection` as before. The query per console is a term list in `rom_library.hpp` (`Console::terms`, e.g. snes = `snes OR "super nintendo" OR "super famicom"`); `SearchQuery`/`SearchUrl` tested. The Hub still ships no item ids: the catalogue is archive.org's own search, sorted by its download counts.
host tests: pass (--quick) | nro: built (0.14.248) | switch: pending (search over Wi-Fi: the list, a row opens, Keep)

## v0.14.247 — Emulators → ROMS: archive.org collections into /roms/<console>/ (owner, 2026-10-30, plan E.3)
Below BIOS the page has ROMS: one row per collection the user added and `Add a collection` (console from the HaulNX folder table → the item id or its archive.org/details address, typed or sent from a phone → the item is read (`archive.org/metadata/<id>`: title, the uploader's own files) → `Keep the collection`). A collection row opens the item's files with sizes ("on the card" when present); **A** downloads one, **X**/**Y** mark several, **START**: the marked ones, all, or remove the collection. Files go to `/roms/<console>/<name>`, md5-checked, skipped when present with the right size; no extraction (RetroArch and Tico read zips). Collections are kept in `/config/kefir/roms.txt` (`console<TAB>item<TAB>label`). The Hub ships no item ids. The BIOS and ROM fetch loop is shared (`download_jobs.cpp`); pure parts in `rom_library.hpp` (test_rom_library).
host tests: pass (--quick) | nro: built (0.14.247) | switch: pending (add a real item over Wi-Fi, download one file, check md5 and the folder)

## v0.14.246 — Emulators page: the BIOS list is read with romfs mounted; Eden shots (owner, 2026-10-30)
0.14.245 showed "The BIOS list is missing from this build": the Hub keeps romfs unmounted (so the running nro can be replaced), the theme loader mounts it per read; the manifest read now does the same. Verified in Eden (DocsDemo, offline http fixtures): RetroArch row from 2 fixture cores → 5 systems, 36 files; run 1 downloaded 36 (sha1 ok), run 2 skipped 36. Shots `emulators-page`, `emulators-ask-retroarch` (en, uk); fixtures `retroarch/cores/*.nro`, `tico/system/psx`.
host tests: pass (--quick) | nro: built (0.14.246) | switch: pending (a console with RetroArch: the row, both choices, files land in /retroarch/cores/system)

## v0.14.245 — Game Tools → Emulators: Download BIOS for the installed emulators (owner, 2026-10-30, plan E.1)
New tile Emulators in Game Tools. The page lists one `Download BIOS for <emulator>` row per emulator found on the SD card (RetroArch `/retroarch/cores`, Tico `/tico`, Flycast, melonDS, DraStic, NetherSX2, DuckStation by their folders) with the file count, the size and the target folder. On press: all files the emulator can use, or only for the installed RetroArch cores / the Tico system folders. Files come one by one from github.com/Abdess/retrobios (raw), sha1-checked, written beside the target as `.part` and moved; a file already there with the right size is skipped. The list is `assets/romfs/bios/bios.json` (510 files, 650 MB, 63 systems: the libretro System.dat set) made by `tools/bios/build_manifest.py` from retrobios' `platforms/retroarch.yml` + `database.json` + `emulators/*.yml`; it updates with a Hub release. Licence: retrobios' MIT covers only its metadata; the BIOS files carry no licence (NOTICE: "personal backup"); the Hub bundles none and fetches on the user's request, as HaulNX does. Tico folder names other than `psx` follow the HaulNX table and are unverified on a console. Pure logic in `bios_plan.hpp` (test_bios_plan), manifest contract test.
host tests: pass (--quick) | nro: built (0.14.245) | switch: pending (a console with RetroArch: the row, both choices, files land in /retroarch/cores/system)

## v0.14.244 — The Hub's HOME icon made by 0.14.232-240 (42-bit) is made again (owner, 2026-10-30)
On .147 the log said `[ForwarderAuto] launch=3 new=1 install=0`: the fixed-TID icon exists, so nothing was installed; but it was made today with the 42-bit default and does not start. `InstalledIconNeedsReinstall(display_version)` (forwarder_auto_plan.hpp, tested) reads the icon's nacp version (the Hub that made it); for 0.14.232-0.14.240 the plan installs again under the same title id when the Hub was not started from that icon. Log line `the HOME icon was made by X (42-bit): making it again`.
host tests: pass (--quick) | nro: built | switch: pending (start from hbmenu on 23.0.1 with the broken icon: the notice, then the icon opens)

## v0.14.243 — USB install: one overall percent on the transfer page, the mini badge and the screensaver (owner, 2026-10-30)
The transfer page's overall bar said 24 % while DBI Backend and the screensaver said 80 %: with a package not analysed yet it fell back to "packages done / every file of the PC's list" (34, selected or not). `InstallSession::OverallRatio()` is now the one source: done bytes over the planned total (an unanalysed package counts with its estimate), used by `DrawInstalling`, `DrawMiniBadge` and `ComputeSaverInfo`; the per-package fallback is gone.
host tests: pass (--quick) | nro: built | switch: pending (a USB batch with a long PC list: the lower bar matches DBI Backend's Overall)

## v0.14.242 — Battery calibration: the drain log is closed before the zero and the cycle count read it (owner, 2026-10-30)
The owner's run: the sleep was detected (3195 mV, 1417 s), then "the drain log has no last voltage". The drain page still held calib-log.csv open for writing when `on_drained` ran `WriteZeroThenCharge` -> `ReadLog`; on Horizon's FS a second open of a file open for writing fails, so the log read as empty (FTP could not read it either). `CalibTick` now calls `CloseCalibLog()` before `on_drained` and before `on_charge_done` (the cycle count reads the log the same way). Two more guards: `OnSleptAwake` notes the pre-gap voltage in the marker (`Marker::cut_mv`), and `WriteZeroThenCharge` takes it when the log has no cut-off; the page checks every 10 s that the log file still exists and starts a new one if not. Host test extended.
host tests: pass (--quick) | nro: built | switch: pending (drain to the sleep again: the zero page with the voltage, then the charge page)

## v0.14.241 — Forwarders: Automatic is 39-bit again; 42-bit stays an explicit choice (owner, 2026-10-30)
A HOME tile for the Hub made on 23.0.1 / Atmosphère 1.12.1 with the 0.14.232 default (42-bit) did nothing when opened. `ForwarderAddressSpaceDefault()` returns `Bit39`; the editor cycles ... → 32-bit (no alias) → 42-bit; the hint says 42-bit may not start. Docs drafts (homebrew, settings; EN, UK) corrected. A tile made with 42-bit: delete it and make it again.
host tests: pass (--quick) | nro: built | switch: pending (a new Hub tile from hbmenu with Automatic opens)

## v0.14.240 — Battery calibration: a sleep at a low battery counts also when the console wakes on the charger (owner, 2026-10-30)
The owner's log (0.14.238): the drain ran to 3205 mV at 1 %, the console slept 5 minutes, woke with the charger in, and the page said "the drain is paused" (the Hub never restarted, so no resume; `OnSleptAwake` asked for the charger to be out *after* the gap). Now the values before the gap decide (`m_tick_mv`, `m_tick_charger`: on battery and <= 3.50 V), the wake may be on the charger; then the next tick ends the drain (`on_drained`: the zero, the charge page). The `S` line carries the pre-gap voltage and the charger now; toast "The console slept: the drain is over" on the charger.
host tests: pass (--quick) | nro: built | switch: pending (drain to the sleep, plug the charger in, wake: the zero page, then the charge page)

## v0.14.239 — Games list rescans when the records changed under another screen (owner, 2026-10-30)
A USB install that opened over the Games list left the list as it was: `OnFocusGained` only re-sorted. Now `Menu::RecordsFingerprint()` (a hash of every application record's id and last_updated, one `nsListApplicationRecord` pass) is kept at the scan and compared when the list gets the focus back; a difference sets `m_dirty`, so the next Update rescans with the "Updating application record list" toast. Docs draft (EN, UK).
host tests: pass (--quick) | nro: built | switch: pending (open Games, install over USB, come back: the new game is in the list)

## v0.14.238 — Battery calibration: a cut-off is found by the log too, not only by the boot time (owner, 2026-10-30)
After a cut-off (red battery) and a start on the charger the Hub went on with "Cycle 1: drain to the cut-off": `Check` took the boot for the same one (`Rebooted` by now minus uptime) and returned Nothing/HubRestarted. Now `Battery::cut_in_log` (a `Cutoffs()` entry of this cycle at or after `drain_time`) with the charger in counts as the cut-off whatever the boot time says: `Found::CutoffCharging` -> the zero (cycle 1) and the charge page. `Resume` logs its decision (`[Calib] resume: ...`: marker, boot times, charger, log). Host test extended.
host tests: pass (--quick) | nro: built | switch: pending (drain to the red battery, charger in, switch on, open the Hub: the zero page, then the charge page; log.txt has the resume line)

## v0.14.237 — Battery calibration: finished steps in green with a tick (owner, 2026-10-30)
`SettingsItem::done` (drawn by `SystemToolsMenu::DrawRow`): the name in green, a tick where the number was ("1. " stripped), the detail dimmed. Finished steps without an action (reset, the cycles) are also `disabled`, so the cursor steps over them; the report and the transfer stay open once done. Docs draft (EN, UK); the stand-alone page `battery-calibration.md` (EN, UK) loses its old "zero first" prose for a draft of the current five steps (the interactive simulator in its iframe still shows the old order: a separate task).
host tests: pass (--quick) | nro: built | switch: pending (the steps list after the reset: a green tick on "Reset the gauge", the cursor lands on Cycle 1)

## v0.14.236 — The Hub starts again after an update and on "Restart Kefir Hub" (owner, 2026-10-30)
`App::ExitRestart` and `auto_update::RestartIntoNew` queued the launch of the nro (`nro_launch` -> `LaunchNroEventData`) and then set `m_quit` at once; the main loop ended before it handled the event, so `envSetNextLoad` never ran and the Hub closed. Now only the event handler quits (after `envSetNextLoad`); the two functions no longer call `Exit()`.
host tests: pass (--quick) | nro: built | switch: pending (Settings -> Restart Kefir Hub comes back; an update from About starts the new version)

## v0.14.235 — Homebrew folders: their own FOLDERS section and icons (owner, 2026-10-30)
The folder actions leave the FORWARDER block: a FOLDERS header after "Send to another console" holds Copy to folder, Move to folder, Remove from this folder and New folder (top level only; also under THIS FOLDER on a folder row). New `ActionIcon::FolderCopy/FolderMove/FolderOut/FolderNew`: a folder with a badge (two sheets, arrow, minus, plus) drawn in `action_icon.cpp`. Docs draft on homebrew (EN, UK); shots homebrew-folder-options and homebrew-copy-to-folder re-taken in Eden (the recipe steps one row further: Copy to folder sits after Send to another console now).
host tests: pass (--quick) | nro: built | switch: pending (the + options on an app and on a folder row: the FOLDERS section and the four icons)

## v0.14.234 — Battery calibration: a sleep at a low battery counts as the cut-off (owner, 2026-10-30)
On the drain page a gap > 30 s in the once-a-second tick with the charger out and the cell at <= 3.50 V means the console slept (the lock screen at a low battery) and was woken: `DrainMenu::OnSleptAwake` writes an `S` flag line into calib-log.csv (parsers skip it, so the gap counts as a cut-off), bumps `Marker::cutoffs`, and switches the run to the tail at once (load off, brightness at the minimum), so the last percent drains at rest. Toast "The console slept: the drain goes on slowly"; the reason goes to log.txt. Docs draft (EN, UK), HANDOFF.
host tests: pass (--quick) | nro: built | switch: pending (sleep the console near empty during the drain, wake it: the toast, the tail title, the `S` line)

## v0.14.233 — Battery calibration: the reset at any charge level (owner, 2026-10-30)
Step 1 no longer charges to 100 % first: `RunReset` runs `ResetNow` at once (backup, factory model). `FactoryInit` seeds RemCap/RepSOC from VFSOC, so the gauge does not need a full battery; the 100 % gate (`WaitForFull`, `MIN_FULL_MV`) and the reset charge run on the drain page (`CalibRun::reset`, `AskReset`) are gone. Flow: reset -> cycle 1 drain -> the zero -> charge -> cycle 2. Texts, docs draft (EN, UK), BATTERY-HANDOFF updated.
host tests: pass (--quick) | nro: built | switch: pending (Reset the gauge at a partial charge; cycle 1 opens after it)

## v0.14.232 — Forwarders: 42-bit address space (F.30a)
`ForwarderAddressSpace::Bit42` = npdm value 4 (libnx `CreateProcessFlagAddressSpace_64Bit42`, firmware 23.0.0+; what DBI calls "42 Bit"). "Automatic" = `ForwarderAddressSpaceDefault()`: 42-bit on 23.0.0 and newer, 39-bit before (a 42-bit npdm does not start on an older firmware). Forwarder options list and the editor get "42-bit"; the Hub's own HOME forwarder uses the same default. Docs drafts on homebrew and settings (EN, UK).
host tests: pass (--quick) | nro: built | switch: pending (a new forwarder on 23.0.1 starts; check the npdm flags in the installed nca if in doubt)

## v0.14.231 — Battery calibration: the zero, cycles counted by the log, a road map (owner, 2026-10-29)
Five steps: reset at 100 % (backup first; one more backup at Start calibration), cycle 1 = drain to the cut-off, **the zero**, charge to 100 %; cycle 2 = drain, charge; report; transfer. The zero: at the next Hub start after cycle 1's cut-off the last voltage before the gap in the drain log goes into the gauge, charger in or out, no question: V_empty's VE (0x3A, VR kept) and the counters 0x0F -> 0x05 -> 0x06 at "what came in since the switch-on" (QH 0x4D read at the Hub start); range 3.00-3.50 V; a later factory reset keeps that VE. A cycle counts by the log alone (the console cut off, then a charge line saw 100 %: `CycleDoneByLog`), so a Hub opened with the charger already out still counts it; the reason goes to log.txt. After a cut-off the Hub opens the charge page of the cycle (battery, "Cycle N: ..."), not the list; the cycle rows say what to do now. A road map of the five steps at the foot of every wizard page. Old "Align the charge to the voltage" stays a manual action. Files: `battery_zero.hpp` (+ test), `battery_zero_write.cpp`, `battery_calib_state.hpp` rewritten (+ test), `battery_calib.cpp` rewritten. Docs draft on system-tools (EN, UK).
host tests: pass (--quick) | nro: built | switch: pending (a full run; does the shown percent snap to 0 % after the zero, log `[Zero]`)

## v0.14.230 — Homebrew folders are virtual (tags), physical folders reverted
Physical folders are gone again (apps look for their files at fixed places under /switch): the scan is the one-level /switch scan of v0.14.227. A folder is now a tag in /config/kefir/homebrew_folders.txt (`homebrew_vfolders.hpp` + `tests/test_homebrew_vfolders.cpp`); one app can be in several folders and the top level ("Homebrew") is a folder too. New: New folder, Copy to folder / Move to folder (several apps with X/Y), Remove from this folder; folder Rename, Edit name and icon (icon in /config/kefir/homebrew_folders/<id>.jpg), Remove icon, Delete (the apps stay). Folders are one level deep. Docs draft, fixtures and shots redone. plan.md: Phase E (BIOS downloads, cable game transfer with no setup).
host tests: pass (--quick) | nro: built (DocsDemo) | eden: open/back, copy to folder, delete folder checked | switch: pending (New folder / Rename with the keyboard, Move to folder)

## v0.14.229 — Homebrew folders: checked in Eden, fixes and docs shots
B from a folder now keeps the focus on that folder (Enter took m_cwd by reference). Folder rows say "Apps: N" (no broken plural). "Set icon" became "Edit name and icon": the editor hides the forwarder options and its Name row renames the folder. Docs: draft + shots homebrew-folders, homebrew-folder-options (en, uk), demo apps from tools/docs/make_demo_homebrew.py; eden.ps1/shoot.ps1 now stop only E:\Switch\Eden\eden.exe, never other Eden copies.
host tests: pass (--quick) | nro: built (DocsDemo) | eden: open/back/focus, edit name and icon, remove icon, delete checked | switch: pending (Rename with the keyboard, scan time)

## v0.14.228 — Homebrew shows the real folders of /switch
The scan goes into folders without an .nro of their own (down to 6 levels) and never into an app folder, so the cost stays near the old one-level scan. Those folders are rows: A opens, B goes back; on a folder + gives Rename, Set icon (hidden `.hubicon.jpg` in the folder), Remove icon and Delete. Pure view logic: `homebrew_tree.hpp` + `tests/test_homebrew_tree.cpp`. Not done: create folder, move apps between folders, select several folders.
host tests: pass (--quick) | nro: not built | switch: pending (open/back, rename, icon, delete a folder; scan time with many folders)

## v0.14.227 — Receive files: the Homebrew list updates by itself
Each received file or folder tells the Homebrew scan about its path (as FTP and MTP already do), so a received app shows up without restarting Kefir Hub.
host tests: not run | nro: not built | switch: pending (receive a homebrew folder, see it in Homebrew at once)

## v0.14.226 — Console Transfer: send a homebrew, a bar on the sending console, a readable server window
Homebrew + → Send to another console packs the app's whole folder. The sender's server window now shows a bar for each file it serves (Sending: <name>). The second line of a server window (the instruction under the address) runs the full width of the box, under the QR code.
host tests: files_transfer_plan pass | nro: not built | switch: pending

## v0.14.225 — screensaver: old-television switch-on
When the black screensaver page appears, a line of light grows across the middle, opens to the full screen and the readout fades in (0.65 s). The way out stays instant.
host tests: not run | nro: not built | switch: pending

## v0.14.224 — Game Details: tick components with X / Y and delete them
Content tab: X ticks a row, Y ticks all; START → Game actions → Delete selected components; A on a row → Delete. Removes the component, its files and its ns record; the save stays. Ships together with v0.14.223 (Console Transfer files).
host tests: pass (quick) | nro: not built | switch: pending (delete an update + DLC; X / Y on the tab)

## v0.14.223 — Console Transfer: send and receive files and folders
File browser + → Send to another console (or Console Transfer → Send a folder): files are copied, folders packed to .zip (fastest deflate), the other console takes them with Console Transfer → Receive files (back to the same place, or another folder; unpack or keep .zip). The folder picker no longer asks about firmware.
host tests: files_transfer_plan pass | nro: not built | switch: pending (send folder + file, receive to same place / other folder, unpack on/off)

## v0.14.222 — MTP copy box: the "Copied so far" line no longer overlaps the time left
The line moved above the bar. Before, it sat under the bar on the same spot as "0 seconds remaining (MiB/s)" and the two texts overlapped.
host tests: not run | nro: not built | switch: pending

## v0.14.221 — Nextendo: Prelude releases reach users by Hub self-update (N.8)
Hub carries Prelude-Nextendo v4.0.16 patches in romfs (nextendo_* folders) and writes/removes them itself; firmware list replaced by an ssl build-ID check; daily robot (prelude-sync.yml) syncs, tests, builds and releases; i18n filled for all languages.
host tests: pass (quick + nextendo + i18n contract) | nro: built | switch: pending (ssl ID via ldr:dmnt, patch install, update.te keeps nextendo_*)

## v0.14.220 — calibration: a cut-off counts as a whole discharge
The wizard state keeps the percent at the drain start (from1/from2). A cut-off after a drain that began at 95 % or more sets the cycle's discharge to 90 %, so a lagging cycle total (the gauge chip loses its count in a hard cut-off) cannot block the cycle; the numbers go to the log.
host tests: pass (quick) | nro: not built | switch: pending

## v0.14.219 — no "update without base" question while an MTP/FTP file is installing
The orphan-content check now waits while an MTP or FTP file is installing, then counts the quiet time again. A big base game that arrives after its update no longer triggers the question in the middle of its install.
host tests: not run | nro: not built | switch: pending (MTP: base + update + DLC together)

## v0.14.218 — calibration: a cut-off found at start opens the charge page by itself
When the console was switched on with the charger after a cut-off, the Hub now opens the calibration at the charge page (the drain counts as done); the 'open Kefir Hub' hint no longer tells to switch the console on.
host tests: pass (quick) | nro: not built | switch: pending

## v0.14.217 — Nextendo built into Kefir (Phase N: N.1, N.2, N.2b, N.2c, N.2d, N.3, N.5b)
Kefir Settings > Nextendo: on the emuMMC the hosts file, real PRODINFO and dns_mitm keys are set at start (pinned Prelude-Nextendo v4.0.11, firmware 22.5.0 / 23.0.1 only). sysNAND option in Semi-stock only, default off; game patches are stashed in /config/semistock/nextendo while Nextendo is off; server IP refresh from the newest release once a day. 22 new en.json keys, other languages not yet translated.
host tests: pass (quick) | nro: built | switch: pending (Semi-stock wildcard move, Nextendo page, online check)

## v0.14.216 — drain page: load chart legend stays inside the card
A long legend name (the Ukrainian GPU word) ran over the card's right edge; the text now shrinks to its column.
host tests: not run (draw only) | nro: not built | switch: pending

## v0.14.216 — i18n: all languages filled; translator keeps good languages when one fails
Filled the missing keys in 24 languages (i18n parity test passes). `translate.py` now saves the languages that passed validation when one language (Turkish: "%100'e" read as a printf specifier) fails, and its prompt forbids an apostrophe suffix after "%N".
host tests: pass (quick, i18n contract, translator tests) | nro: not built | switch: pending

## v0.14.215 — Header storage rows show free / total
NAND / EmuNAND and microSD in the tab header now read "free / total" (for example 12.3 GB / 59.5 GB); the game-size and install-projection modes are unchanged.
host tests: not run (draw only) | nro: not built | switch: pending (check the value column does not overlap the network text) | docs/guide drafts: pending

## v0.14.214 — DBI: skip package sends the skipped status to the PC and cannot hit the next package
A skip is accepted once, only for the package that is installing now (PackageSkipGate); a late click on a finished package no longer cancels the next one, and a pending USB cancel is cleared after a skip. The package status is sent to the PC first, storage info only if that worked.
host tests: pass (quick, test_dbi_package_skip_gate) | nro: not built | switch: pending (skip a package in a DBI Backend Qt queue; skip right as a package ends)

## v0.14.213 — screensaver in every transfer window, no console sleep during a job
Every progress window (MTP copy, download, install, delete) takes Minus / the blank timeout for the screensaver, not only the ones with a speed graph; each window also holds the auto-sleep lock until it closes.
host tests: not run (UI/power only), nro: not built, switch: pending (MTP copy with the system sleep timer on; Minus in a download window)

## v0.14.212 — log: no spam from slow frames and the USB list
A run of slow frames logs one hitch line (the per-second fps line stays); the USBHSFS count lines of every locations refresh are gone. A night drain wrote 223k lines, 200k of them these.
host tests: not run; nro: built; switch: pending

## v0.14.211 — drain page: Stop answers at once
The full CPU/GPU load starved the UI, so the Stop question came late. B now pauses the load while the question is open.
host tests: not run; nro: built; switch: pending

## v0.14.210 — calibration: after a cut-off the charger ends the drain
The Hub started without the charger after a cut-off, then the charger came in: the drain page kept counting. Now a drain with enough drained ends when the charger comes in and the charge page starts (the drain time stays in the state file).
host tests: not run; nro: built; switch: pending

## v0.14.209 — Game card: Languages row forces the game language
The Languages row opens the same list as Options > Force language (Off + the game's languages) instead of a read-only list; its hint is now "Choose the language this game starts in" (old key removed from all i18n files, en + uk added).
host tests: pass (quick) | nro: not built | switch: pending (pick a language in Languages, start the game)

## v0.14.208 — Battery calibration: reset goes to cycle 1, drain starts when the charger is out, Actions as a menu, clean load chart
Locked steps keep the row layout (dimmed, cursor skips them); Actions is a normal menu with a description per row; the check mark is drawn (the font has no U+2713); text boxes keep one- and two-letter words with the next word; cycle pages start the drain / charge when the charger comes out / in; the load chart has a legend with the values.
host tests: pass (quick) | nro: not built | switch: pending (uploaded to /switch/kefir-hub.nro, not run) | docs/guide drafts: pending

## v0.14.207 — Battery reset charges by itself; locked steps greyed; clock follows time zone; hbmenu icon re-pointed
Reset step opens the charge page at once (counts when the charger is in, asks "Reset now?" at 100 %); locked steps are dimmed captions, "Remembered" row removed; header clock re-reads the time zone; turning on "Replace hbmenu" reinstalls the HOME icon with /hbmenu.nro as target.
host tests: pass (quick) | nro: not built | switch: pending (reset flow, time zone change with the Hub open, hbmenu replace) | docs/guide drafts: pending

## v0.14.206 — Automatically reset the launch-required version after game updates
Normal and streamed installs reset each successfully registered update's base application through AVM after all package records, so later DLC/base records cannot undo the reset. Early failure/cancellation attempts the reset for already registered updates and preserves the original error. Package versions stay unchanged; later online checks remain possible.
host tests: quick pass; full suite blocked by existing 262 missing translation keys in 24 languages | docs: en/uk built, 0 unknown labels, guide links 59/59 | nro: not built | switch: pending (HOME launch, downgrade, update+DLC package, skip/cancel/partial failure; AVM readback in log)

## v0.14.205 — End the PC USB session before waiting on the installation summary
After final package/storage results, DBI/Tinfoil sends its finish command once; Summary Back closes that session. DBI Backend Qt 2.9.15 keeps the worker until USB is released and prevents immediate auto-restart. Existing Goldleaf and local-file behavior stays unchanged.
host tests: quick pass; full suite blocked by the existing 262 missing translation keys in 24 languages | backend: 134 pytest pass, Sol review approved | docs: en/uk built, 0 unknown labels | nro: not built | switch: pending (summary open, server off, change mode, cancel, start a new session)

## v0.14.203 — Calibration: reset first, the zero step removed, align after an interrupted drain back; cycles counted by the HOS cycle total as in 0.14.111-163
The wizard (Tools > Battery calibration, and + on the Battery page: one wizard now) went back to the logic that worked on a console: step 1 resets the gauge to the factory model at 100 % (the old `RunReset`, backup first), steps 2 and 3 are two cycles (drain, then 100 % on the charger; a cycle counts when 90 % was discharged by HOS's cycle total, `wizard::Advance`, on the drain page, when the steps page opens and at the Hub's start), step 4 the report, step 5 the transfer. The cut-off pipeline of 0.14.193-202 drained first on calibration data that was already wrong and set a "zero" (N - X); that step, `ZeroAfterCutoff` and `LastDrainRemainingMah` are gone. `PollInterruptedDrain` no longer stays quiet during a calibration, so "Align the charge to the voltage" is offered again after a drain the console cut short. The marker (`calib.txt`) keeps only the report, the transfer, the user's brightness and the drain in progress (`on_stop` clears it when the user stops the drain). The old wizard page and its helpers are removed; Actions (back up, align, restore, match, battery type) are a row of the steps page. `battery_calib.cpp` is split (`battery_calib_report.cpp`: report, transfer, ledger).
host tests: quick pass, doc labels 0 unknown, i18n deployment contract fails as before (262 keys untranslated in 24 languages) | nro: not built | switch: pending (a full run: reset, two cycles, report; the guide still shows the 0.14.197 order)

## unreleased
- docs: battery calibration drafts: the drain is full load and brightness down to 3.2 V (v0.14.308).
docs: all draft blocks in `docs/site` (EN, UK) written out as prose by hand after `finish.py` was rejected by its reviewer on 12 UK pages; the stale "planned" status of the battery calibration page fixed. Labels: 0 unknown; mkdocs build: built en, built uk.
`docs/site/{en,uk}/roadmap.md`: public roadmap page (recently added; planned and in progress) from plan.md Phase F and N, nav entry before troubleshooting. Labels: 0 unknown; mkdocs build: built en, built uk.
`docs/dev/BATTERY-HANDOFF.md`: everything about the battery calibration for a fresh session (the decision, gauge facts, code state, the console test of 2026-10-27, traps). No code.
`BATTERY-ZERO-REGISTER.md`: "Zero by voltage" (the real cut-off voltage is the zero; V_empty of this console is 3.20 V) and the console experiment list. No code.
`docs/dev/BATTERY-ZERO-REGISTER.md`: research on the register of the calibration zero (RemCapMIX 0x0F, then 0x05, 0x06), the guard conflict with `PlanAlign` and a console test plan. No code.
plan.md: Phase N (Nextendo) rewritten against the pinned Prelude tag v4.0.11: verified facts, design rules, new items N.2b (sysNAND option, Semi-stock only), N.2c (firmware guard), N.4 (games screen), N.5b (Semi-stock packaging) and the `[USER]` hardware checks. No code.

## v0.14.202 — Battery drain split into four files (no behaviour change)
`battery_drain.cpp` (1064 lines) is now `battery_drain.cpp` (the drain page: load, steps, brightness), `battery_drain_sample.cpp` (calibration log and live samples), `battery_drain_draw.cpp` (charts, drain and charge layouts, screensaver readout) and the class header `battery_drain_menu.hpp`. Every file is under 600 lines.
host tests: pass | nro: not built | switch: pending (the drain page must look and behave as in 0.14.201)

## v0.14.201 — Calibration: the transfer to the other MMC and its ledger (step 2 of the port)
Step 6 of the guide: after the report the calibration is written into a ledger on the SD (`/config/kefir/battery/ledger.txt`: the system it was made in, a number, the battery model, whether it was good) and the transfer page shows who has it. At the Hub's start in another system (sysMMC, or another emuMMC: the id is the folder of a file-based one or the start sector of a partition one) that has an older number and the same battery model, the Hub writes the calibration there by itself (the old Match: this MMC's copy takes the chip's model, a backup first), notes it in the ledger and shows the toast "Battery calibration was transferred from ... to ...". A failure shows its reason and the marker stays. `battery_cutoff.hpp`: `SystemName`.
host tests: pass | nro: not built | switch: pending (needs a calibrated battery and a second system)

## v0.14.200 — Calibration: the guide's pages and screensaver ported to the Hub (step 1 of the port)
The owner: the guide is the agreed design, the Hub must show the same. Done in this step: the pages of the wizard are real pages now (`battery_calib_ui.hpp`: headings, paragraphs, bullets, a charger check that follows the charger, rows, boxes): the intro (2 pages), the start page of the drain (the five paragraphs, the check "Charger is out", the warning about keeping the Hub open), the start pages of the cycles (charge: the check, the advice, "Start charging" / "Open the charge screen"; drain: "Full. Now the drain: take the charger out.", the self-drain paragraph), the zero page (the last voltage in the log, boxes N / X / N − X, then the done state with the brightness line) and the report (learned capacity against design, the verdict, the gauge before each cut-off per drain from the log, `Cutoffs()`), the steps list as before. The screensaver of a calibration run shows the guide's readout: clock, stage, a battery with the approximate percent, five columns, a hint line, and a brightness note when the right stick moves (`SaverInfo::battery_view`). The charge page: the charger check and the advice instead of charts. The log gets a `step` column. The zero is still the factory model at the cut-off (N − X is shown and logged only). Not yet: the transfer step and the history page.
host tests: pass | nro: not built | switch: pending

## v0.14.199 — Calibration: a Hub restart is not a cut-off; the drain page as in the guide
Found by the owner on the console with 0.14.198: after the Hub was replaced during a drain it went into the tail mode at once (brightness at the minimum, no load) because it took the restart for a cut-off. The marker now keeps the time the console booted (`boot`, now minus the uptime): a Hub start in the same boot only goes on with the drain as before (`Found::HubRestarted`); a different boot is the cut-off. `battery_calib_state.hpp` + host test. The calibration's drain / charge page (`DrawCalib`) is laid out as in the guide: the battery with the approximate percent inside, the voltage beside it, the state, the load and brightness chips, the consumption and the time, one row of three charts (voltage with the 3.2 V line, CPU / GPU load, temperature).
host tests: pass | nro: not built | switch: pending

## v0.14.198 — Battery drain page: Minus starts the screensaver, no header or footer over it
Found by the owner on the console with 0.14.197: Minus on the drain page ran the menus' "go to Homebrew" action and closed the page (the drain stopped), and the screensaver, once on, showed the header and footer over it. Now Minus on the drain / charge page starts the screensaver (`Button::SELECT` overridden), and the page gives up the chrome while the saver owns the screen (`WantsChrome`). The steps list of the calibration: the "remembered" note has a short label (the long one was cut), the Tools row has its Ukrainian description.
host tests: pass | nro: not built | switch: pending

## v0.14.197 — Tools > Battery calibration: the cut-off wizard (F.29 f, step 3)
New entry Tools > Battery calibration (`battery_calib.cpp`): intro (2 pages), the list of steps (drain to the dead battery, charge and set the zero, cycle 1, cycle 2, report; only the next one is active), all kept in a marker on the SD (`/config/kefir/battery/calib.txt`, `battery_calib_state.hpp`). On the drain page (`battery_drain.cpp`, `StartCalibRun`): a calibration drain with full load and brightness until the first cut-off and the tail after it (no load, auto-brightness off, brightness at the minimum), a charge phase (no load, the screen kept on, the screensaver), the user's brightness back as soon as the charger is in, a line a second to `/config/kefir/battery/calib-log.csv` (`battery_calib_log.hpp`). At the Hub's start the marker is read once: a cut-off continues the drain by itself, a dead console with the charger in asks to set the zero. The zero = the factory model written at the cut-off (`detail::ResetAtCutoff`, the body of the old reset without waiting for a full battery); the counter now and the last logged remaining charge are only logged (the gauge may keep counting while off: to confirm). Not in this build: the transfer to the other MMC. The old "align" offer stays quiet while a calibration runs. `battery_cutoff.hpp`/`battery_calib_state.hpp` parse numbers without exceptions (the console build has them off).
host tests: pass (battery_cutoff, battery_calib_state, battery_calib_log) | nro: not built | switch: pending (the whole pipeline is for the owner to try on a live console; the factory-model write at the cut-off and the log are new)

## v0.14.196 — Web windows: the IP address and, under it, the kefir.local name
The address line and the QR stay the IP (it opens everywhere); a small second line "Or open: kefir.local/..." shows the name (`ProgressBox::SetAltLine`, `WebAltLine`) in the Web Sharing Server, Console Transfer, Send installed games, the HTTP mount, the typing-from-a-phone window and the SteamGridDB API key window. Two names on one line did not fit (0.14.051); two lines do.
host tests: not run (drawing) | nro: not built | switch: pending

## v0.14.195 — Network sources: "host:port" is split, the port asks with the number pad
FTP location: typing `192.168.1.5:2121` (also `ftp://host:21/`, `[fe80::1]:21`) in Server IP / Hostname puts the digits into the Port row and says so; a bare IPv6 address, a port of 0 or over 65535 stay as typed (`net_address.hpp` + `test_net_address`). The Port row uses the console number pad (1 to 5 digits) instead of the phone / PC input.
host tests: pass | nro: not built | switch: pending (add an FTP source with host:port)

## v0.14.194 — Battery calibration: the state machine of the wizard (F.29 f, step 2)
`battery_calib_state.hpp` + `test_battery_calib_state`: the marker (step, phase, cut-off count, the user's brightness before, the Hub's last brightness, the last logged remaining charge) with its file format; `Check` (what the Hub finds at its start: cut-off seen, dead with the charger, charge done / interrupted / in progress, ask "did the console switch off from the drain?"); the steps and phases (cycle = charge, then drain); the load (max before the first cut-off, minimal after) and the brightness decision (max, min, restore, keep when the user changed it). No UI, no write to the gauge.
host tests: pass | nro: not built | switch: not applicable

## unreleased — Docs: interactive guide of the battery calibration
`docs/site/en/battery-wizard/` (an offline HTML app: the Switch screens of the planned Tools > Battery calibration wizard from A to Z, with the buttons, the sticks, a side panel for what the person does, events and a list of new texts) and the pages `battery-calibration.md` (EN, UK) with a draft block and an iframe; nav entry after system-tools. The feature itself is not built yet (F.29 f). Labels: 871 used, 0 unknown. Not run: the mkdocs build (mkdocs-material is not installed here).

## v0.14.193 — Battery cut-off calibration: the pure rules (F.29 f, step 1)
`battery_cutoff.hpp` + `test_battery_cutoff`: the zero after a cut-off (counter now minus the last logged value, plain 0 on a reset gauge / lost log / negative result), the load plan (max, then minimal from 3400 mV, latched; skipped when the first run shows a sag under 50 mV), the system id (sysMMC / partition emuMMC by sector / file-based by folder) and the ledger of where a calibration was made and written (decisions: apply, up to date, not good, other battery model). No UI yet.
host tests: pass | nro: not built | switch: not applicable (no UI, no console write)

## v0.14.192 — Install window: two bars of one size, a percentage beside each
The install view (the one with the R/W graph) always draws the current-transfer bar and the whole-queue bar under it, same size, each with its percentage. The whole queue goes by bytes when the plan is known, else by packages (finished + part of the current one); a stream (MTP/FTP) has no known total, so its second bar is empty with "--". Before, the second bar was thin, in another colour and only drawn with a known byte plan.
host tests: not run (drawing) | nro: not built | switch: pending (install something)

## v0.14.191 — Long notifications wrap
A toast wider than 760 px (the "low memory ... use Title Mode" one ran off both screen edges) is broken into up to 8 lines inside a box 760 px wide.
host tests: not run (drawing) | nro: not built | switch: pending (show a long toast)

## v0.14.190 — MTP copy: no second bar, a line with the count and the average speed
The user did not want the moving second bar (0.14.188-189). The MTP box keeps one bar for the current file and a line under it: "Copied so far: N files, X MiB · Y MiB/s" (average of the whole copy).
host tests: not run (drawing) | nro: built | switch: verified on .69 (2026-10-22): "Copied so far: 52 files, 208.0 MiB · 19.8 MiB/s" under one bar

## v0.14.189 — MTP copy: the batch line also in the detached box
The MTP box is drawn detached (no room above its bar), where 0.14.188 skipped the second line. Seen on .69: 250 files, the box had only the file bar. The batch bar now sits below the file bar there.
host tests: not run (drawing) | nro: built | switch: verified on .69 (2026-10-22): 250 files of 4 MiB from the PC, "Copied so far: 200 files, 800.0 MiB" with a moving segment under the file bar

## v0.14.188 — MTP copy shows a whole-batch line
The "Copying via MTP" box keeps the bar of the current file and adds a second one for the batch: the PC sends no total, so a moving segment and "Copied so far: N files, X MiB" (state: `files_done`/`bytes_done` in mtp_transfer_state.hpp, host-tested; `ProgressBox::SetOverallOpen`).
host tests: pass (test_mtp_transfer_state) | nro: not built | switch: pending (copy a folder from the PC)

## v0.14.187 — Web browser: icons in the favourites options
Add (star), Open (launch) and Remove (delete) in the START menu of the Web browser page have action icons, like other option menus.
host tests: not run (UI only) | nro: not built | switch: pending

## v0.14.186 — Web browser stays in the list; old firmware gets a message
On firmware 20.0.0 to 22.5.0 the row opens a message (23.0.1 or newer is needed) instead of the system applet. 0.14.185 hid the row; verified there on .69 (22.5.0).
host tests: pass | nro: built | switch: verified on .69 after the update 22.5.0 -> 23.0.1 (2026-10-22): the page, the X mark bar under the cursor, a favourite opens example.com in the system browser, X closes it and the Hub returns. The message on 20.0.0-22.5.0 is not seen (needs an older firmware).

## v0.14.185 — Web browser is hidden on firmware 20.0.0 to 22.5.0
The system web applet asks for a system update there (seen on .69, 22.5.0) and opens no page, so the Tools list does not show it. `web::BrowserWorks` in web_favorites.hpp, host-tested.
host tests: pass | nro: not built | switch: pending (.69 22.5.0: the row must be gone; after the 23.0.1 update it must be back)

## v0.14.184 — Web browser: the marked favourite shows its mark under the cursor
The mark bar is drawn after the cursor frame. Checked on .69 with 0.14.183: page, Add row, Options (Add, Open, Remove) work; opening a site starts the system web applet, which asks for a system update on this console (Cancel returns to the Hub).
host tests: pass | nro: not built | switch: pending

## v0.14.183 — Web browser: favourites marked like files
"Add to favourites" is a row above the list; on a favourite X marks, Y inverts, START opens the context menu (Open, Add, Remove for the marked ones). The Web browser row description no longer runs off the line.
host tests: pass | nro: not built | switch: pending

## v0.14.182 — Web browser: favourites and an address from a phone
Tools → Web browser is now a page: "Enter an address" (console keyboard or the QR page, so a phone or a PC can send it) and a list of favourites (Y adds, X removes, A opens), kept in /config/kefir/web_favorites.txt. Pure list logic in web_favorites.hpp.
host tests: pass (test_web_favorites) | nro: built | switch: page, add from a PC, remove verified on .69 (2026-10-22); opening a site in the browser not yet tried

## v0.14.181 — Tools: Web browser (the console's own browser applet)
Tools → Web browser: asks for an address (the last one is remembered, "https://" added when missing) and opens it through WebShow, the web applet that BrowseNX starts. It needs the full memory: Title Mode (start Hub from a game); fine on firmware 23.
host tests: not run, nro: not built, switch: pending

## v0.14.180 — Storage manager: a Y button for "What is an emuMMC?", emulators and their games counted
Y opens the explanation of an emuMMC from anywhere on the page (A on the emuMMC line still does). "Game files and ROMs" is split: Game files (NSP, XCI) = /games; Emulators and their games = /roms, /ROMs, /retroarch, /RetroArch, /tico, /Tico (RetroArch, Tico and the ROM folders), with its own card.
host tests: pass (quick), nro: not built, switch: pending

## v0.14.179 — Battery drain: screensaver against burn-in; storage manager hides the partition-table gap
The drain page starts the screensaver after the install screen's idle time (120 s when that is off): black page, drifting readout with the cycle, battery bar, W / mA / temperature, Wh, time on battery and time to switch-off (charge % on the charger). A press wakes it and does nothing else; the load and the measuring continue; the drain does not touch the brightness while the saver owns it and re-applies its own after waking; auto sleep stays off. SaverInfo::stats_text lets a page give its own stats line. Storage manager: a card with less than 1 GiB beyond the file system no longer shows an "outside" part.
host tests: not run, nro: not built, switch: pending (drain page left idle for 2 minutes; wake; check the brightness and that the drain goes on)

## v0.14.178 — Kefir changelog: D-pad pages and a stick that glides at the pace it is pushed
In the Kefir update changelog: Up/Down move by a line (held repeats), Left/Right and L/R by a page (at most one jump every 0.22 s, one line of the old page stays in sight); the sticks no longer step by lines: they glide, the harder the push the faster (squared, from 0 to 720 px/s, dead zone), so the notes cannot be skipped through in a blink. Install still unlocks only at the bottom.
host tests: not run, nro: not built, switch: pending

## v0.14.177 — Storage manager: the emuMMC as a container with its parts under it
The list shows the emuMMC as one line (the sum) and indents what is inside it: the emuMMC itself (partition or files) and the games installed in it; choosing the line lights all its arcs in the ring and A explains what an emuMMC is. The ring puts the emuMMC's parts side by side (storage_model.hpp Rank, host test). The separate "What is an emuMMC?" row is gone.
host tests: pass (test_storage_model), nro: not built, switch: pending

## v0.14.176 — Storage manager: the whole card, the emuMMC as one family, "What is an emuMMC?"
The ring is the whole card (the file system plus the partition outside it, from the SD user area), so a partition emuMMC shows as its own slice instead of "missing" free space. The emuMMC is one family: partition, files (emummc.ini path) and its own games (nintendo_path); the games of the original system are listed apart. Lines under the list: card = in the file system + outside it; emuMMC takes; system memory. A last row explains what an emuMMC is, why it is on the card and how it takes space. storage_model.hpp: EmuGames, EmuData, EmuPartition, EmummcTotal (host test).
host tests: pass (quick), nro: not built, switch: pending (needs a card with an emuMMC partition and a file-based one)

## v0.14.175 — Storage manager (plan F.28, first version)
Tools → Storage manager: a ring of what fills the microSD card (games, saves and album, emuMMC files, Atmosphère and Kefir, homebrew, dumps and backups, game files and ROMs, other, free) counted from folder sizes behind a progress bar; Up/Down pick a slice, A opens its card (what it is, can it go, where, why). storage_model.hpp has a host test. Not yet: games per system, the system memory as a ring, delete / open actions.
host tests: pass (quick; test_storage_model), nro: not built, switch: pending

## v0.14.174 — Battery type (PRODINFO): LiHV for a larger battery (plan F.29 d)
Actions → Battery type (PRODINFO): sets the battery version byte (0x4310) with its CRC16 and the CAL0 body hash (cal0_battery.hpp), after a backup that is read back and compared; the result is re-read and checked, the old values are put back on any doubt; a PRODINFO that fails its own checks is not touched. Atmosphère's write lock (exosphere.ini allow_writing_to_cal_sysmmc, system_settings.ini enable_hbl_bis_write) is opened by the Hub, the console restarts, the next start does the change and closes the lock.
host tests: pass (quick), nro: not built, switch: pending — THE FIRST WRITE TO PRODINFO: do it on a console whose PRODINFO is backed up elsewhere (TegraExplorer dump), sysMMC first.

## v0.14.173 — Battery: a larger battery is recognised; charging hints (plan F.29 a, c)
Learned capacity over 130 % of the design capacity: the Verdict says a larger battery is built in (not a desync), and with the battery type LiPo it names the fix (LiHV 4.32 V, PRODINFO battery version 2). The drain page's "battery ran down" text adds: keep the screen on while charging; after a red battery charge about 3 minutes before switching on. cal0_battery.hpp (CRC16, body hash, patch) has a host test and is not wired yet (F.29 d).
host tests: pass (quick; test_battery_gauge, test_cal0_battery), nro: not built, switch: pending

## v0.14.172 — Users: action icons; Homebrew: selected-homebrew actions first
Every entry of the Users options has an action icon (create, rename, avatar, delete, backups, restore, link). In Homebrew, with apps selected, + shows the SELECTED HOMEBREW actions at the top of the options; with nothing selected the view options stay first. Doc draft: homebrew (EN+UK).
host tests: not run, nro: not built, switch: pending

## v0.14.171 — Delete homebrew with its folder and its HOME icon (plan F.16; D.3 was already done)
Delete on one app: when it lives alone in /switch/<folder>/ the question shows the folder with its size and offers "Only the app" / "App and folder" (never the running Hub's folder); HOME tiles made by Kefir Hub for this NRO (title id from the path, with and without sdmc:) are deleted with it. Forwarders made by other tools (read from /nextNroPath) are not covered yet. Plan D.3 ticked: Restore / Manage Backups / Restore from another console are in the Users menu.
host tests: not run, nro: not built, switch: pending (delete an app that has a folder and a HOME icon)

## v0.14.170 — SteamGridDB: faster loading (small previews, fewer lists)
The grid downloads each picture's small preview (the API's thumb); the full picture only when the crop editor opens, or when the preview cannot be read. Heroes and logos are not requested when 20 pictures are already found.
host tests: not run, nro: not built, switch: pending

## v0.14.169 — SteamGridDB: overall progress bar for a batch of pictures
Loading a batch of pictures shows one overall bar (done of the batch) besides the bar of the picture in progress. Verified on .69 (0.14.168): crop of a part of a picture works, both Conker builds listed.
host tests: not run, nro: not built, switch: pending

## v0.14.168 — NRO launched from Hub no longer crashes after a few seconds
The USB install probe thread (cable plugged in) kept waiting in usb:ds after Hub exited; its wait timed out inside the next NRO (2168-0001, PC outside every module). App exit now cancels the probe waits and joins the thread (usb_probe::Stop) before the hand-off to hbl.
host tests: pass, nro: built, switch: pending (cable in, launch NX-MCP from Hub and from hbmenu, exit, relaunch; FTP on and off; no new crash report)

## v0.14.168 — SteamGridDB: crop the picture, batches of 5, cache until restart
A picked picture opens in the crop editor (zoom, move), so a part of it can become the icon (before: the whole picture at once). Up to 10 pictures load together; more: 5 first, then "Load more" with batches of 5, and a rest of 1-3 pictures is loaded with the batch before (no button for it). Found games and downloaded pictures are kept until the app restarts: going back into the same search or game does not download again.
host tests: not run, nro: not built, switch: pending

## v0.14.167 — Homebrew cards show the NRO file name on the second line
The file name (e.g. DBI_good.nro) now always replaces the author line on the cards (grid and list); hbmenu layout unchanged.
host tests: not run, nro: not built, switch: pending

## v0.14.166 — Homebrew lists every NRO of a folder; same titles show the file name
A /switch/<folder>/ with <folder>.nro and other .nro files listed only <folder>.nro (the fast path returned early); now the whole folder is scanned. NROs with the same title (builds of one app) show their file name in the author line. Doc draft: homebrew (EN+UK).
host tests: pass (quick), nro: not built, switch: pending

## v0.14.165 — SteamGridDB: any picture of the game, search again with Y
Edit name and icon → SteamGridDB found the game but said no icons (Atomic Bomberman): only 1024/512 square covers and PNG/JPEG icons were asked for. Now icons, covers of any size, heroes and logos (static PNG/JPEG); a non-square picture is cropped to its centre square, then 256x256. Y (Search) in the game list edits the query; no match opens the keyboard at once. Doc draft: homebrew (EN+UK).
host tests: not run, nro: not built, switch: pending

## v0.14.164 — NRO icons in the file browser list; plan D.4, D.6, D.7
File browser list view shows a .nro's own icon (grid did already). D.7: Kefir Settings USB 3.0 reads On only when the key is 0x1 (absent = Off, the Atmosphère default). D.4: after a system translation install Kefir Hub asks "Switch Kefir Hub to this language too?" (Keep / Switch language) instead of switching silently, then restarts. D.6: the update check runs again when the network comes up after being offline. Doc drafts (EN+UK): settings, file-browser, kefir-settings, system-tools (also the 0.14.160-163 update window and calibration hop).
host tests: pass (quick), nro: not built, switch: pending

## v0.14.163 — calibration step 5: no more "press A here" loop; the hop to the other MMC does it
Step 5 counted as done only when the match time was later than the second cycle's time, but the two MMCs keep their own clocks: a match made in the other MMC could look older and the row stayed "Next: press A here". It now counts any match made after both cycles. The match popup says "Calibration complete" when it was the last step. New: when both cycles are done, A on step 5 offers to restart into the other MMC (hekate one-shot boot request), match there by itself when Kefir Hub opens, and offer to restart back.
host tests: pass (test_battery_hop, test_battery_wizard), nro: not built, switch: pending (needs the hekate payload API marker and /bootloader/update.bin; try on .69 first)

## v0.14.162 — drain time starts from zero when a drain starts from a full battery
The drain page showed "Draining for 2:01:22" three minutes into a new drain: the time of an earlier, interrupted drain of the same cycle was kept. A drain that starts at 99-100 % on battery (after the charger, or when the page opens) now resets the cycle's drain time.
host tests: not run, nro: not built, switch: pending (.141)

## v0.14.161 — update window shows the old and the new version
The "Updating" box title reads "0.14.160 -> 0.14.161".
host tests: not run, nro: not built, switch: pending

## v0.14.160 — update window: version once; restart after the update
The "Updating" box named the version twice (title and line): the lines say only Downloading / Installing now. An update the user accepted restarts the Hub by itself into the installed copy. A silent background update asks "Restart now?" or "Later". New keys (en, uk): "Kefir Hub was updated to", "The new version runs after a restart. Restart now?" — other languages at the next translate.
host tests: not run, nro: not built, switch: pending (accept an update in Notify mode; run a Silent update)

## v0.14.159 — translations for the new strings in all shipped languages
48 new keys filled in 24 languages (translate.py; Turkish battery line by hand because of the % check). i18n contract passes.
host tests: i18n contract pass, nro: built, switch: pending

## v0.14.158 — PC install: no checkmark flicker, no "without base game" question mid-install
The PC's reply right after the console sent its plan carried the old tick, so the checkmark vanished for one poll: ticks and targets are now kept for 1.5 s after a plan send. The "installed without the base game" question waits until the queue install ends (it fired after the update, before the base game).
host tests: not run, nro: not built, switch: pending (PC Install: toggle with X; install update + base + DLC)

## v0.14.157 — the fan curve works as on the fan-inproc branch again
- The fan-inproc branch (v0.14.106: while the fan curve menu is open the Hub drives the fan itself from the curve on screen, the menu gives the fan back to tc when it closes; Apply writes the [tc] keys and asks for a reboot; no module) was never merged into master, so master still asked to install the fan module and "100 %" on the screen did not turn the fan. It is merged now; the 0.14.156 edits to settings_fancurve*/settings_tweaks (no install question, reboot text) are superseded by the branch's versions.
- host tests: quick (see build) · nro: built · switch: pending

## v0.14.156 — calibration page layout (metrics strip, Actions menu); no question about the fan module
- Calibration page: "Now" (charge, full capacity, the warning) is a strip of figures above the steps (`Group::metrics`); the "More" group is gone: X opens "Actions" (back up, align the charge to the voltage, restore from the last backup, match the other MMC). 0.14.155 and 0.14.156 together.
- Fan curve: the "install the Kefir fan module?" question is gone (the module is not shipped: no romfs/sysmodule; the Hub removes it at start, 0.14.129). Saving a curve writes the Atmosphère config and says it applies after a reboot (Hold A to reboot); it used to end with "Failed to activate fan module" every time because it tried to restart the missing module.
- host tests: quick pass · nro: built · switch: pending

## v0.14.154 — after a drain the console cut short, the Hub offers to align the chip by itself
- `RestoreDrainBrightness` marks a drain that did not end by the user's Stop (the console switched off, the Hub died); `PollInterruptedDrain` (app loop, 8 s after the start, once) then compares the chip with its voltage estimate and asks: "The console switched itself off during the battery drain, and the chip still shows 30 % while its voltage says 3 %. Set the chip's charge to what the voltage says?" (Later / Align now). Same guards as the manual action; nothing is written without the answer.
- host tests: quick pass · nro: built · switch: pending

## v0.14.153 — "Align the charge to the voltage": the chip's charge follows its own voltage estimate
- Wizard → More: when the charger is out, the chip's voltage estimate (VFSOC) says 10 % or less and RepSOC shows 15+ points more (.141: Hekate 3193 mV, chip 32 %, HOS 24 %), the Hub backs the registers up and writes RemCapMIX (0x0F), then RemCapREP (0x05) and RepSOC (0x06), the order Atmosphère's driver seeds the chip after a power-on reset (research of the MAX17050 drivers: Atmosphère powctl_max17050_driver.cpp, Linux max17042, hekate max17050.c). Learned parameters, cycles, dQacc/dPacc stay. `PlanAlign` is pure (host test). Temporary by design: a full charge afterwards lets the chip learn FullCap again.
- host tests: test_battery_gauge pass (align cases), quick pass · nro: built · switch: pending (.141 was off)

## v0.14.152 — screen restored after a drain that did not end; dimmed screen below 35 %; the installed firmware is yellow
- The drain saves the brightness and the automatic-brightness flag in /config/kefir/battery/brightness.txt and deletes the file when it restores them; the Hub's start restores them from the file after a crash or a switch-off (`RestoreDrainBrightness`). Automatic brightness is turned off and the brightness set to the maximum on every model while draining; below 35 % the load goes off and the brightness drops to 2 % (a low current, so the console runs down to a real empty).
- Updater: the entry equal to the firmware the console runs is yellow with INSTALLED, instead of white, in the list and the tiles.
- host tests: quick (see build) · nro: built · switch: pending

## v0.14.150 — the Updater shows the store as the source of firmware
- Plain-version firmware entries (23.0.1, 22.5.0, 22.1.0 …) show `github.com/kefircfw/nx-firmware/.../manifests/<v>.json` instead of the old THZoria zip; the zip stays the fallback, built in code (`ZipUrlOf`) when the store lacks the version or is unreachable. Rebootless entries keep their zip.
- host tests: quick (see build) · nro: built · switch: seen on .69

## v0.14.149 — firmware from the store (only the missing NCAs); featured.json decides what the Updater lists; the two progress bars match
- Updater → firmware: `kefir_firmware_store.cpp` reads the store's manifest (kefircfw/nx-firmware), copies the NCAs the console's system storage already holds (checked by SHA-256, `fw_store.hpp` + host test) and downloads the rest (checked, one retry); /firmware ends up as the zip's folder, so validation and the install prompt are unchanged. A version the store lacks (Rebootless) or an unreachable store falls back to the zip. .69, 22.5.0 → 23.0.1: 37 NCAs from the console, 201 downloaded (245 of 340 MB); 22.5.0 and 23.0.1 really share only 37.
- The list: nx-links' firmware entries plus the versions in the store's `featured.json` (23.0.1 for now); the 92 versions of the store are not listed. The owner edits featured.json on the server.
- The confirm text no longer says the archive is deleted. Per-file downloads cost ~0.7 s each (the whole 201 files ~5 min): parallel downloads are a possible next step.
- The whole-job progress bar is as thin (8 px) as the item bar, in every place that shows the pair (save restore, backups, romfs pack): both are drawn in `progress_box_draw.cpp`.
- host tests: test_fw_store pass, quick pass · nro: built · switch: .69 list and download seen; install prompt pending

## v0.14.145 — drain page: the status text no longer runs into the charts
- The status text (three lines on the longest) overlapped the top chart row and its right edge: it is 17 px in 560 px now, and the 2x2 charts start lower (y 332, 138 px high). .141 under 0.14.144 showed CPU 96/99/100 % under load: the priority-59 threads work.
- host tests: quick (see build) · nro: built · switch: pending (not sent: a drain was running on .141)

## v0.14.144 — a menu on the cycle steps (start / do again / about); the calibration page follows the console
- A on step 3 or 4: "Start the drain", "Do this cycle again", "About this step". Each cycle is measured from its own start (`State::start`, `wizard::Redo`): cycle 2 from the moment cycle 1 counted, or from the moment it was redone, so a cycle that was counted although it was not drained (.141: cycle 2 "done" at 100 % with HOS's cycle counter, which also moves while charging) can be done again; redoing 1 redoes 2 and 5.
- The page rebuilds its rows every 3 s, when it gets the focus back and after a redo (`sysinfo::Menu` rebuild callback), so "100 % on the charger" follows the cable. Reverts nothing of 0.14.142's unplug start. 0.14.143 (step 5 text as whole sentences) is part of it.
- host tests: test_battery_wizard pass (redo case), quick pass · nro: built · switch: menu seen on .141

## v0.14.142 — the drain starts by itself when the charger comes out; a full battery counts with the charger out
- Calibration page: with a drain cycle as the next step, unplugging the charger starts the drain (the page ticks once a second, `AutoDrainTick`); "Back" from the drain page does not restart it until the charger goes in again. The step text says so. A full battery (psm 100 %) now counts the cycle also when the charger is already out (users unplug before opening the page: .141 showed "Discharged: now charge…" at 100 %). Step 3-5 sentences are translated as whole sentences (a half-English "завантажте sysMMC, open this page").
- host tests: test_battery_wizard pass, quick (see build) · nro: built · switch: .141 counted cycle 2 on opening the page at 100 %; the unplug start is not seen yet (both cycles are done now)

## v0.14.141 — long values in System information / Battery wrap instead of being cut
- A value wider than its column is drawn on up to three lines inside the row (`DrawValue`), so "Differ: RCOMP0, TempCo, FullCap, …" reads in full; that row now also says the other MMC still holds the old model and step 5 matches it.
- host tests: quick pass · nro: built · switch: seen on .141 (all three lines visible)

## v0.14.140 — Applet Mode warns before NSZ/XCZ installs; orphan update hint; quiet nxlink retry
- Log of .45 (0.14.136, Applet Mode): all 11 NSZ failed at the first zstd chunk ("ZSTD_decompressStream ... Allocation error: not enough memory", YatiInvalidNczZstdError), the 50 MB ones too: the applet heap cannot hold the zstd window. PC Install now asks before it starts when Applet Mode meets NSZ/XCZ: Cancel / Skip them / Try anyway, with how to start in Title Mode (R held while launching a game).
- The Inmost update (plain NCAs) installed while its NSZ base failed, so "installed without the base game" offered to delete it (it defaults to Keep); the prompt now says to keep it and install the base again.
- nxlink: a taken port 28280 made the thread retry every 100 ms and log each time (498 000 lines in .45's log); it logs the first failure and retries once a second.
- Not done yet (plan F.27): the PC backend lists failed files first and ticks them, and the console offers to restart in Title Mode to continue them.
- host tests: quick pass · nro: built · switch: pending (not sent to .45: an install was running there)

## v0.14.138 — drain page: charging phase and energy; load threads at the time-sliced priority
- On the charger the page says "Charging: N% / 100%" with how much of this cycle's discharge is done ("Discharged in this cycle: 78% / 90%"), not "Draining for". A new line "Energy: 5.2 / 13.3 Wh · 3600 mAh · -0.8 Wh" (RepCap/FullCap at 0.5 mAh a step, 3.7 V nominal; the last figure is what went out, or in on the charger, during this visit).
- Load threads: 0.14.133 showed CPU 0 % under load, i.e. the 0x3F threads got no time. 0.14.137 (test build) put them at 0x2C: that is a cooperative priority, the busy loops never yielded and the Hub hung on .141 (only a power-button reset helps). Horizon time-slices only the band 59..63, so the threads now run at 59 (PRIO_PREEMPTIVE). Each thread logs its creation, the core-mask result and the first chunk.
- host tests: quick (see build) · nro: built · switch: pending (.141 needs a reset; then CPU meter under load)

## v0.14.135 — System information names the DRAM chip, the fuse firmware and the language
- Console: "DRAM ID 21 (Samsung K4U6E3S4AB-MGCL 4GB)" (hekate sdram.h table, DBI's own list has the same chips); "Burnt fuses 24 (firmware 23.0.0 or newer)" (Atmosphère `FuseVersionIncrementFirmwares`); "Language: Russian (ru)". uk label "DRAM ID", not "ІД DRAM". `console_tables.hpp` + host test. DBI 912's screen (read from our Ghidra export) has no SDK row; its other fields are the ones we already show.
- host tests: test_console_tables pass, quick (see build) · nro: built · switch: pending

## v0.14.134 — Check game updates no longer overflows its thread stack
- Crash report (Hub 0.14.130, Data Abort, SP below the stack region, X02 = 0x24000): `GetTitleName` held a 147 KB `NsApplicationControlData` on the stack of the ProgressBox worker thread (132 KB). The buffer is on the heap now. Symbolized on a rebuild of the 0.14.130 commit.
- host tests: quick pass · nro: built · switch: .69 Check game updates ran over 23 games, no crash; menu exit gave no new crash report

## v0.14.133 — CPU meter measures the Hub's own load; drain time counts only battery seconds
- The CPU chart read `svcGetInfo(IdleTickCount)`, which answers 0 here, so every core showed 100 % even on the charger. The load threads now count their own busy ticks (0 % when the load is off, 100 % under it). "Draining for" counts seconds on battery (`drain_s` in calibration.txt), not wall time since the first start (it showed 6:33 with the charger hours in).
- host tests: test_battery_wizard pass, quick (see build) · nro: built · switch: .141 on the charger shows CPU 0 %, drain time 0:00:00

## v0.14.132 — drain page logs a trace line every minute
- `[Battery] trace psm % gauge % mV mA °C step`: on .141 cycle 2 the console cut off at ~21 % shown (blinking battery, then off, 27 % at rest) and log.prev.txt had nothing about it; the trace shows the voltage under load next time.
- Below 35 % shown (`GENTLE_PCT`, user: many consoles fail after 30 %) the drain drops the CPU/GPU load and keeps only full brightness, so the console runs down to a real empty instead of cutting off on a voltage collapse under load.
- host tests: none (log line, load threshold) · nro: built · switch: pending

## v0.14.131 — the nxlink thread is stopped before the network is closed at exit
- Crash report from a user (Kefir 927, firmware 23.0.1, Hub 0.14.123, Data Abort at address 0, "while installing"): the crashed thread is the nxlink loop inside `poll()` -> `_socketGetFd` (libnx socket.c:295) while another thread runs `userAppExit` -> `socketExit`. The nxlink thread was only stopped when `App::GetNxlinkEnable()` is true; `userAppExit` now calls `nxlinkExit()` (idempotent) before `socketExit`. Addresses resolved with a rebuild of the 0.14.123 commit (different build id, same code). Why the Hub was exiting during the install is not known; the user's log.prev.txt would tell. The `Nintendo/Contents/placehld` leftover after the crash is a separate issue.
- host tests: quick pass · nro: built · switch: pending

## v0.14.130 — translations for 0.14.124–129 in all 25 languages
- 9 new strings translated; the cycle help text went language by language (a newline mismatch in ptbr/zhtw blocked it for every language at once); Turkish by hand with the percent sign after the number (100%).
- host tests: i18n deployment contract pass, quick (see build) · nro: built · switch: pending

## v0.14.129 — FunControl is removed at every start
- `RemoveFunControl` (fancontrol_cleanup.cpp): if /atmosphere/contents/00FF46554E43544C or /switch/.overlays/NX-FanControl.ovl exists, the Hub stops the FunControl sysmodule (pmshell), deletes both and logs each step; a console without them is not touched or logged. The fan-curve editor in the settings sources is unreachable (no menu entry) and still there.
- host tests: quick pass · nro: built · switch: .69 had both; terminate rc 0x20F (not running), both removed (rc 0), lists empty after

## v0.14.128 — MTP wait shown from the moment USB power appears, one second shorter
- The amber "MTP…" now covers the settle delay and the install-host probe, not only the time after MTP started. `UsbDs::WaitUntilConfigured` no longer re-attaches when the probe's time is already up (it cost DETACH_SETTLE_NS = 1 s before MTP could start). .69: probe start → MTP started 3.3 s (was 4.4 s).
- host tests: quick pass · nro: built · switch: .69 log timeline measured; amber from the first second pending a look with a fresh cable plug

## v0.14.127 — MTP is not shown as on until a computer answers
- USB power starts MTP at once (a PC cannot enumerate the console otherwise), but the header badge is amber "MTP…" while no computer has answered (`App::IsMtpWaitingForPc`), green "MTP" only after one did. When the 20 s pass with nobody answering (state Default: a charger-only cable, as in the .69 log) the Hub stops MTP and says so: "No computer answered over USB. The cable may only charge …". Other languages need `tools/i18n-translate`.
- host tests: quick pass · nro: built · switch: pending (a cable that charges but carries no data; .69 was off the network, .141 is mid-drain and was not touched)

## v0.14.126 — help for a cycle step names both ways; CPU meter reads the core it runs on
- The help on A for the cycle steps now gives two ways: use the console yourself until it switches off, or let the Hub drain it (A on the next step). 0.14.125 pinned each load thread to its core; 0.14.126 asks `svcGetInfo(IdleTickCount)` for the current core (-1) and logs the result once ("idle ticks rc …"). Under load the meters read CPU 100/100/100 %, GPU 100 %, 3.3 W on .141. Not yet seen: the CPU meter on the paused page (charger in) falling to ~0 %; it showed 100 % in 0.14.124 and the cause is not confirmed.
- Only uk.json has the new help text; the other languages need `tools/i18n-translate` before the next release.
- host tests: test_battery_wizard pass (0.14.124) · nro: built · switch: help text seen on .141; paused-page CPU meter pending

## v0.14.124 — battery drain page knows the phase of the cycle and counts it itself
- `wizard::DrainStepOf` (host test, the .141 night as the case): on battery → drain; charger in before the discharge is done → "the battery has not run down yet, unplug"; discharge done → "Discharge done, Charging: N% / 100%, the cycle counts by itself"; full → the page runs `Advance` like the wizard, logs it and moves to the second cycle ("The first cycle is counted. Unplug the charger: the second cycle starts."); both done → step 5. A charging current above 100 mA also counts as a charger. The drain start is recorded only on battery. `detail::CycleTotalNow` reads the cycle total without a full page read.
- host tests: test_battery_wizard pass, quick (see build) · nro: built · switch: pending (.141 full on the charger after cycle 1)

## v0.14.123 — all 25 languages complete for the release
- tools/i18n-translate sync decoded literals with `unicode_escape` straight on text, turning °, →, ·, è into mojibake keys ("Â°C", "â†’") that the code never asks for; fixed (latin-1 backslashreplace first) and every mojibake key removed from all JSON files. 190 new strings translated in 24 languages (Turkish four by hand: the model writes "%100", which the format check rejects).
- host tests: i18n deployment contract pass, quick pass · nro: built · switch: pending

## v0.14.122 — CheatSlips token only in our folder and never in the log
- aio-switch-updater token fallback (/config/aio-switch-updater/token.json) removed from sign-in and log-out. The token, the token file, the sign-in response and HTTP header values are no longer written to log.txt (logs are on by default and users share them): curl logs only header names.
- host tests: quick pass · nro: built · switch: pending (CheatSlips sign-in, download, log-out; log.txt has no token)

## v0.14.121 — Kefir version comes only from /switch/kefir-updater/version
- `getHatsVersion` (HATS_VERSION.txt / HATS-*.txt in the SD root) removed; it was a fallback of `getKefirVersion` from the HATS pack, not ours. No version file → the header shows no Kefir, the Updater shows "not installed" and the changelog lists only the target version (0.14.120).
- Cheats data folder /config/hats-tools → /config/kefir/cheats (CheatSlips token, cheats-db cache, metadata cache, payload-launch.ini); app start moves the old folder once when the new one does not exist. The hekate entry the Hub writes for a payload reboot is now [Kefir Hub] instead of [HATS Payload].
- host tests: quick pass · nro: built · switch: pending (CheatSlips login survives the move; payload reboot entry name in hekate)

## v0.14.120 — drain time survives Hub restarts, time after 0 %; SD space check before Kefir/firmware downloads
- Calibration state file gains drain1/2_at, zero1/2_at, alive1/2_at (`wizard::NoteDrain`, `AfterZero`, host test): "Draining for" counts from the first drain start of the cycle, not from the last Hub start; the first 0 % the console shows (psm, also the big number now) is kept, alive is written every 30 s; the page shows "Running after 0% for", the wizard's done cycle shows "after 0%: N min".
- Crash fix (report from a console with plain Atmosphère, 0x767 right after "changelog_full" downloaded): without /switch/kefir-updater/version the Kefir changelog listed versions 1..927 and drew every line, overflowing the GPU command buffer. Now an unknown installed version lists only the target (`kefir_changelog_range.hpp`, host test) and `RenderChangelogText` draws only lines inside the visible area. Reproduced on .69 with 0.14.120 before the fix (version file renamed).
- 0 % counts when psm or the gauge reads 0 (on .141 HOS still showed 1 % with the gauge at 0 % and 4 min left).
- Header: a blue "LOG" badge next to MTP/FTP while logging is on (default on since 0.14.117). Updater: "Current Kefir: not installed" instead of "Not Found" when /switch/kefir-updater/version is missing.
- Updater: Kefir needs 700 MB free on the microSD, firmware 1000 MB; below that a box shows free and needed MB and nothing downloads. Firmware/Kefir prompts and error titles are i18n.
- host tests: quick pass, test_battery_wizard, test_kefir_changelog_range pass · nro: built · switch: LOG badge seen on .69; pending: changelog without version file (.69), drain to 0 % with a Hub restart, a near-full SD

## v0.14.119 — battery drain: live CPU, GPU, power and temperature charts
- Drain page: four charts that scroll every 250 ms over 30 s (Task Manager style): CPU (one line per load core, from `svcGetInfo(IdleTickCount)` read on that core), GPU (nvgpu `PMU_GET_GPU_LOAD` 0x80044715 on /dev/nvhost-ctrl-gpu), power in W (VCell × Current), temperature with the 60 °C line. The slow charge graph is gone; elapsed time has seconds; the status line says the Hub loads the CPU and GPU. 0.14.118 (bar meters) was a test build only.
- host tests: not run (UI only) · nro: built · switch: .141 shows CPU 100/100/100 %, GPU 96 %, 3.3 W, 39.7 °C (screenshot)

## v0.14.117 — interface translation picks the fitting system language; updater texts translated; logs on by default
- Translate Interface: "Load translations" runs without Hold A (the English-only "Fetch translations …" prompt is gone). A translation goes over the current system language only (`translation_match.hpp`, host test): US/EU in NX-Translation is the language variant (en-US/en-GB, es-419/es, fr-CA/fr, pt-BR/pt), the old code compared it with the console region and showed every option on a miss. One fit → one "X replaces Y, reboot" box (+ the other-firmware warning in the same box); no fit → the system languages it replaces and the path to the language setting in the system's own words (English from NX-Translation english.txt). Reinstall: a file the system holds (TargetLocked) no longer aborts — the delete skips it, `CopyFileSimple` accepts it when the bytes are the same (0xE02 on .89 while the translation was in place).
- Updater: offline shows "No internet connection …" instead of "Failed to load updater lists."; Downloading/Extracting/Copying/Removing lines are i18n. Logging (`log_enabled`) defaults to on during development (owner turns it off for release). Drain: the load circles are drawn under the page background (0.14.116, not shipped alone).
- host tests: not run (WSL down, D: full) · nro: not built · switch: pending (.89 translation reinstall, offline updater, drain look on .141)

## v0.14.115 — battery drain screen: a live battery, the time left and a charge graph; no dimming
- Drain page: a big battery that fills by charge (green → orange → red, it pulses under load), "Draining for", the gauge's time to switch-off (TTE), mV · mA · °C, a one-hour charge graph (a point every 20 s); 80 full-screen gradient circles a frame drawn over the page. Dimming off with `lblDisableDimming` + idle detection `ExtendedUnsafe`, re-applied with full brightness every 10 s; both restored on exit.
- host tests: not run · nro: built · switch: drain runs on .141 (−778 mA vs −634 mA in 0.14.114, log "drain load on"); no dimming over a long run pending

## v0.14.106 — Fan curve: live preview in the menu, the fan module only after Apply
- The fan curve menu drives the fan itself (tc off while it is open), so each edit is heard at once, and the marker shows the fan's actual speed. Apply writes the [tc] keys; on leaving the menu Kefir Hub starts the fan module from romfs and deletes its files right away, so it runs until reboot only (tc applies the saved curve at boot) and can never autostart. Before the module is stopped, the menu takes the fan; the module no longer writes fan_status.bin every 500 ms or re-reads the ini. The sensor reader keeps one ts session instead of one per frame.
- host tests: pass (the i18n completeness contract already failed on master) · nro: built · switch: 50.69: preview heard; module-after-Apply and the reboot check pending

## v0.14.102 — Kefir Settings: 40MB Memory only where it still matters
- Kefir Settings → 40MB Memory (`settings_kefir.cpp`) is shown only on firmware below 23.0.0 or Kefir below 926 (an unreadable `/switch/kefir-updater/version` keeps it shown): Atmosphère 1.12.1 in Kefir 926 already gives 40 MB on 23.0.0+. Docs: drafts on the EN/UK Kefir Settings pages.
- host tests: pass (quick) · nro: not built · switch: pending (Kefir 926 on 23.0.x hides it; firmware < 23 shows it)

## v0.14.114 — battery drain under load for the calibration cycles; homebrew icons nvjpg cannot read go to stb
- Calibration steps 3/4: A opens "Battery drain" (`battery_drain.cpp`): full brightness, no dimming or sleep, 3 CPU cores busy at the lowest priority, the GPU filling the screen with 40 gradient circles a frame; the load pauses on the charger, in the dock and above 60 °C (until 55 °C). Boot notice only (Ultrahand shows a .notify file at once, so `ArmReopenHubHint(msg, false)` writes just the boot hook): "put the console on the charger until 100%, then open Kefir Hub …"; it is cleared when the wizard counts the cycle. 700 small circles a frame overflowed deko3d's command buffer (crash in dkCmdBufBindTextures on .141, 0.14.113 test build).
- `jpeg_probe.hpp` (host test): nvjpg only for baseline 8-bit JPEGs with luma 1x1/2x1/2x2 and chroma 1x1 or grayscale; the rest (4:4:0 like the NFS Most Wanted port icon, progressive, 4:1:1) is decoded by stb_image — in ImageLoadIcon, ImageLoadFromMemory and ImageLoadFromFile.
- host tests: pass · nro: built · switch: .141 NFS Most Wanted icon now correct; drain screen paused on the charger; drain under load pending

## v0.14.112 — shorter calibration texts; the reset box shows the real time to a full battery
- The wait text changes only with the state (a new text restarted the box's clock, so it showed "1 s left"); the % stays beside the bar. Box title "Battery calibration reset", step names "1. Other MMC checked" … "5. Match in the other MMC" (they were cut off), the instructions are in the hints and on A.
- host tests: pass · nro: built · switch: .141 emuMMC reset ran from the wizard after the wait (15:41, table v2 'A', 0x0): FullCap/FullCapNom/DesignCap 0x1C20 (3600 mAh), model = factory, MiscCFG 0870 (bit 15 clear), Status 0, Cycles 0x0061, copy = chip with 371.96 cycles, RepSOC 94 % = VFSOC 94 %; page: 3600 / 3600 (100%), "other MMC differs" until step 5; sysMMC Match already done by the user (cycles 371.96 both)

## v0.14.111 — Battery calibration wizard: the steps with their state, A runs or explains each
- + on the Battery page opens "Battery calibration": 1 open the page in the other MMC, 2 reset battery calibration to factory values, 3/4 two cycles, 5 match in the other MMC, finished; done steps green, the next one orange. Progress lives in `/config/kefir/battery/calibration.txt` (both MMCs); a cycle counts once 90 % was discharged since the last step (HOS cycle total: copy + chip delta) and the console is at 100 % on the charger, so the Hub need not run while it drains (`battery_wizard.hpp`, host test). "Reset from factory data" is now "Reset battery calibration to factory values"; the wait line says "Battery charge: N%" and hides the transfer speed/ETA. Rows can carry an action (system_info::Row::action).
- host tests: pass (test_battery_wizard) · nro: built · switch: pending (.141)

## v0.14.110 — Reset from factory data waits on the charger for 100 %, then resets by itself
- Instead of refusing below 100 %, the reset box says "Connect the charger" / "Charging to 100%, then the reset starts by itself" / "Topping up the cell" with the % bar, keeps the console awake and runs the reset when charger + 100 % + 4.1 V hold; B cancels ("the chip was not changed").
- host tests: pass · nro: built · switch: .141 waiting screen at 60 % on the charger (reset itself pending); the ETA/speed line of the box is meaningless here (to hide in the wizard)

## v0.14.109 — Battery → Calibrate: reset from factory data, restore from the last backup, match the other MMC (F.18 stage A)
- `battery_write.cpp` (+ on the Battery page): BDF X as the step list in `battery_init.hpp` (7 tables byte-for-byte from bdf.nro, host test), gated on charger + 100 % + > 4.1 V, backup first, model table re-locked on a failed verify; afterwards MiscCFG bit 15 is cleared (psm restores a MMC's old copy into the chip only while it is set, psm-fw NOTES) and this MMC's copy takes the new model with the larger cycle count of the two MMCs. Restore = BDF Y from the newest `<stamp>-<mmc>.cal`. Match = no chip write: this MMC's copy = chip model, cycles = max of both MMCs. `FuelGauge::Read` is now one i2c command list like BDF: two calls let psm's reads in between and returned another register (a false POR flag on .141). set:sys is opened by the write code itself.
- host tests: pass (test_battery_init) · nro: built · switch: .141 emuMMC: two reads identical, Restore (no-op) 0x0, Match 0x0 (cycles 371.96); Reset pending (needs charger and 100 %), Match in sysMMC pending

## v0.14.108 — Battery: capacity under 90 % of design is desync, shown first in orange; MMC cycle counts compared; donor links never offered on sysMMC; a second Hub copy can be launched
- Battery: "Full capacity / design" is the first verdict row, orange and "desync" under 90 % (user rule); the other MMC's cycle count is compared (.141: emuMMC 371.96 vs sysMMC 294.97, both copies' model equal); A on a row shows its help (A on a caption toggles). Account link: the launch offer is skipped on sysMMC; a manual link on sysMMC warns about the ban first (Back is default). Homebrew: the second-Kefir-Hub-copy question has Keep / Launch / Delete, Launch default (debug copies).
- host tests: pass · nro: built · switch: .141 battery verdict shows 3032 / 3600 (84%) orange and cycles 371.96 / 294.97 orange; sysMMC link guard and the copy Launch button pending

## v0.14.107 — Battery: the % check counts on battery, not only at rest; the console's own % shown
- A Switch in use always draws 0.5..1 A (.141: -638 mA, -457 mA), so the "at rest" (< 100 mA) rule never fired. Now any time it is not charging counts; charging stays a hint. New row "Charge on the console screen" (psm). uk: "Remaining capacity" was «Залишок пам'яті» (memory) → «Залишковий заряд».
- host tests: pass · nro: built · switch: .141 on battery 12:03: screen 85 %, chip 84 %, by voltage 78 %, -457 mA → no sign; emuMMC copy = chip; sysMMC not checked yet

## v0.14.106 — Battery page compares the chip with the other MMC's copy and checks the % against the voltage
- Every open saves this MMC's set:sys copy to `/config/kefir/battery/<mmc>-copy.cal` (32 bytes: batt.cal + time) and compares the chip with the other MMC's file: "Chip vs other MMC's copy: differ" is a desync sign, no file yet = "Other MMC: not checked". Reported % vs %-by-voltage (RepSOC / VFSOC) 10+ points apart at rest (|AvgCurrent| < 100 mA) is a sign; under load only a hint. "No sign" now only when nothing is left unchecked. Factory tables are not used as a verdict: the chip learns RCOMP0/TempCo/QR tables in normal use (.69 healthy, TempCo far from factory). MTP: wait 20 s for a PC; only the Address state (a PC installing its driver) extends it, up to 60 s. A 5 V charger on .141 holds the port in Default, so Default does not count.
- host tests: pass · nro: built · switch: .141 charger: "no PC answered in 20s (state 3)", MTP off; page: verdict + "Other MMC: not checked", 84 % / 76 % while charging; MTP with a real PC not re-checked (.69 is not to get battery builds); pending: page in sysMMC, % with the charger out

## v0.14.105 — a plain 5 V charger no longer reports "Computer connected"; a collapsed capacity is a desync sign
- `app_usb.cpp`: a 5 V charger and a PC both read as a LowPower charger, so auto MTP started and said "Computer connected" for a charger. The notice now waits until the PC configures the USB device; with no answer in 8 s MTP stops and the port is freed. Battery: learned FullCap below half the design capacity = "Desync: learned capacity" (and whether the saved copy is as low); 50..70 % stays wear.
- host tests: pass · nro: built · switch: .141 with a 5 V charger: "no PC answered in 8s: a charger only; stopping MTP", MTP badge off

## v0.14.104 — Battery page: the system's copy is read through its own set:sys reference
- The Hub keeps no set:sys session open (every module opens and closes its own), so 0.14.103's GetPtmFuelGaugeParameter failed, the page compared the chip with itself and the backup refused. The page now opens set:sys itself; if the copy still cannot be read it says "Not compared" instead of "no sign", and the backup keeps the chip dump (.cal with 0 cycles).
- host tests: pass · nro: built · switch: .69 emuMMC: copy read, 9 parameters equal, verdict "no sign"; X wrote 24-byte .cal (decoded = page values, 25.89 cycles) and the .txt dump

## v0.14.103 — Tools → Battery: fuel gauge against this MMC's saved copy, verdict, backup (F.18 step 1)
- Read only. `battery_page.cpp` reads all 256 MAX17050 registers, set:sys PtmFuelGaugeParameter and cycle reliability, set:cal battery version and lot, CAL0 0x4310; `battery_gauge.hpp` (host test) packs the BDF batt.cal and diagnoses: restore flag (MiscCFG bit 15), POR, chip ≠ saved copy (named), version mismatch, Lite cycles, low learned capacity. X writes `/config/kefir/battery/<stamp>-<mmc>.cal` + `.txt`. `FuelGauge` moved to `fuel_gauge.hpp` (System information unchanged). sysinfo::Menu got a titled variant with an X action.
- host tests: pass (test_battery_gauge) · nro: built · switch: pending (.69: chip rows = System information Battery; backup .cal = page values)

## v0.14.102 — an update older than the installed one asks before it is skipped
- yati: a patch with a lower version than the installed one asks through the new `InstallProgress::PromptDowngrade` (DBI USB and local queue: "This update (v2) is older than the one on the console (v6). Install it? ... Some mods need an older update."); No or any other installer keeps the old skip. "Allow downgrade" on still installs it without asking.
- host tests: pass · nro: built · switch: .69 has allow_downgrade=1, so Backpack Hero v6 → mod's v2 went through without the prompt (v6 removed, v2 + mod installed, 3 bundle files); the prompt itself is pending (needs allow_downgrade=0)

## v0.14.101 — 60FPS/GFX cheats per game, added by name; «чіти» in Ukrainian
- Cheats → Download 60FPS/GFX Cheats (`cheats_gfx_pack.cpp`): the pack is read in memory; a check list shows only installed games it has cheats for (for the installed version / other versions only / not checked, Build ID from the cache or the installed NCA); only ticked games get cheats, merged by name into their files (`MergeCheatText`), so the user's cheats and other games stay. PC Install: a microSD bundle shows "Writing files to the microSD" instead of the last package's step. uk: «чити» → «чіти» (46 strings, 6 doc pages), glossary rule extended.
- host tests: pass (test_cheat_text: merge, pack paths) · nro: built · switch: pending (picker shown on .69 before the Build ID fix: BOTW listed)

## v0.14.100 — PC Install (USB) writes a release's ports, translations and mods to the microSD
- DBI Backend Qt 2.9.11+ sends each chosen option of a release as `<game> - <option>.kefir-sd.tar`. New `sd_bundle.cpp` reads it as one stream (live queue, retry and status as for packages) and writes the members to the microSD; an archive member (zip/7z/rar) is extracted with its `.kefir/rules`. Never written: `Nintendo/`, `emuMMC/`, `bootloader/`, and a port's existing `save/` files. `archive::ExtractMapped` = the extractor with an entry map and the install progress interface; the file browser's Extract is unchanged.
- host tests: pass (new test_sd_bundle_rules) · nro: built · switch: pending (DKC: 3 stubs + 3 ports; Phoenix Wright zip mod)

## v0.14.099 — wide check lists with scrolling descriptions; «тікети» in Ukrainian
- `PopupList`: check lists and two-line rows use the full width (1180 px); the selected row's description scrolls when it does not fit; every bottom list is clipped between its two lines, so no row draws over the header line. uk.json: «квиток» → «тікет» (10 strings); translate.py rule 10 keeps it.
- host tests: pass · nro: built · switch: pending (.69: Tools → Clean system junk)

## v0.14.098 — "No" to PC Install holds for the whole cable connection
- `app_usb.cpp`: after "No" the Hub starts MTP; DBI Backend then sees MTP and drops its marker, so a second "Stop MTP and open PC Install?" came 1–2 s later. A "No" to either question now holds until the cable is unplugged; the backend's marker is removed without asking (logged).
- host tests: not run (UI flow only) · nro: built · switch: pending (.69: plug in with DBI Backend running, answer No)

## v0.14.097 — Clean system junk opens from the bottom with tick boxes and a "Start cleanup" row
- `PopupList` gets a check-list mode (`SetChecks`: A toggles a row's tick box and keeps the list open; later rows act) and a second, smaller line per row (`SetDescriptions`). Tools → Clean system junk uses it instead of the right sidebar, where the long names did not fit. Docs: system-tools EN/UK; the install page no longer quotes the old ban-warning text.
- host tests: pass (quick) · nro: built · switch: pending

## v0.14.096 — PC Install (USB) opens at once after "+" on the backend's request
- `app_usb.cpp`: after the MTP-marker prompt the Hub ran a USB probe and opened PC Install only on the next one-second USB poll (~1.5 s). Now it stops MTP and opens PC Install (USB) at once; the screen waits for the PC and fills the queue itself. A finished cable-connect probe is picked up on the next frame instead of the next second.
- host tests: not run (UI flow only) · nro: built · switch: pending (backend asks for PC Install while MTP runs)

## v0.14.095 — restoring a Cache save (YouTube) creates the missing Cache storage
- A Cache backup (DBI letter C, e.g. YouTube `01003A400C3DA000_C_…zip`) with no Cache storage on the console failed with "only Account, Device and BCAT". Now the slot is created like DBI does: Cache type, the backup's slot index, SD (SdUser) when the backup came from there, sizes from the backup or the game's cache_storage_size/journal, owner from the backup.
- host tests: pass (quick; test_save_bundle_util Cache cases) · nro: built · switch: pending (restore YouTube with no cache present; YouTube keeps its data)

## v0.14.094 — the HOME icon notice and the sysMMC ban warning explain themselves
- Auto forwarder notice (emuMMC only): why the icon (applet = little memory, NSZ can fail), what to do (open Hub from the icon next time), what it is (only starts /switch/kefir-hub.nro). sysMMC ban warning: what Nintendo sees, which services can be banned, emuMMC is safer. Ukrainian wording fixed by hand. plan.md F.18: battery desync root cause and the agreed fix.
- host tests: pass (quick) · nro: built (0.14.095) · switch: pending

## v0.14.093 — PC install app found on cable connect: ask before opening PC Install (USB)
- `app_usb.cpp`: when the USB probe found a waiting PC install app, the Hub opened PC Install (USB) without a question; only the MTP-marker path asked. Now: "A PC install app is waiting. Open PC Install (USB)?" — Open (sysMMC ban warning applies) / No (frees the port, starts MTP).
- host tests: not run (UI flow only) · nro: built · switch: pending (DBI Backend running, plug the cable)

## v0.14.092 — Saves → Backups grid: same 10 px row gap as the other tabs
- The Backups grid kept a 60 px gap under every row for source labels. Now 10 px like Installed/Deleted games; the first source label stays above the first row, every later source gets an empty row for its label.
- host tests: pass (quick) · nro: built (0.14.092, all three) · switch: pending

## v0.14.091 — jobs over many items: thin item bar on top, thick whole-job bar below; bulk save backup gets it too
- `progress_box_draw.cpp`: with a whole-job bar the current item's bar is thin and on top, the job's bar thick at the bottom with "Done: N / M". Bulk save backup (and `BackupSavesOn`) now sets the whole-job bar when more than one save is backed up.
- host tests: pass (quick) · nro: built (0.14.092, all three) · switch: pending

## v0.14.090 — installing is always allowed; on sysMMC a ban warning before each install
- Removed Settings → Install "Enable sysMMC/emuMMC" and the "Installing is disabled, enable now?" prompt. On emuMMC nothing is asked. On sysMMC every install (file browser, A on NSP/XCI, forwarders, game card, Ownfoil, Console Transfer receive, PC Install USB) first shows the ban warning: Back / Install / Don't show again. Settings → Install → "Ban warning on sysMMC" (ini `install_ban_warning`, default on) turns it back on. MTP/FTP stream installs still ask nothing. Docs: enable steps removed, warning drafted (shots `install-index-ban-warning`, `install-index-settings-install` to take).
- host tests: pass (quick) · nro: built (0.14.092, all three) · switch: pending

## v0.14.089 — romfs.bin packing: Stop works inside a large file
- `romfs_pack.cpp`: Stop was checked only between files, so one 2 GB mod file was packed to the end after Stop was confirmed. Now checked on every 1 MiB write. Found on the console.
- Console check (.69, FAT32 card, AMS 1.12.0): both menu entries shown; 3784 entries packed in ~4 s and 40784 entries (40005 files) in ~33 s, images byte-identical after hactool extract; a 4.5 GiB image (BigFile on FAT32) packed in 140 s, the file inside hashes right; fs.mitm serves all 3005 files of a packed romfs.bin with the right sha256 (read through the Hub title's own romfs); a batch of two packs the largest first and forecasts only the largest; Stop leaves `romfs/` and no `.part`; a 40k-file folder frees ~2.4 GB of FAT32 clusters.
- host tests: pass · nro: built · switch: verified (pack, hactool, fs.mitm read, BigFile, Stop, batch); not checked: a game started with a 40k-file romfs.bin, the "not enough space" refusal

## v0.14.088 — pack a mod's romfs folder into romfs.bin
- Games → details → **+** → "Pack into romfs.bin", and the file browser in `/atmosphere/contents` (several title folders at once): `<id>/romfs/` becomes one uncompressed `<id>/romfs.bin` that Atmosphère's fs.mitm layers like the loose files. One dialog first: keep or delete the folders. Free space is forecast before writing (delete: the largest image, packed first; keep: all images) plus 64 MB, and checked again per title; the image is written as `romfs.bin.part` at full size, renamed, then the folder is deleted. File data is ordered by full path, as fs.mitm requires. Hash helpers shared with `owo_romfs.cpp`.
- host tests: pass (new `test_romfs_pack_layout`; a 3051-entry image extracts byte-identical with hactool) · nro: built · switch: pending (fs.mitm reads the image in a game, >4 GiB BigFile, 40k-file pack time, delete after pack)

## v0.14.087 — log lines carry uptime in ms
- `log.cpp`: each line is `[HH:MM:SS <uptime s>.<ms>]`, so gaps between lines are measurable. Used to time MTP: copying 1000 × 4 KB files from Explorer, the console spends a flat ~15 ms per file; the wait for the PC's next command grows with the files already in the folder (9 ms → 349 ms; 100 files into a 1000-file folder wait ~330 ms each). FTP to the same folder stays flat at ~40 files/s. The slowdown is on the Windows side; DBI 912 answers the same MTP queries from memory too.
- host tests: not run (log format only) · nro: built · switch: verified (.69, title mode)

## unreleased
- docs: battery calibration drafts: the drain is full load and brightness down to 3.2 V (v0.14.308).
- docs: romfs.bin verified in a game on .69 (Kefir 925): SteamWorld Dig 2 ran with a Hub-packed image holding all 412 of its own files plus 40005 extra (40417 entries, fs.mitm build in game memory); a one-file mod packed by Hub changed the in-game "Use" prompt; an image with data out of fs.mitm's order made the game start without mods and Ultrahand showed the Kefirosphere "mods not applied" notice; packing refused with "not enough space" (keep: sum of images) and went through (delete: largest image) on a card filled to 73 MB free.
- fix: Kefir update changelog: the red "scroll to the bottom" hint wraps in the space left of Install instead of running under it; code spans drop their backticks (grey marks them), so a wrap no longer leaves a lone backtick. No version bump: lands on top of 0.14.092 from a parallel session. switch: verified (.69, Kefir 925 changelog dialog).
- docs: plan.md F.18 — battery gauge tool (Battery Desync Fix reversed, queued).
- docs: plan.md F.16 — delete homebrew together with its folder and forwarders (queued, not started).

## v0.14.086 — Bulk restore: no list in the confirmation, a whole-job bar, big saves last, "Checking backups N / M"; HOME icon stays first after installs
- Owner on .85: the confirmation showed 6 of 40 rows (pointless: the user just picked them) → "Saves to restore: N". `ProgressBox::SetOverall(done, total)` draws a second bar "Done: 3 / 40 · %" above the item bar (box 360 px). `ExecuteRestore` orders the saves by backup size (`BackupBytes`: archive size or the files of a folder), smallest first, so a full console memory hits the big ones last. `PlanRestoreCreation(…, step, count)`: "Checking backups..." + "i / N" in a bulk restore (was "Checking backup..." per save).
- Owner: after installs the Kefir Hub HOME icon ended up last. After each pushed application record, a Hub running as a title calls `nsTouchApplication(own program id)` (yati_metadata.cpp) so its icon stays first. Unverified that HOME sorts by this event.
- host tests: pass (quick) · nro: built · switch: pending (.85 bulk restore; HOME order after an install in title mode).

## v0.14.085 — Bulk save restore: names, keeps going past a failure with a report, "Without a copy", no needless warnings
- Owner on .85: the confirmation listed "Title <id> → New slot (user)", one failure stopped the rest, and it always said "close the running game and disable MTP". Now: `ShowRestoreConfirm` loads the control data of each target and lists "• Game — user"; `ExecuteRestore` records each failure (`RestoreFailureReason`: save in use, backup does not match, raw save file, error code) and goes on; the end shows "Restored: N / M" and "Not restored:" with reasons, a note for a kept empty new save, and where the safety copies are. A third button "Without a copy" sets `Entry::skip_recovery`, which skips the recovery archive in `RestoreSaveZip` (folders go through it too). The game note shows only when Kefir Hub runs as an applet and a game is suspended (`account_link::HasSuspendedApplication`, now declared); the MTP note is gone (`haze::ReleaseSaveMounts` already refuses while a PC holds a save).
- host tests: pass (quick) · nro: built · switch: pending (.85 bulk restore).

## v0.14.084 — Screensaver: the whole block drifts in one whole-pixel step
- Owner: the saver moved pixel by pixel and its parts did not move together. Text glyphs land on whole pixels (fontstash) while bars and lines took fractional positions, so at the slow drift they stepped apart; the speed graph also stayed at the screen centre horizontally. Now the drift centre is rounded to whole pixels and the graph sits on it like the rest.
- host tests: pass (quick) · nro: built · switch: pending (saver on an install or a long job).

## v0.14.083 — Backups: restore goes to the backup's own user without a question; Backup actions in START; owner caption fits
- Owner on .85: a bulk restore asked "Restore for user" with one user ticked, although the backups were made with the same users. `MatchBackupUser` (`save_user_match.hpp`, host test `tests/test_save_user_match.cpp`): same uid, else the one console user with the backup's nickname (`backup_owner_name`), else ask. Used in `RestoreSingleBackupGroup` and per save in `PromptBatchRestoreTargets` (`auto_match`, off for the collision re-ask and "Choose for each save"). New A-menu item "Restore for a specific user" (force picker). The archive-picker path now keeps the uid by value (it held a pointer to a local that the deferred callback read).
- START on the Backups tab: "Backup actions" (opens the A menu) replaces "Restore". The owner strip under a tile shrinks to 12 px when long, then scrolls on the selected tile (`m_owner_strip_scroll`) instead of a centred text cut on both sides.
- host tests: pass (test_save_user_match; quick) · nro: built · switch: pending (.85: bulk restore with the same users, Restore for a specific user, START → Backup actions, caption).

## v0.14.082 — Saves without data: clearer prompt
- Owner on .85 (0.14.081 worked: 42 records found and removed) found the prompt clumsy; the Ukrainian last sentence was broken. New text: "Saves without data: N" + "Only their records are left: the data is gone from the console. This happens after the user partition is formatted, for example when a compressed emuMMC is made. Such saves cannot be backed up or restored. Remove the records?"; Ukrainian set by hand (the translator wrote a non-word).
- host tests: pass (quick) · nro: built · switch: 0.14.081 removal verified on .85; text pending.

## v0.14.081 — Saves: records without data (USER formatted, e.g. compressed emuMMC) can be deleted, and are offered for removal once per run
- Owner on 192.168.50.85: deleting such a save failed with 2002-1002 (0x7D402, TargetNotFound): the save index (SYSTEM) keeps the record, fs looks for `/save/<id>` on USER first. `DeleteRecordWithoutData` puts an empty stand-in file there and deletes again (removed again if that fails); `DeleteLiveSaveEntry` uses it on TargetNotFound in the User space. `OfferToRemoveRecordsWithoutData` runs in the first save scan of a run: User-space records whose file is missing (only PathNotFound counts) → explanation, Keep / Remove, progress, "Removed: N / M", rescan. New `FsError_TargetNotFound`.
- Hypothesis (fs needs the file to exist to drop the record) not proven on hardware yet; the stand-in is removed if the delete still fails.
- host tests: pass (quick) · nro: built · switch: pending (owner's .85 with broken saves).

## v0.14.080 — Tools → Tools → Check game updates (the Kefir Updater "Outdated titles", back in the Hub)
- Owner request. Downloads switch-cheats-db `versions.json` (the list Kefir Updater used; 21121 titles, 3.6 MB), reads installed games with `hats::detail::EnumerateInstalledGames()` and shows the outdated ones on a `SystemToolsMenu(title, rows)` page: name, "v<installed> → v<latest>" (update number, version >> 16, as in the ownfoil views), a caption with the count and one with the games the list does not know (not checked). Nothing to update → a notice. Pure part `game_updates.hpp` (`FindOutdated`, `UpdateLabel`) with `tests/test_game_updates.cpp`. New results `GameUpdatesListDownload/Parse`. The page shows 11 rows and scrolls.
- Known edge: a game record whose content is not on the card reports version 0 and can show as outdated. Coverage is what the cheats DB knows (games with cheats), like Kefir Updater.
- host tests: pass (test_game_updates; quick) · nro: built · switch: pending (.103 busy with the fill, .69 offline).

## v0.14.079 — Refactor: SystemToolsMenu moves to system_tools_menu.cpp (no behaviour change)
- tools_menu.cpp was 605 lines (limit 600); the system tools page and its helpers (ComingSoon, OpenCleanup, FillSdWithZeros, Tool) move as they are. tools_menu.cpp 400, system_tools_menu.cpp 233.
- host tests: not run (move only) · nro: built with v0.14.080 · switch: n/a.

## v0.14.078 — Tests: deslop findings in the Python tests removed (18 -> 0)
- Owner ran /deslop on Kefir Hub: the Picoripi deslop engine over this checkout (74 Python files) found 14 `setattr` with a literal name (mutator lambdas repeating the field name: now a (field, value) table and one `setattr`), 2 duplicate cancel lambdas (one hook factory) and 2 "generic substring" hits (set membership: now one subset check).
- host tests: pass (the 4 touched tests) · nro: not built (tests only) · switch: n/a.

## v0.14.077 — Saver shows current speed; USB PC install: Back closes when the PC is gone, faster exit; safer Hub and Kefir updates
- Saver of a long job: `SaverInfo::now_mib` (the plot's "Now") shown as "X MiB/s (Average Y)" (owner on .103; installs keep one figure). 0.14.076 was skipped (built while sources changed).
- USB PC install (owner: Back after the graph shows the queue list even with no PC, and leaving it freezes ~3 s): Back on the summary closes the session when `usbDsGetState` is not Configured; `dbi::Menu::~Menu` re-signals the USB cancel every 50 ms until the worker exits (the self-clearing event woke only one of the blocked transfers: live-queue poll 1 s + finish 0.25 s); `[PERF]` for the usb source close and the usb drive re-init.
- Updates (audit of Kefir/Hub update edge cases): Hub self-update checks the NRO header and its size and swaps through `<dest>.new` (a cut download or a full card no longer leaves a broken Hub); the download temp file is truncated on open; firmware install: Stop works while preparing and is deferred during the apply; Kefir install extracts to `/kefir.new` and replaces `/kefir` only after a complete extract.
- host tests: pass (quick, i18n contract) · nro: built · switch: pending (USB install Back with/without PC; [PERF] lines; Hub update; Kefir update).

## v0.14.075 — Progress box: figures change once a second; Minus / inactivity timeout starts the screensaver for long jobs
- Owner on .103 (0.14.074 fills fine): the figures flickered several times a second before the speed settled. Now the samples are taken once a second and Average / Time left are computed with them, so every number moves once a second (the graph keeps 120 s of history).
- Owner request: a screensaver for long jobs, handy on OLED. A box with the speed graph (fill with zeros) gets Minus "Screen off" in the footer and also starts the saver after the "Inactivity timeout" of the settings; the saver shows the action, the step with written / total, average speed, time left, time elapsed, the bar and the write graph (read line hidden, `SaverInfo::has_read`); the "Installed" counter is shown only when there are packages. Any input brings the box back without stopping the job.
- host tests: pass (quick) · nro: built · switch: pending (fill on .103: Minus, wake, timeout).

## v0.14.074 — Fill with zeros: screen kept on by user-activity reports; a 1 ms pause per MiB lets other card users in
- On .103 (0.14.073) the UI froze at "Time elapsed 4s": that was the test tooling (a screenshot written to the card from the UI thread, plus the Scripted input file poll every 100 ms), queued behind the fill. The screen still dimmed although the media playback state was set (Hub started from the Homebrew Menu). Now the fill loop calls `appletReportUserIsActive()` every 10 s and sleeps 1 ms after each 1 MiB write.
- host tests: pass (quick) · nro: built · switch: pending (fill on .103 with Scripted input off: no dimming, B responds).

## v0.14.073 — Fill with zeros on a slow card: the UI no longer waits on the card; graph shows time elapsed and time left
- Seen on 192.168.50.103: during the fill the screen went off, and after waking it the Hub did not react to buttons (restart needed). Likely cause: `MenuBase::GetPolledData` asks the card's free space every 15 s on the UI thread, and that call waits behind the fill's writes, so input, HOME and sleep/resume stall. Now the periodic storage poll is skipped while a ProgressBox is active (explicit refreshes stay).
- Owner request: the graph column shows Now, Average, Time elapsed and Time left; with the graph shown, the time left under the bar also uses the average speed.
- host tests: pass (quick) · nro: built · switch: pending (fill on .103: buttons respond, screen stays on, figures move).

## v0.14.072 — Speed graph: "Average" of the whole transfer under "Now"
- Owner request: show the average speed next to the current one. `ProgressBox::m_transfer_start` resets with each new transfer; average = written / time since. Applies to every progress view with the graph (fill with zeros).
- host tests: pass (quick) · nro: built · switch: pending.

## v0.14.071 — Fill with zeros: a growing plain file instead of one card-sized placeholder; no sleep; leftover removed at start
- Seen on 192.168.50.103 (slow card): step 1, one `ncmContentStorageCreatePlaceHolder` for ~48 GB, ran for minutes with no progress, Stop could not act and the card (FTP, log) was blocked. Now `/kefir-hub-zero-fill.tmp` (BigFile) grows by 1 MiB writes: progress, graph and Stop from the first second; 2 steps. The file is not encrypted, so the card gets real zeros. Auto sleep and dimming are off during the fill. `zero_fill::RemoveLeftover()` deletes the file at Hub start and before each fill.
- host tests: pass (quick, i18n contract) · nro: built · switch: pending (fill on .103: progress, Stop, no dimming; leftover removed after a forced restart).

## v0.14.070 — FTP: the one-time turn-on of 0.14.069 is removed
- Owner: keep it as before. FTP is on by default (0.14.068); a saved choice, on or off, stays as it is. 0.14.069 was a test build that turned FTP on once on the test console; it stays only in that build.
- host tests: not run (startup only) · nro: not built · switch: pending.

## v0.14.069 — FTP: a console with an old "off" default gets it turned on once
- Owner: FTP not on by default is a bug. 0.14.068 changed the default, but a config that was ever saved holds `ftp_enabled=0` as if chosen, so existing consoles (the test console 192.168.50.103) stayed off. Now, once per console (`config/ftp_on_by_default_applied`), an off FTP is turned on at start; switching it off afterwards sticks. This also turns it on for someone who had it off on purpose (anonymous access to the card), once.
- host tests: not run (startup) · nro: pending · switch: pending (FTP on :5000 after the first start of this version).

## v0.14.068 — Fill with zeros shows a speed graph and steps; "Clean system junk" is fail-closed; FTP is on by default
- **Fill free SD space with zeros** (owner: the stall after a stop was unclear). The progress box has a write-speed plot (grid in MiB/s, line, "Now") like the install view (`ProgressBox::SetShowGraph`) and three named steps: "Step 1 of 3: reserving the free space (size)", "Step 2 of 3: writing zeros: X / Y" with speed and time left, "Step 3 of 3: removing the temporary file, do not turn the console off...". Stop during step 3 shows that step instead of a frozen bar. `[ZERO]` log lines carry the seconds of every step, to see on a card where the time goes.
- **Clean system junk**, from a read of the code against DBI's cleanup screen (every step is now fail-closed, none of this was reached on a console before): lost content, unused tickets, folders of removed games and saves of removed users do nothing when the installed titles / game records / users could not be read (an unreadable or empty list used to make everything a leftover); an old update no longer deletes files that the newest update shares; the old update's meta file is removed too; every loop checks Stop; a stopped run reports what it did; "Unused tickets" is off by default; the run refuses while an install is open (it deletes unfinished installs). Skipped steps are counted in the result ("Skipped: N").
- **FTP** server on by default (`ftp_enabled` true): a console that never had the setting now serves FTP on port 5000 (anonymous, as before the toggle).
- **Back from a PC (USB) install**, from a read of the exit path (no console timings yet, `[PERF]` log lines added to get them): after a cancel the exit command waits 0.25 s for the PC instead of 3 s (`FINISHED_TIMEOUT_CANCELLED`); turning MTP back on, which scans every save and title, runs in a progress box after the menu is gone instead of freezing the screen on Back.
- host tests: pass · nro: pending · switch: pending (fill on a card with the plot, stop in step 2 and 3, cleanup on a console with games and a card).

## v0.14.067 — First start: the forwarder notice no longer cuts the language list
- Owner report: on the first start the language list was cut by the notice about the HOME icon (forwarder), shown in English because the language was not chosen yet. `forwarder_auto::NotifyUi` pushed an OptionBox through `evman` while the list was open. Now, while `ui::FirstStartActive()`, the notice is not shown: the install notice of the first start is covered by the welcome page (its text now says the icon is being installed), any other notice is kept as a key and shown by `forwarder_auto::ShowDeferredNotice()` when the page is closed, translated into the chosen language.
- 1 changed key (welcome page text). host tests: pass · nro: pending · switch: pending (first start with no language chosen: list, then the page, then no English notice).

## v0.14.066 — Cheats: "Match Build ID exactly" moved to the START options
- Owner feedback: a switch is not a menu row of the Cheats list. The row is removed; **START** on the Cheats screen opens "Cheats Options" with **Match Build ID exactly** (On / Off, `SidebarEntryBool`), and the same switch is in the START options of the game list for "Download Exact Cheats". Behaviour from 0.14.065 is unchanged (off = the closest game version's cheats are written under the game's own Build ID).
- The keys of the two 0.14.065 row subtitles are replaced by one info text. host tests: pass · nro: pending · switch: pending.

## v0.14.065 — Cheats: "Match Build ID exactly" can be turned off
- Owner request: the user must be able to switch the Build ID check off when downloading cheats. New item **Match Build ID exactly** in the Cheats menu (on by default, key `cheats/match_build_id_exactly`). Off: when the nx-cheats-db file has no cheats for the game's own Build ID, the set of the closest Build ID is taken and written under the game's own Build ID (`ParseNxDbCheatsOrClosest`; the notice "Cheats of another game version are used" shows). The database carries no game version, so "closest" is the most complete set, the one listed last on a tie (`PickClosestBuildId`, test `test_cheat_closest_bid`).
- Cheat files hold no Build ID inside (it is the file name and the database key), so nothing is edited in the text; EdiZon loads the file because its name is the running game's Build ID. Codes made for another version may not work.
- 4 new keys (tools/i18n-translate). host tests: pass · nro: pending · switch: pending (download cheats for a game version that is not in the database with the switch off).

## v0.14.064 — Markdown view: code and headings are readable
- Seen on the console (Burnout 3 release notes): code spans and headings were drawn in `ThemeEntryID_FOCUS`, almost black on the dark panel. They (and the quote bar) now use `ThemeEntryID_TEXT_SELECTED`.
- host tests: not run (colour only) · nro: built · switch: pending.

## v0.14.063 — App Store: "Update all apps"; long panel titles scroll
- Owner report: the panel title "AppStore Options" did not fit and was cut off. Every side panel (`Sidebar`) now scrolls its title when it does not fit next to the sub heading (same `ScrollingText` as the rows). New option **Update all apps** in the App Store options installs every entry with the update status, from all sources, one after another in one progress box; a failed app does not stop the rest; the end shows the count (OptionBox on failures or cancel).
- 8 new keys (translations via tools/i18n-translate). host tests: pass · nro: built · switch: pending.

## v0.14.062 — App Store: app descriptions and release notes show formatted text
- The app page's description ([[Details]]) and [[Changelog]] render Markdown instead of raw symbols: bold, italic, headings (three sizes), bullet and numbered lists with nesting, quotes, code, horizontal rules, tables as cells joined by "|". Links show only their text; images and HTML tags are dropped (`<br>` breaks the line); entities are decoded; fenced and inline code stay verbatim. Parser: `markdown_lite` (`sphaira/source/markdown_lite.cpp`, libnx-free, host-tested in `tests/test_markdown_lite.cpp`). The renderer is an opt-in mode of `ScrollableText`; plain mode (cheats, file viewer) is unchanged.
- The console font has no bold or italic face: bold is drawn twice, italic is dimmer. Task-list boxes show as `[ ]` / `[x]`. Emoji depend on the font. Long text still scrolls with the left stick, 4096-character cut as before.
- host tests: pass (full `tests/run.sh`) · nro: built · switch: pending (check bold, headings, list indent, and a long release body on the app page).

## v0.14.061 — App Store: an app found on the card gets an update from any source
- An app that is on the memory card but was not installed through the store (status Local) is now compared with the version of every source (default store, user sources, Ports). A newer version shows the update icon and the app sorts to the top, like any other update (`version::IsNewer`; an unparseable version stays Local).
- host tests: not run (one-line change in the scan) · nro: pending · switch: pending.

## v0.14.060 — App Store: the Recompiles filter is "Ports" and reads the Emu Radar Store
- Owner report: the Recompiles filter was empty. The built-in source `kefir-store` was never created and `sources.json` held only an example. The filter is now **Ports** (ports, recompilations and decompilations together: categories `port`, `recompile`, `decomp`; `Filter_Ports`), the label "Recompiles" is gone (uk: "Порти"). The built-in source is `https://raw.githubusercontent.com/rashevskyv/emuradar-store/main` (`SOURCE_EMURADAR_PORTS`): a catalog built daily from the SwitchPorts list by a workflow in that repository; each package is the NRO only and is fetched from a release asset (`download` field), see the repository README.
- 1 new key ("Ports") in all 26 languages. host tests: pass after the rename (test_appstore_util) · nro: pending · switch: pending (the filter lists the ports once the repository is published).

## v0.14.059 — Offer to delete a second copy of Kefir Hub when it is already the Homebrew Menu
- Owner request: with Kefir Hub installed instead of the Homebrew Menu (Replace hbmenu on exit, `/hbmenu.nro` is Kefir Hub), a Kefir Hub NRO that shows among the apps is clutter. A on it now asks "Kefir Hub is already installed as your Homebrew Menu. This file is a second copy. Delete it?" (Keep / Delete) instead of starting a second Hub (`Menu::OfferDeleteHubCopy`, `homebrew_ops.cpp`). Not asked for the running file, for `/hbmenu.nro`, or when `/hbmenu.nro` is not Kefir Hub. Deleting also removes its star file.
- Owner's condition: the HOME icon must not point at the deleted file. Before the delete `forwarder_auto::PointHubForwarderAtHbmenu()` reinstalls the Kefir Hub icon (title id `05C838DF22834000`) with `/hbmenu.nro` as its target; if that fails the file is kept ("Delete failed!"). The question is not asked when a tile made for this very file exists (`owo_default_title_id(path, path)`, shared with `owo.cpp`), or when the icon is installed and the console is not on emuMMC (the automatic install refuses there too).
- `auto_update.cpp`: when running as `/hbmenu.nro` and no copy exists among the apps, the update goes to `/hbmenu.nro` instead of recreating `/switch/kefir-hub/kefir-hub.nro`.
- 1 new key in all 26 languages (tools/i18n-translate). host tests: not run (UI) · nro: pending · switch: pending (copy of Kefir Hub in /switch with Replace hbmenu on: A asks; Delete removes it; Hub still starts from the HOME icon).

## v0.14.058 — A real Kefir Updater can be selected (X / Y), starred and deleted like any app
- Owner report: X / Y in the Homebrew list skipped Kefir Updater. `IsKefirUpdaterStub()` recognised the "Removed" notice entry by its path `/switch/kefir-updater/kefir-updater.nro`, which is also where the real Kefir Updater lives, so the real one was treated as the stub (not selectable, no star, not in the selected set). The stub is now `path == that path` and version text `Removed` (only the scan's stub entry has it), see `homebrew_internal.hpp`.
- host tests: not run (UI) · nro: pending · switch: pending (X on Kefir Updater marks it; Y marks it with the rest).

## v0.14.057 — Main screen: B clears the X / Y selection instead of closing Kefir Hub; unfinished-dump doc shot dropped
- Owner report: with titles selected by X / Y, **B** closed Kefir Hub. `MainMenu` copied its own B ("Exit", `App::Exit`) over the Homebrew menu's B, which clears a selection and only then exits. `MainMenu::CopyActionsToCurrentMenu()` (`main_menu.cpp`, used by the constructor and `SwitchTo`) no longer copies B onto the main screen; the Tools screen still gets "Back".
- Docs: the `users-unfinished-dump` shot marker, recipe entry and file are removed (the owner does not want to reproduce that state).
- host tests: not run (UI action wiring) · nro: pending · switch: pending (X on two apps, B: marks go, Kefir Hub stays; B again: exits).

## v0.14.056 — Saves: a game that is on the HOME menu is "Installed", also an archived one and a cartridge game with the card out
- Owner report: the save of a game played from a cartridge was listed under "Deleted Games". `Menu::BuildInstalledAppIds()` (`save_menu_scan.cpp`) took "installed" to mean a base program on SD / NAND / game card. The rule is now what the HOME menu shows: an application record whose base program is known on any storage (an archived game has it with storage None), or a record with no content at all (a cartridge game with the card out). Not installed: only update/DLC left, no base program entry. Such a record is logged (`[saves] <id>: record without content`).
- Assumed, not checked on a console yet: a record of a removed cartridge has an empty content list. The log line shows it; if the game is still under "Deleted Games" the assumption is wrong.
- host tests: not run (libnx ns calls) · nro: pending · switch: pending (a cartridge game with the card out: its save is under Installed Games).

## v0.14.055 — PC Install and MTP offers wait for the first set-up (a PC with DBI Backend plugged in took the screen before the language was chosen)
- Owner report: with a PC running DBI Backend Qt connected, Kefir Hub opened the PC Install (USB) window at the first start, before the language was chosen. `App::PollUsbStorage()` and `App::OfferPcInstallSwitch()` (`app_usb.cpp`) now return at once while the first-start page is open (`ui::FirstStartActive()`, set in the `FirstStart` constructor and cleared in its destructor); the USB poll resumes when the page closes.
- host tests: not run (UI/USB flow) · nro: pending · switch: pending (config.ini without `language`, USB cable to a PC with DBI Backend: the language list and the page come first; PC Install opens only after OK).

## v0.14.054 — Firmware install no longer leaves a hole in the heap (Hub crashed in malloc after a firmware install)
- Found on the console: after a manual firmware install (22.5.0 on emuMMC) Hub crashed in `_malloc_r` (Data Abort, crash reports 01791704128 and 01791707336, identical stacks) as soon as something allocated 512 KiB (the scripted `shot`). The install had completed. Cause (from the registers: the new top-chunk header falls at the end of the 512 KiB block): `amssuSetupUpdate(nullptr, ...)` let libnx allocate the 1 MiB transfer memory (no access for us, `Perm_None`) and `tmemClose` returned it to malloc while ams:su may still hold it; a later large malloc carved a block from it and wrote a chunk header into a page we cannot access. Not proven by a test on the console yet.
- `ams_su.c`: one update buffer, allocated once and never returned to malloc (`aligned_alloc`, kept for the process); cleanup closes only the handle (`tmemCloseHandle`). `kefir_firmware_ops.cpp`: `HeapProbe()` mallocs 512 KiB after each stage and after ams:su is closed and logs `[fw] heap after <stage>` (a crash would show the stage).
- Open: after the crash the user started Kefir Hub again and the console stayed on a black screen; the crash had skipped the reboot prompt after the install, so a launch on a not-rebooted, updated system is the likely cause. Not reproduced.
- host tests: not run (C service client) · nro: pending · switch: pending (one more install, then the log must show every `[fw] heap` line and no crash).

## v0.14.053 — First start: the language list comes first, then the page about the HOME Menu icon in the chosen language
- Owner report: the first start showed the English advice before any language was chosen. Now `FirstStart` opens the language list at once over a bare title; after the choice the page (HOME Menu icon advice only, button "OK") is drawn in that language, and "OK" opens the main screen in that language with no restart: `App::RebuildMenusForLanguage()` (`app_ui_stack.cpp`) puts a new main menu under the open widgets and pops them, like the demo `lang` command (the old restart notice is gone from `app_settings.cpp`). The paragraph "Choose a language ..." is gone; no new i18n keys.
- Scripted input `shot` allocates its JPEG buffer with `malloc` and skips the shot when it fails (a vector allocation in `Shot()` was the crash site, `demo_input.cpp`, of a Hub crash during a firmware install on the console: Data Abort in `_malloc_r`, crash report 01791704128; the install itself completed, the console runs 22.5.0 on emuMMC). Root cause of the heap fault is not known.
- host tests: pass (quick) · nro: built · switch: verified — config.ini without `language`: the list opens first; Ukrainian chosen -> the page in Ukrainian -> OK -> the main screen in Ukrainian with no restart (one `hello world` in the log); English chosen -> page -> OK -> main screen. Rows read `Files: 0` / `Dirs: 2`. Not re-run on the console: the `shot` malloc change.

## v0.14.052 — File Browser rows read "Files: 1" (was "1 files"); the Ukrainian typing hint fits the window
- `en.json` values for `%zd files` / `%zd dirs` now read "Files: %zd" / "Dirs: %zd" (no wrong plural for 1, same shape as Ukrainian); `uk.json` shortens the hint "Scan the QR code with phone or open URL on PC to send text..." so it does not scroll.
- host tests: pending · nro: pending · switch: pending.

## v0.14.051 — Server and typing windows show the console IP address (not kefir.local); SteamGridDB API key window too
- Found with an outside report (SteamGridDB API key: "the QR leads to a local site that goes nowhere") and on the console: the wait screen for typing from a phone showed `kefir.local/input | 192.168.50.69/input` on one line that did not fit and scrolled away, and the Web Sharing Server / SteamGridDB windows still showed `http://kefir.local` (many Android phones cannot resolve `.local`; the QR already used the IP since 0.14.045). The hint line under the address is 12 px from the box edge instead of 30 (`progress_box_draw.cpp`), so the English hint no longer scrolls. Now `remote_input.cpp`, `steamgriddb_icon.cpp` and `WebPushServerProgressBox` callers (`install_share.cpp`, `console_games_transfer.cpp`) show the IP address that the QR opens.
- host tests: pass (quick) · nro: built · switch: verified — on the console the wait screen shows `192.168.50.69/input` and the hint fits (EN; UK hint is longer and still scrolls), the Web Sharing Server window shows `http://192.168.50.69` (EN, UK). Not tried from a phone; the SteamGridDB window uses the same code path. New doc shots taken from the console: `file-browser-add-source`, `file-browser-network-list`, `file-browser-remote-input`, `sharing-web-server` (EN, UK); drafts for 0.14.047-0.14.051 on the File Browser and Sharing pages.

## v0.14.050 — Settings > Sources > Options > Enter/Connect opens every configured protocol (it said "Browsing is not supported for this protocol yet." for FTP, HTTP and WebDAV)
- `settings_menu.cpp`: the menu entry opens the File Browser on the location, like the row itself does. The string stays in i18n (unused keys are not removed here).
- host tests: not run (one branch removed) · nro: not built (change is a deleted branch) · switch: pending.
- Verified on the console with 0.14.049 before this: WebDAV with the password typed by the user: Test Connection ok, root and `sphaira-saves` listed, a backup zip opens (HEAD + ranges, 2 hidden entries), leaving the browser with it open; Saves > Sync with cloud (WebDAV) uploaded the SD backups of Celeste to `sphaira-saves/Celeste/Account/` on the server. Not explained: one Hub crash at 16:59 right after `[FILE] open net_f4f7071a:/nfs-save-backup.zip` while the NFS test server was being removed (no crash report was written).

## v0.14.049 — Scripted input: `text <string>` answers the system keyboard (0.14.048 had it behind DOCS_DEMO, which release builds do not define)
- `demo_cmd.hpp` / `demo_input.cpp` / `swkbd.cpp`: a queued `text <string>` line is returned by the next keyboard (Rename, Create Folder, Go to path) without opening it, so a test run can type; `hub-input.ps1` joins `text name` given as two words. Nothing changes unless "Scripted input" is on.
- host tests: pass (test_demo_cmd) · nro: built · switch: verified — on FTP Rename (folder t1 -> t3) and Create Folder (t2) typed by the script, the server has them; Create File makes no file on FTP (an empty upload is never started, as before). Sources through the form on the console: NFS (nfs://45.134.218.34/srv/kefir-test over the internet: list with sizes and dates, a .zip opens as a folder, files marked read-only) works; SMB could not be tried from this network (the provider drops outbound 445; Hub's SMB has no port field, libsmb2 connects to 445 only); WebDAV with a password and Restore save data from a network zip are still pending.

## v0.14.047 — FTP folders delete with their content; archives from a share cannot extract onto the SD; the title keeps the source name when walking up
- Review of 0.14.046 on the console: Delete of a folder with files sent `DELE folder` (the cache that picked RMD was cleared by every child delete); `devoptab_rmdir` now always sends RMD. Extract from an archive that lives on a network share wrote through the SD filesystem to a `net_xxx:/` path: the entry is offered only when the .zip lives on the SD. A .zip opens on the SD and on network shares only (it had opened on USB/MTP too, untested). `DisplayPath` also matches `net_xxx:` without the slash (walking up from a folder).
- Source: HTTP added through the form (Server URL typed from the PC page, Test Connection ok, mounted, listed with sizes). Found: an archive on a server without Range support (python `http.server`) cannot be opened: the zip reader seeks back from the end and gets the whole file each time (real nginx/apache serve ranges; the FTP source opens fine).
- host tests: pass (quick) · nro: built · switch: verified on the console (0.14.046 build + these edits): FTP — sizes, dates hidden, delete file, delete folder with content, cut/paste into a folder (RNFR/RNTO seen in the server log), paste onto an existing name asks to replace, zip opens, leaving the browser with a zip open; HTTP — add through the form, Test Connection, mount, list. Pending: Create Folder / Rename typed on FTP (system keyboard), WebDAV with the password, SMB, NFS, Restore save data from a network zip (target list shows "Unknown (user) [sp:1 id]", see plan).

## v0.14.046 — FTP source: sizes, delete, rename, new folder, archives; the browser shows the source name; leaving the browser with a network archive open no longer crashes
- Found on the console with 0.14.045 (FTP at 192.168.50.68:2121): every file was 0.00 KiB / 01/01/1970; from the code: a name with no dot was a folder, every path "existed", Delete and Rename sent WebDAV verbs (`DELETE`/`MOVE`) that an FTP server does not know. `devoptab_curl_device.cpp`: lstat answers from the LIST of the parent folder (cached per folder in `m_ftp_stat`, cleared on unlink/rmdir/mkdir/rename/write-close), so size and type are real and a missing name is ENOENT (it was "exists" for every path); FTP delete = DELE/RMD, rename = RNFR/RNTO, mkdir = MKD, each on a fresh connection (a reused one stands in the last listed folder). `devoptab_curl_file.cpp`: an FTP file opens with its listed size (HEAD gave none, so seeks and zip failed).
- File Browser: the title shows the source name (`FTP:/`) instead of `net_bee6ea90:/` (`DisplayPath`); no date when the server gave none; a .zip opens as a folder on any source (was SD only: A did nothing, silently) and offers [[Restore save data]]. Crash fixed: `Menu::~Menu` unmounted network devices before the views closed an open archive (data abort in `_lseek_r`, crash report 01791628086); the views are released first.
- `tools/dev/hub-input.ps1` joins `wait 2` / `lang uk` given as two words (they were sent as two bad lines).
- host tests: pass (quick) · nro: built · switch: see 0.14.047.

## v0.14.045 — Network sources: an edited source mounts with its new settings; phone/PC typing is usable (QR by IP, page in the Hub language, B leaves); Test Connection says why it failed
- Found on the console with 0.14.044: FTP added through the new form passed Test Connection but [[Mount]] failed — the Sources panel had cached the source list when it opened ("ftp://" with no host). `filebrowser_sources.cpp`: the chosen network source is re-read from locations.ini by name (`NetworkFsEntry`); after Add network location the panels close (`App::PopToMenu`) instead of stacking a second, stale Sources panel; Mount rows drop "-> " (the array has a check mark) and "FTP (FTP)" becomes "FTP".
- Typing from a phone/PC (`remote_input.cpp`, `web.cpp`, `web_router.cpp`, `web_pages/remote.hpp`, `progress_box`): the QR encodes the IP URL (`WebShareResult::ip_url`; kefir.local fails on many Android phones), the wait screen shows both addresses, B there cancels without "Are you sure?" (`ProgressBox::SetCancelWithoutConfirm`), the method choice is Back / Manual (Keyboard) / From Phone / PC (B used to open the keyboard); the page gets its words from `/input/config` in the UI language (was English "Send to Switch", "Paste or type the address" for every field), hides a repeated guide, uses `type=password` for `Options::secret`.
- Source form: Server URL starts empty (was "webdav://") with a protocol example as placeholder; Password is secret. `TestLocationConnection` returns a separate code for 401/403/530 and all three "Connection test failed!" boxes add `ConnectionFailureText`: refused login vs unreachable server.
- 9 new keys in all 26 languages (uk reviewed). host tests: pass (quick, i18n contract) · nro: built · switch: verified (FTP added through the form mounts and lists; shown in 0.14.046). Pending: QR on the wait screen opens by IP; WebDAV with a wrong password says "The server refused the login".

## v0.14.044 — Network sources: one form right after the protocol, every field typed on the console or from a phone/PC
- Found on the console: Add network location asked only for a name with the console keyboard, saved an empty source, and the user had to find it in the list and choose Edit Source; no field could be typed from a phone/PC (other inputs in the Hub can).
- `filebrowser_sources.cpp` `AddNetworkLocationInteractive`: protocol → a source named after it ("WebDAV", "WebDAV (2)") is saved and `settings::SourceEditMenu` opens at once (on top of the refreshed source list); the name-first keyboard, the URL guessing from the name (`IsUrlLike`) and the overwrite/keep-both prompt are gone. `settings_categories.cpp` (WebDAV for saves) no longer opens the form a second time.
- `settings_sources.cpp` `SourceEditMenu`: new first row Name (rename, refuses a taken name); Server URL / IP / Share / Port / Username / Password go through `remote_input::PromptTextInput` (Manual (Keyboard) or From Phone / PC).
- uk.json: screen title "Файловий браузер" (was "Файловий менеджер", the Tools tile says "браузер"), "Файлів: %zd" / "Папок: %zd" and "Вставити файли?" instead of "(и)" guesses. 2 new keys in all 26 languages.
- host tests: pass (quick, i18n contract) · nro: built (0.14.044, sent over nxlink) · switch: verified on the console — the form opens after the protocol; WebDAV URL and username, FTP address and port typed from the PC page; FTP Test Connection passes. Pending: File Browser → + → Sources → Add network location → WebDAV: the form opens with Name "WebDAV"; Server URL → From Phone / PC → type `https://…` in the browser; Test Connection; B → the new source is in Mount.

## v0.14.043 — Saves: users with one nickname told apart, plain result texts, restore picker starts on the backup owner, same-second backups of two users no longer collide
- Found by driving the console with Scripted input (Saves → Deleted Games: backup of one game, of all 8, restore for two users; no crash on 0.14.042).
- `save_backup_pub.cpp`: the DBI file name has no user (`<tid>_A_<time>_<index>.zip`), so two users' saves of one game in the same second got one name and the second failed the batch with "path already exists"; a taken name now moves to the next free second. The "N backup(s) created, M already up to date." box is two lines, "Backups created: N" / "Already up to date: M".
- `save_game_group.cpp` `AccountIndexOf` / `AccountLabel`: both [[Restore for user]] pickers start on the backup owner (was always the first user); the [[ACCOUNTS]] rows in the options panel and the restore confirmation show "nin10do (B486)" when two users share a nickname.
- `popup_list.cpp`: the list title scrolls (ScrollingText, as the multi-select popup) instead of running off the screen ("Restore for user (game · owner · date)").
- Restore texts without "(s)", arrows and "not atomic": status line + "Safety copy/copies of the replaced save(s):" + "To undo: open File Browser, select recovery.zip, press + and choose Restore save data." (also in the file browser restore). New keys translated into all 26 languages (tools/i18n-translate, uk reviewed by hand); this also fills the 6 keys of 0.14.037–039 that were en/uk only.
- host tests: pass (quick, i18n contract) · nro: built (0.14.043, sent over nxlink) · switch: pending — Saves → Deleted Games → select all → backup: two-line summary; restore a game with two users: picker title scrolls, cursor on the owner, confirmation shows "(B486)" / "(9BBD)", result text has no "(s)".

## v0.14.042 — Scripted input: `shot` saves the screen as JPEG; hub-input.ps1 keeps every bare word as a command
- New command `shot` (`demo_cmd.hpp`, `demo_input.cpp`): caps:sc `capsscCaptureJpegScreenShot` (layer stack Default, 1 s timeout) writes `/config/kefir/demo/shot.jpg`; `hub-input.ps1 ... shot -Shot out.jpg` copies it to the PC, so an agent sees dialogs and the cursor, not only the screen stack.
- `hub-input.ps1`: `PositionalBinding = $false` — PowerShell bound bare words to `-Device` / `-Storage`, so `-Ftp <ip> R "wait 1" dump` sent only `dump`.
- Verified on the console with 0.14.041 over FTP: `dump` prints "menu Apps", then R → "menu Tools"; no crash. host tests: pass (quick, test_demo_cmd covers `shot`) · nro: not built (demo_input.cpp passes -fsyntax-only) · switch: pending — `hub-input.ps1 -Ftp 192.168.50.69 shot -Shot s.jpg` gives the current screen.

## v0.14.041 — Scripted input: `dump` crashed the Hub on the main screen; hub-input.ps1 works over FTP
- `demo_input.cpp` DumpState: `MainMenu` answers `IsMenu()` without being a `MenuBase`, so the `static_cast` there called `GetShortTitle()` through a foreign vtable and the Hub died on the first `dump` on hardware (0.14.040, main screen open). Now every widget is asked for its chrome owner (MenuBase: itself; MainMenu: the current tab; others: none).
- `tools/dev/hub-input.ps1 -Ftp <ip[:port]>`: pushes input.txt and pulls state.txt / log.txt through the Hub FTP server (curl, port 5000) when MTP is not available; `--ftp-create-dirs` makes `/config/kefir/demo` on first use.
- host tests: pass (quick) · nro: built (ReleaseWithInstall clean, 0.14.041) · switch: pending — Scripted input on, main screen: `hub-input.ps1 -Ftp 192.168.50.69 dump -State` prints "menu Homebrew" (or the open tab) and the Hub keeps running.

## v0.14.040 — storage bars: the focused game's size no longer hides the free space
- Header storage rows (Games and every menu that highlights a title): the value is "size / free" ("6.2 GB / 41.3 GB") instead of the size alone; the value column is sized for it, the network text next to NAND moves left as before. Free-only, "+focus / total / free" (install queue projection) and "written / total" (install progress) are unchanged.
- host tests: not needed (draw only) · nro: built (ReleaseWithInstall clean, 0.14.040, sent to the console over nxlink) · switch: pending — Games: cursor on a game on microSD: the microSD row reads "<size> / <free>", NAND row keeps free only; select several (multi-select): the sum / free.

## v0.14.039 — "Scripted input" debug setting: drive Kefir Hub from a file over MTP
- `demo_input.cpp` (the DocsDemo button queue read from `/config/kefir/demo/input.txt`) is in every build; `App::PollInput` runs it when the new Tools → Settings → [[Scripted input]] (next to [[Logging]], default off) is on, always in DocsDemo. New command `dump`: writes the open widgets bottom to top to `/config/kefir/demo/state.txt` ("menu <short title>", "modal", "widget"). `tools/dev/hub-input.ps1 Down A "wait 1" dump -State -Log` pushes the lines over MTP (Shell COM) and prints state.txt / log.txt, so an agent can press buttons and read the result without the user.
- host tests: pass (quick, test_demo_cmd covers `dump`) · nro: built (ReleaseWithInstall clean, 0.14.039 checkpoint) · switch: pending — Scripted input on, MTP running: `tools\dev\hub-input.ps1 Down Down A dump -State` moves the cursor and prints the menu stack; with the setting off the file is ignored.

## v0.14.038 — MTP: a marker file from the PC offers to switch to PC Install (USB)
- MTP (057e:201d) and the USB install link (057e:3000) are different devices, so a PC install app started after the cable was in cannot reach the console over USB. The signal is an MTP write instead: a file named `kefir-hub.pc-install` created on any MTP storage (haze CreateFile callback) makes Kefir Hub ask "A PC install app is waiting. Stop MTP and open PC Install (USB)?" — yes stops MTP, runs the usual install probe (PC Install opens when the host answers; MTP comes back when nobody does); the marker on the memory card is deleted either way. DBI Backend Qt has to write that file (WPD/MTP) when it finds the console in MTP mode — backend change pending in its own repo; from Explorer, copying any file with that name to the microSD storage does the same.
- host tests: not needed · nro: built (ReleaseWithInstall clean, 0.14.039 checkpoint) · switch: pending — cable in, MTP running, backend server running: copy `kefir-hub.pc-install` to the microSD storage root in Explorer → the box; PC Install (USB) → the queue appears, the marker is gone from the card; No → MTP stays.

## v0.14.037 — after installs: ask about updates and DLC whose base game is not installed
- New `orphan_content` (`NoteInstalled` from yati's record push for every update/DLC, `Poll` from the App loop): 5 s after the last install with no progress box open, the noted titles without an Application content meta are listed in one box — [[Keep]] / [[Delete]] (default Keep; delete = `DeleteApplicationKeepSave`, saves stay). Covers every install path (file browser, queue, USB PC Install, MTP, FTP, web) since all register through yati; a base game arriving later in the same batch clears its update.
- host tests: pass (quick) · nro: built (ReleaseWithInstall clean, 0.14.039 checkpoint) · switch: pending — install only an update by MTP: 5 s after it, the box names the game; Delete removes it from Games; install base + update together: no box; update of a game-card game: box appears, Keep.

## v0.14.036 — Games: sort by size
- Games → Sort By → Sort: new [[Size]] (base + updates + DLC on SD, NAND and game card; Descending = biggest first, ties by name). Storage and Size sorts now read the sizes of all games before sorting (they were loaded one row per frame while drawing, so rows not drawn yet sorted as empty).
- host tests: pass (quick) · nro: built (ReleaseWithInstall clean, 0.14.039 checkpoint) · switch: pending — Games → Sort By → Sort → Size: biggest game first, Ascending reverses; Storage sort right at once after start.

## v0.14.035 — USB queue: Retry from the PC during an install
- A package the install already went past without installing it (failed, skipped, unticked) is queued once more when the PC unticks it and ticks it again (DBI Backend Qt "Retry" does that; it unticks failed packages itself). `QueueEntry::retry_armed` is set when the live queue shows it unticked, so a failed package still ticked on the PC is not retried in a loop. Log line "Queued again: <name>" (en, engb, uk).
- host tests: pass (quick) · nro: built (ReleaseWithInstall clean, 0.14.035) · switch: pending — let a package fail mid-queue, Retry it on the PC: it installs after the current one; a failed one left alone is not retried.

## v0.14.034 — USB queue plan tells the PC which updates and DLC have no base game
- Queue plan flag bit3 (`QueuePlanFlag_NoBase`): an update (…800) or DLC (base + 0x1000 + n) whose base game is in neither NCM database (`IsBaseMissing`, `BaseTitleId` from the file name's title id). DBI Backend Qt lists these, plus per-package results and failure codes, in its end-of-session report.
- host tests: pass (quick, test_install_plan covers BaseTitleId) · nro: built (ReleaseWithInstall clean, 0.14.034) · switch: pending — queue an update whose game is not installed: the PC report lists it under "Without base game"; with the base in the same queue it is not listed.

## v0.14.033 — cheats: no prod.keys → offer a key dump everywhere the Build ID needs them
- When the Build ID cannot be read without keys (game not running, main NSO unreadable) and `/switch/prod.keys` is missing, nx-cheats-db download, manual import and Fix BID now show the existing "prod.keys not found" dialog that offers to start Lockpick_RCM (before: only CheatSlips; nx-cheats-db silently guessed the Build ID from the online version map, the other two said "Could not determine ... Build ID"). `ShowProdKeysMissingDialog` moved out of the anonymous namespace (`cheats_ops.hpp`).
- host tests: pass (quick) · nro: built (ReleaseWithInstall clean, 0.14.033) · switch: pending — rename /switch/prod.keys, game not running: Cheats → nx-cheats-db → a game offers the Lockpick dump; put the file back.

## v0.14.032 — cheats: Build ID byte order; cheat files Atmosphere accepts
- Build ID from the running game (dmnt) and from the main NSO (no prod.keys) was byte-reversed, so cheat files got a wrong name and Atmosphere never loaded them; now read in order like the NCA path. The reversed-ID retries in the nx-cheats-db/KefirUpdater fetch are gone; the Build ID cache is v2 (old one dropped) and is used only for the same game version.
- New `cheat_text.hpp` (`SanitizeCheatText`, host test `test_cheat_text`): dmnt drops the whole file for a second master code, more than 127 cheats, more than 256 words in one cheat, code before a header or brackets in a name. Download rewrites the whole file (old + new cheats) through it, manual import too; skipped cheats are reported.
- host tests: pass (quick) · nro: built (ReleaseWithInstall clean, 0.14.032) · switch: pending — download cheats for a game without prod.keys and with the game running: file name = Build ID shown by EdiZon/Breeze, cheats active in game; add cheats twice to one file: still loads.

## v0.14.031 — PC Install on connect also when the cable was in before start; "already installed" really detected; skip mode from DBI Backend Qt
- Start-up with the PC cable already in and MTP on: MTP no longer grabs the port at once when "PC Install on connect" is on, so the first USB poll runs the install probe (MTP starts after it when no app answers). Before, only a plug-in after start opened PC Install.
- Queue "already installed" took the title id from the cnmt nca's name, which is its content id, so it never matched and installed games were booked as needing space ("may not fit"). Now `ParseNameTitle` reads `[16 hex]` and `[vN]` from the file name and NCM is asked for that id at that version or newer (`IsEntryAlreadyInstalled`). Installed rows book no space only when the skip mode is not Reinstall (`Menu::TakesNoSpace`, `SkipMode`). DBI Backend Qt can set the skip mode: field 3 of the SPHQ revision line (0 = console setting, 1..3 = Reinstall/Skip/Prompt; older backends send 0); queue plan flag bit2 = takes no space.
- host tests: pass (quick, test_install_plan covers the name parser) · nro: built (ReleaseWithInstall clean, 0.14.031) · switch: pending — start Kefir Hub with the PC cable in (MTP on, backend running): PC Install opens; queue with installed games and Skip: no "may not fit", backend unticks them once; Reinstall on the PC: they count again.

## v0.14.030 — Tools: left/right jump between captions; System information: page jump and L/R groups
- Tools → Tools: left/right move the cursor to the first item of the next / previous caption (Diagnostics → Settings → Maintenance, wrapping). System information: left/right page through the rows like the file browser (list page jump on); L / R move to the previous / next group and open it (footer: "Previous group", "Next group").
- host tests: not needed · nro: built (ReleaseWithInstall clean, 0.14.030) · switch: pending — Tools: right from System information lands on Module Manager, again on Clean system junk; System information: right pages down, R opens Atmosphere, L back to Console.

## v0.14.029 — Tools list: left/right step through items; System information without the side bar
- Tools → Tools: D-pad left/right move the cursor one item like up/down (a one-column list without page jump left them unused). System information: the accent bar on the left of an open group and its rows is gone; the open group is still told apart by the filled band, the accent-coloured title and the indented rows.
- host tests: not needed · nro: built (ReleaseWithInstall and DocsDemo clean, 0.14.029) · docs: 4 shots retaken · switch: pending — left/right in Tools → Tools; open a group in System information.

## v0.14.028 — fix the Release (no network install) build; CI builds both presets
- haze_helper.cpp: the MTP close-session hook that finishes a dbi install session is now under `#if ENABLE_NETWORK_INSTALL`, like the file's other dbi blocks; the Release preset had not compiled since v0.13.960. CI matrix: ReleaseWithInstall only (green on branch ci-libnx); Release still fails to link (18 dbi InstallSession / yati Usb symbols from usb transfer and MTP code) and is not maintained. host tests: not run (guard only), nro: CI built, switch: not needed.

## v0.14.028 — Tools list: the last row is no longer cut
- The compact Tools → Tools list has 11 rows (the SD zero-fill is back) and its area was still 462 px, so the last row and its cursor frame were clipped. The list area is now rows × 44 px + 8 px for the outline.
- host tests: not needed (layout constant) · nro: not built · switch: pending — cursor on the last row: text and frame whole.

## v0.14.027 — Game transfer by USB cable; System information and Tools looks
- Console Transfer → Send installed games now ends in two buttons: "Send over Wi-Fi" (as before) and "Send by USB cable". Cable = the existing Dump → "USB transfer (Switch 2 Switch)" path: this console is the USB host (usb:hs, `usb::upload::Usb`, tinfoil protocol) and offers one NSP per installed component of every chosen game (`title::BuildNspEntries`, `game::NspSource`), with the STREAM flag forced off (`DumpLocation::usb_stream`) because the Hub's PC Install (USB) refuses stream hosts. Receive games first asks "How is the other console connected?": Wi-Fi (the v0.14.020 flow) or USB cable, which opens PC Install (USB); the list arrives from the sender by itself. Correction: the v0.14.020 note that a cable was impossible was wrong, sphaira's uploader has run the console as USB host for Switch 2 Switch dumps all along; plan F.13 fixed.
- System information: groups are filled bands with a left accent bar and accent-coloured title while open; parameter names bold (over-drawn), values in the accent colour, rows indented under the open group. Tools → Tools: compact 44 px rows, all captions and items on one screen, name left and description right.
- host tests: pass (quick) · nro: built (ReleaseWithInstall and DocsDemo clean, 0.14.027) · docs: 6 shots retaken (Eden) · switch: pending — two consoles on a USB-C cable: A → Send by USB cable, B → Receive games → USB cable: B shows the list, installs base + update + DLC; retry with the cable the other way round if the roles do not negotiate; Wi-Fi path unchanged.

## v0.14.026 — USB queue: console changes reach the PC; sort survives the live queue; Target and Status keys
- New DBI command QueuePlan (id 6, console → PC, DBI Backend Qt only): count + PC revision, then per package selected / target / planned drive / flags (analysis ok, already installed) / install size / name. The usb thread sends it before every 300 ms live-queue poll when the plan digest changed or a row was changed on the console (X, Y, L3 set `sync_dirty`; ApplyLiveQueue leaves such rows alone until the plan went out), so a tick removed on the console no longer returns from the PC. The PC applies selection and targets only when the plan's revision equals its own, shows "Auto → SD/NAND" per Auto row, and draws the Hub's storage projection (selected packages into free space, hover = focus) — DBI Backend Qt working tree, uncommitted there. SortQueue is re-applied after every ApplyLiveQueue in ReviewQueue; sort keys Target (microSD first) and Status (ticked, unticked, already installed, analysis failed) added. v0.14.025 build checkpoint: clean.
- host tests: pass (quick) · nro: not built · switch: pending — with DBI Backend Qt from E:\Switch\dbibackend-qt: untick on the console stays unticked on the PC; untick on the PC reaches the console; L3 target change shows on the PC; "Auto → SD" on the PC matches the console row; PC bars: equal length, projection before install, hover highlights the row's package; sort by Target/Status holds while the PC re-sends the list.

## v0.14.025 — First start: a full page in the console's language, then the language list
- Startup with no language in config.ini loads the console's matched language (fallback English) instead of English, so the first-start page, the list and the main menu built underneath are already readable. A new `ui::FirstStart` widget (modal, blocks drawing underneath, so the menu is not rendered) replaces the bare language popup: Kefir Hub title and version, "First start", two paragraphs (start Kefir Hub from its HOME Menu icon: all memory and the USB port; choose a language, a different one restarts once), A = Choose language opens the usual list (title "Language", no cancel). A language equal to the page's own: no restart, the page pops. A different one: a dialog says Kefir Hub restarts now and to start it from the HOME Menu icon if it does not come back; OK restarts. Docs drafts EN/UK (index, getting-started), video 01 scene 8, DocsDemo startup steps are now A, A (open list, pick the highlighted language).
- host tests: pass (quick) · nro: not built · switch: pending — fresh config on a Ukrainian console: page in Ukrainian, pick Ukrainian: no restart; pick English: dialog then restart; the menu is never visible under the page.

## v0.14.024 — USB probe: three detection rounds (DBI Backend Qt auto-starts its server)
- DBI Backend Qt (E:\Switch\dbibackend-qt, commit d4ca08d) now starts its USB server by itself when a Switch in install mode appears, on a 2 s poll plus a device reset and a 1 s settle; the Hub probe runs three detection rounds instead of two so that start is always inside the window. Build checkpoint: v0.14.023 sources built clean (ReleaseWithInstall, no errors, no warnings in first-party code).
- host tests: not run (constant change) · nro: built (v0.14.023 + this constant, not rebuilt) · switch: pending — see v0.14.023.

## v0.14.023 — PC Install opens by itself when a USB install app answers; indeterminate bar glides off the edge
- Cable plug-in (handheld, 2 s after the PC charger appears, where auto MTP used to start): with the new Settings → Network → "PC Install on connect" (default on) Kefir Hub opens usb:ds as the install device in a thread (`usb_install_probe.cpp`), waits up to 3 s for enumeration and runs two detection rounds of the install menu's own protocol probe (DBI write probe, Tinfoil listen, Goldleaf). A host that answers hands its open link and file list to a new PC Install (USB) constructor, so the menu starts in Analysing with no second list request (Awoo's one-shot list is not lost). No answer: the link is closed and MTP starts as before. Hub cannot start the app on the PC side.
- ProgressBox indeterminate bar (unknown total: firmware prepare step, stream installs): the segment now travels from fully outside the left edge to fully past the right edge, clipped to the bar, instead of vanishing when it touches the right end; period 2 s.
- host tests: pass (quick) · nro: not built · switch: pending — DBI Backend running + plug cable: PC Install opens with the list; backend not running: MTP starts after the probe (~5 s); ns-usbloader (Awoo) upload started before plugging: list arrives; setting off: MTP at once; firmware install prepare step bar glides.

## v0.14.022 — SD zero-fill back; game transfer only in Console Transfer
- User correction (2026-10-07): only the NAND zero-fill was to go. "Fill free SD space with zeros" is back (zero_fill.cpp restored, SD only) under the Maintenance caption; its 7 i18n keys restored in every language. The "Send to another console" entry in the installed game's + menu is removed: every console-to-console option lives in Tools → Console Transfer for now (other entry points to be decided later). Docs drafts, coverage rows and the games page updated.
- host tests: pass (quick) · nro: not built (1 unbuilt commit) · switch: pending — Tools → Tools → Maintenance → Fill free SD space with zeros runs and cancels; the game + menu has no transfer entry.

## v0.14.021 — Build checkpoint for v0.14.018–020; translations and docs drafts
- System information labels go through `"..."_i18n` so the i18n sync sees them; 93 new strings translated into every bundled language (tools/i18n-translate). Docs drafts (EN+UK) for the grouped Tools list, the System information screen, Move installed games and Send to another console; zero-fill sections removed; DOCS-COVERAGE rows; 12 shot recipes shifted for the new caption rows and the two new Console Transfer items.
- host tests: pass (full, incl. i18n parity and doc labels: 753 used, 0 unknown) · docs: built en/uk, 0 warnings · nro: built (ReleaseWithInstall, v0.14.020 sources + this label change, no errors) · switch: pending — see v0.14.018–020.

## v0.14.020 — Game transfer between two consoles over Wi-Fi
- Console Transfer → "Send installed games": tick games (X = all), Start sharing; the web server offers them at /games as streamed NSPs (base, every update, every DLC — the MTP Games builder, nothing written to the SD) with Range support, one ncm read at a time; the server box shows "Sending: <file>". Installed game → + → "Send to another console" shares that one game at once. Console Transfer → "Receive games": enter the sending console's address (same probe as the user-backup receive), all offered games ticked, Install: each file is installed over HTTP with yati (the Ownfoil path). Needs Install enabled. Game shares end with the server.
- Cable: not shipped. MTP (libhaze) and the USB install protocols (DBI/Tinfoil/Goldleaf) both make the console the USB device; a second console would have to be the USB host (usb:hs), which Kefir Hub does not implement, and two Switches negotiate USB-C roles unpredictably. Decision recorded in plan F.13.
- host tests: pass (quick) · nro: not built · switch: pending — two consoles on one Wi-Fi: send one game with update + DLC, receive on the other, launch it; cancel mid-install; receive with Install disabled shows the enable prompt; the sender's SD listing is also still reachable at / while sharing.

## v0.14.019 — System information as grouped tables
- Tools → Tools → System information is a screen, not a text file: seven groups (Console, Atmosphere, Storage, Power, Battery, Hardware, Play activity) open with A or a tap into parameter → value rows; Y opens or closes all. New readings: model, SoC, burnt fuses, kiosk, HiZ; Atmosphère supported firmware, emuMMC type, blank PRODINFO and CAL0-write flags; microSD CID (maker, OEM, product, revision, serial, date), speed mode, user/protected area, used/free for SD and NAND; USB charger type, power role, every psm limit; MAX17050 fuel gauge over i2c (design/full/remaining capacity, cycles, current, cell voltage, time to empty); setcal serial; installed games, total play time and launches, most played. Serial number: system settings → raw PRODINFO partition → a PRODINFO backup on the SD (Atmosphère automatic_backups, hekate /backup), the source is shown in its own row and a blank system value is shown as blank; nothing is computed. system-info.txt is no longer written.
- host tests: pass (quick; new tests/test_system_info_parse.cpp covers CID byte orders and serial validation) · nro: not built · switch: pending — check: CID maker matches the card label (byte-order heuristic), MAX17050 capacities plausible (Rsense 10 mOhm), burnt fuses equals the known count for the firmware, USB power role labels, serial source row on a console with blank_prodinfo.

## v0.14.018 — Tools → Tools grouped; zero-fill removed
- Tools → Tools is one list with three captions: Diagnostics (System information), Settings (Module Manager, Fan curve, Wi-Fi, Users), Maintenance (Clean system junk, Remove parental controls). Captions reuse the Settings header rows; the cursor steps over them. Both "Fill free … space with zeros" items are gone (zero_fill.cpp deleted, 10 i18n keys dropped in every language).
- host tests: not run · nro: not built · switch: pending — open Tools → Tools, step through with the D-pad and tap a caption (nothing happens).

## v0.14.006 — Unfinished TegraExplorer dump: Later / Cancel operation / Retry
- Rename the unfinished-dump prompt buttons to Later (B, silent until Hub restarts) / Cancel operation (clears state, staging, scripts, reminders) / Retry; default cursor on Later, so no button reboots by accident. Retry re-stages the target folder, flags and pending state before rebooting and reports staging failures instead of launching. A dump without dumped.ok is never treated as complete. The TE dump script reports read errors as errors, not as an empty save. EN/UK docs and video 07 updated. Embedded TegraExplorer 4.2.28 fixes the black OLED screen (LTO inlined hw_init across pivot_stack).
- host tests: pass (quick) · docs: built en/uk, 0 unknown labels · nro: not built · switch: pending — interrupt a dump, delete its folder, start Hub: B exits, Later stays silent this run, Cancel operation clears after restart, Retry re-creates the folder; TE 4.2.28 on OLED.

## v0.14.007 — Mark one-shot TegraExplorer scripts as Hub-owned
- Add a `# kefir-hub-owned` line to the four scripts Hub writes to /startup.te (0010 dump, apply link, NAND dump, NAND restore). Kefir install.bat and kefir-updater update.te now remove leftovers of an unfinished dump/restore: restore_pending, _staging_/_restore_ folders, reopen flag/notify, the one-shot script copies and an owned /startup.te; completed packs, .zip backups, restore_backup and Undo_restore_if_wont_boot.te are kept (Kefir repo commit).
- host tests: pass (quick) · nro: not built · switch: pending — leave an interrupted dump, reinstall via install.bat and via update.te, confirm Hub shows no old prompt and completed backups remain.

## v0.14.008 — Restore Device and BCAT saves without the installed game
- Save slot creation now covers Account, Device and BCAT primary slots. Sizes and owner come from the installed game's control data (Device: nacp device sizes; BCAT: delivery cache size, 2 MiB journal, bcat owner) or, when the game is absent, from the backup's save metadata (Kefir Hub / DBI zips), exactly as the Account path already did. Device/BCAT slots are created without a thumbnail meta and with a zero uid. The old 'launch the game first' refusal is gone; JKSV/Checkpoint folders without metadata still need the installed game. EN/UK docs, video 04 scenes 17-18 updated.
- host tests: pass (quick; bundle rules updated) · docs: built en/uk, 0 unknown labels · nro: not built · switch: pending — restore Device and BCAT from a Kefir Hub zip with the game uninstalled, install the game and check it picks the data; re-restore; mixed Account/Device/BCAT bundle; compare with DBI; corrupt metadata must be refused.

## v0.14.009 — Apply the first-start language everywhere
- The main menu is built in English before the first language dialog, so its tiles kept English labels. After the first choice of a non-English language Kefir Hub now restarts itself once (config already saved); the same restart path as the Settings language change. EN/UK docs and video 01 scene 8 updated.
- host tests: not needed (UI-only) · docs: built en/uk · nro: not built · switch: pending — fresh config, pick Ukrainian: whole main screen in Ukrainian after the automatic restart; second start keeps it; pick English: no restart.

## v0.14.010 — Screen off one minute after the install queue finishes
- The DBI install screen now arms the existing inactivity tracker in the Summary state with a fixed 60 s timeout: the finished queue blanks the screen in the configured Minus-button mode, any input wakes it and restarts the clock, a new install replaces it with the install-time rule. The clock restarts at the transition, so a long untouched install does not blank immediately. Tracker now takes a phase (none/installing/finished); host test extended. EN/UK docs updated.
- host tests: pass (quick, screensaver_timeout) · docs: built en/uk, 0 unknown labels · nro: not built (v0.14.009 checkpoint built clean: build/ReleaseWithInstall/kefir-hub.nro, 0.14.009) · switch: pending — finish a queue, wait 60 s untouched: screen off; press a button at 50 s: restarts; new install during countdown: no blank; wake after blank: summary still shown.

## v0.14.011 — Port small upstream sphaira 1.0.8 changes
- From NaGaa95/sphaira 1.0.7→1.0.8 review: forwarder editor gains 32-bit and 32-bit (no alias) address spaces (f7cd3782); Chinese UI languages use the Chinese shared font as the main face (e098979b); Ownfoil menu joins its connect worker in the destructor and the HTTP source retry wait is cancellable in 100 ms slices (76be2ac8; our cancel path already existed); evman::pop moves the event; dead ProgressCallbackFunc1 removed. Not ported: native Album menu (#377, overlaps our web /album share, owner decision), Docker builder, hard-coded language-name list (ours is data-driven), ru/zh translation refreshes, CMake dependency bumps. EN/UK docs for the forwarder editor updated.
- host tests: pass (quick) · docs: built en/uk, 0 unknown labels · nro: did not compile (see v0.14.012) · switch: pending — forwarder editor cycles 39→36→32→32 (no alias); zh UI font; Ownfoil B during a stalled download returns within ~0.1 s.

## v0.14.012 — build fix
- v0.14.010 redeclared `state` in `dbi_menu.cpp` Menu::Update (conflicting declaration at line 390); renamed the new local to `blank_state`. No behaviour change.
- host tests: pass (quick) · nro: built (ReleaseWithInstall checkpoint clean; rebuilt after the bump so the artifact reports 0.14.012) · switch: pending.

## v0.14.013 — 32-bit address spaces in the global forwarder default
- Settings → Forwarder → Address space offers Automatic / 36-bit / 39-bit / 32-bit / 32-bit (no alias) (sidebar and settings page); the default forwarder options map 3→32-bit, 4→32-bit (no alias). EN/UK settings docs updated.
- host tests: pass (quick) · docs: built en/uk, 0 unknown labels · nro: not built · switch: pending — pick each value, create a forwarder, check the editor shows the same space.

## v0.14.014 — Explain the forwarder address space
- One plain description in Settings (sidebar and page) and, new, in the forwarder editor under the icon column while the Address Space row is selected: leave Automatic (39-bit); 36-bit only if an old app does not start; 32-bit variants only when the app asks for it (Wine-NX, Box64). Automatic detection is not possible: an NRO carries no address-space requirement. Old description key removed from all languages.
- host tests: pass (quick) · docs: 0 unknown labels · nro: built (ReleaseWithInstall checkpoint clean, kefir-hub.nro 0.14.014) · switch: pending — select Address Space in the editor: hint appears under the icon; other rows: no hint.

## v0.14.015 — App Store: several sources, Recompiles filter, store generator
- The App Store downloads every source in `DefaultSources()` (fortheusers + the Kefir recompiles store) plus `/config/kefir/appstore_sources.txt` (one base URL per line, `#` comments) and shows them as one list; a source that fails keeps its last cached `repo_<n>.json`. Entries carry their source base URL and may name a direct `download` zip and `icon`. New category `recompile` → filter Recompiles (label in all languages). `tools/recompile-store/build_store.py` builds an hbstore-layout store from GitHub releases (manifest.install + info.json, incremental by tag); smoke-run on diasurgical/devilutionX 1.5.5. EN/UK docs: sources, filter, "Add your own store".
- host tests: pass (quick + i18n parity + doc labels + recompile store contract) · docs: built en/uk · nro: built (0.14.016 checkpoint) · switch: pending — open Software → Homebrew App Store with and without network, filter Recompiles, install one recompile from a published store. The default Kefir store URL (`raw.githubusercontent.com/rashevskyv/kefir-store/main`) is not published yet; until then that source fails silently.

## v0.14.016 — Cancel while connecting to a network location no longer hangs the Hub
- Cancel in the "Connecting to …" box joins the connect thread, and that thread had no deadline: a dead WebDAV/FTP/HTTP probe, SMB connect or NFS mount blocked the whole UI until the socket gave up. The curl probe now carries the box's stop token (aborts at once), SMB connects time out after 15 s and NFS mounts after 15 s.
- host tests: pass (quick) · nro: built (ReleaseWithInstall checkpoint, 0.14.016, copied to the test card) · switch: pending — add a location that is offline, open it, press B and confirm Cancel: the box closes at once (WebDAV/FTP/HTTP) or within 15 s (SMB/NFS); Hub stays usable. Root cause confirmed by the card log (13:30:33 HTTP probe of an offline 192.168.50.112:8080, Cancel → Yes, last line "popping widget", no fatal report).

## v0.14.017 — File browser: one-line notes for the Kefir files and folders
- The list layout shows what a known file or folder is for under its name (card root, atmosphere, bootloader, config, config/kefir, switch, overlays, themes, emuMMC): 120 notes in the pure table `filebrowser_path_notes.hpp` (`FindPathNote`, case-insensitive, host-tested). The old /config/kefir if-chain moved into the table with the same texts. A recognised payload still wins over the generic note for `.bin` files. `tools/i18n-translate/add_path_notes.py` copies the table into en.json (the strings are not `_i18n` literals); translate.py filled the other languages. Docs: file-browser.md EN/UK.
- host tests: pass (quick, 120 notes) · i18n parity: pass · docs: built en/uk, 0 unknown labels · nro: built (ReleaseWithInstall checkpoint, 0.14.017, copied to the test card) · switch: pending — open /, /atmosphere, /bootloader, /config, /config/kefir, /switch in list layout: notes under the names; /atmosphere/contents still shows module and game names.

## unreleased
- docs: battery calibration drafts: the drain is full load and brightness down to 3.2 V (v0.14.308).
- finish.py: a second, independent proxy request reviews each finished page (draft facts in, nothing invented, unrelated lines untouched) before it replaces the page; a rejection feeds the problems into the next attempt, three attempts. Live run on cheats.md EN+UK copies: both reviewed and clean. Product code unchanged.
- docs: new page "What is on the microSD card" (EN/UK): every Kefir folder and file on the card with its purpose, linked from Settings → Where settings are stored.
- Embed TegraExplorer 4.2.29: the Joy-Con connect rumble is muted with a neutral pattern before the disable subcommand, so third-party controllers stop buzzing at TE start (hekate 6.5.4 sequence). nro: built (ReleaseWithInstall checkpoint clean, build/ReleaseWithInstall/kefir-hub.nro 0.14.013 with TE 4.2.29) · switch: pending — start TE with a third-party controller attached.
- Repository folder renamed from `sphaira` to `kefir-hub` (D:\git\dev\kefir-hub, WSL /mnt/d/git/dev/kefir-hub); AGENTS.md, test-build and update-docs skills updated; a junction `D:\git\dev\sphaira` points to the new folder for old tooling. TegraExplorer Makefile/AGENTS.md follow. Product code unchanged.
- Add the Codex Graphify session hook; invoke Git Bash explicitly on Windows. JSON parsed; shell syntax and configured command: pass. Product code unchanged.

## v0.14.005 — Ask before deleting manually installed firmware folders
- After successful manual folder installation, offer Keep (default/B) or Delete for the exact validated source folder, including /firmware. Preserve source on failure/cancel; report deletion errors separately from install success. Update translations, EN/UK docs, video 06 and guide.
- host tests: pass (full + final quick, 80 cleanup checks); Switch C++ syntax checks: pass (4 modules, -Werror); docs EN/UK built, 0 unknown labels, 0 broken guide links · nro: built (ReleaseWithInstall) · switch: pending — Keep/B/Delete, manual /firmware, sibling preservation, install/deletion errors, ZIP/network regression; [USER] updater-firmware-folder-delete screenshot and scene 21 recording.

## v0.14.004 — Consistent TegraExplorer version selection
- Route 8GB DRAM and selected TegraExplorer payload launches through the shared version check: install missing TE, upgrade older SD copies, preserve equal/newer SD versions. Verify staged writes and retain the old payload during replacement; update EN/UK docs and video preparation notes.
- host tests: pass (full, 67 TE checks); Switch C++ syntax checks: pass (3 modules, -Werror) · nro: not built · switch: pending — missing/older/equal/newer TE, selected paths, write failures, profile transfer and downgrade; test 8GB only on modified hardware.

## v0.14.003 — Abandon unfinished TegraExplorer operations
- Add Cancel / Don't remind again / Retry to unfinished profile dump prompts; abandonment clears guarded staging, pending state, scripts and reopen notifications, preserving completed and safety backups. Update translations, EN/UK docs and video 07; [USER] users-unfinished-dump screenshot and scene 19 recording pending.
- host tests: pass (full + final quick); Switch C++ syntax checks: pass (3 changed modules, -Werror) · nro: not built · switch: pending — test Cancel, retry, abandonment across Hub restart, fresh operation and unrelated startup preservation.

## v0.14.002 — Short save-type badges
- Use Acc, Device, BCAT, Cache, Temp, Sys and SysBCAT as fixed badge labels; keep existing colors and type aggregation. Update EN/UK docs and video subtitles.
- host tests: pass (full; final quick pass) · nro: not built (user builds) · switch: pending — check shortened labels in all save layouts.

## v0.14.001 — Save-type badges for complete game bundles
- Show distinct fixed-English Account, Device, BCAT and Cache badges from actual live slots or source-isolated backup children; preserve type coverage across representative replacement and omit badges for games without saves. Update EN/UK docs, video script and guide.
- host tests: pass (full, before final fixed-label adjustment) · nro: not built for final changes (user builds) · switch: pending — badge readability in List, Grid, GridDetail and HbMenu; [USER] retake saves-list screenshots and scene 3.

## v0.13.1000 — Complete game save bundles and source-isolated restore
- Show games with Account, Device, BCAT or Cache saves; back up complete game bundles. Keep restore histories and unchanged-backup checks within the selected creator; preserve known save spaces and legacy unknown-space archive identity before mutation. EN/UK docs, guide and video scripts updated.
- host tests: pass (full; final quick pass) · nro: built · switch: pending — Animal Crossing Device+BCAT, multi-user bundles, USB/source switching, legacy restore and recovery copies; [USER] retake changed save screenshots and video scenes.

## v0.13.999 — Saves: backup skips unchanged saves; archived games count as deleted; sort by name/size
- Create backup / Backup now skips a save whose newest backup in the chosen location has the same commit id and timestamp (no more identical copies); the separate "Create backup if newer" action is gone (`IsBackupUpToDate`). Message: "N backup(s) created, M already up to date." Docs en/uk updated.
- Animal Crossing was still not in Deleted Games: archived games keep their record and content list with storage None, so `BuildInstalledAppIds` called them installed. Installed now means a base program (Application meta) on SD, NAND or game card.
- Sort: Updated / Alphabetical / Size (all saves of the game together, `Entry::sort_size`); live saves and each backup section sort on their own. v0.13.998 (backup-skip only) was built, never deployed.
- host tests: pass (quick) · nro: built · switch: pending — Animal Crossing in Deleted Games; backing up an unchanged save says "already up to date"; Sort → Size/Alphabetical

## v0.13.997 — Saves: Deleted Games lists games with only Device/BCAT saves
- Animal Crossing (only Device + BCAT saves) was missing from Deleted Games, so a Hub backup of all deleted games skipped it: the type filter defaults to Account. Deleted games with a save of any non-system type now get a tile (one `DiscoverSaveDataInfo()` pass). Found by comparing 129 Hub/DBI backups with the MTP Saves drive: all identical, Hub covered 55/57 saves, DBI 57/57.
- host tests: not run (UI-only) · nro: built · switch: pending — Animal Crossing in Deleted Games, backup writes Device + BCAT

## v0.13.996 — Saves: backup scan drawn in place of the grid; Deleted Games opens no archives
- The v0.13.994 progress box covered the whole screen. The library scan now runs on a menu-owned thread (`BackupScanJob`, `PollBackupScan`) and the Backups tab draws "Reading backups", a bar, "N / total" and the current path where the grid goes; other tabs stay usable meanwhile, leaving the menu cancels it.
- Deleted Games no longer reads the whole library: it needs only names, now taken from backup folder names (`ReadBackupNames`: game folder + title id from the first archive name, no archive opened).
- Backups grid: row gap 34 -> 60 px, section label centred in it (DBI label no longer touches the Kefir Hub row above).
- host tests: not run (UI-only) · nro: built · switch: pending

## v0.13.995 — Saves: YouTube tile shows even with only a Cache save
- v0.13.994 still hid YouTube: the list's type filter defaults to Account and YouTube has only a Cache save. Installed 0x05… apps now get a tile when they have a save of any type (one extra `DiscoverSaveDataInfo()` pass, only when such apps exist).
- host tests: not run (UI-only) · nro: built · switch: pending — YouTube in Installed Games

## v0.13.994 — Saves: YouTube listed; backup library read under a progress box
- Save menu skipped every 0x05… app as a forwarder, so YouTube (05003A400C3DA000 on this console) and its Cache save never showed and never got backed up. 0x05… apps now count as installed and show when they have a save (`BuildInstalledAppIds`).
- Opening Deleted Games / Backups froze the UI while every backup archive was opened (hundreds of DBI zips). The tab now switches at once; the library is read in a progress box with "N / total  <path>" and Cancel (`StartBackupScan`, two-pass `ReadBackupEntries`). New key "Reading backups" in all languages.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — YouTube in Installed; Deleted Games shows the progress box, no freeze

## v0.13.993 — the previous session's log is kept as log.prev.txt
- `log_file_init` renames `log.txt` to `log.prev.txt` before starting a new one (`log.cpp`). A crash or an odd exit used to leave no trace: the next launch truncated the only log (2026-10-04: a reported crash had no log, and Atmosphère wrote no crash report since 2026-09-30).
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — relaunch twice, `/config/kefir/log.prev.txt` holds the earlier session

## v0.13.992 — NSP file names keep Cyrillic and other non-Latin letters
- `ResolveExportTitleName` used an ASCII-only sanitizer, so "Mario + Rabbids Битва за королевство" became "Mario + Rabbids _ _ _" in NSP names (MTP Games drive, SD dumps) while folder names kept it. It now uses the UTF-8 sanitizer the folders use (only `\ / : * ? " < > |` and control codes become `_`), trims spaces, and truncates on a character boundary; `SanitizeAsciiTitleName` removed. Host test updated (Cyrillic, Japanese, boundary cut).
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: verified over MTP — "Mario + Rabbids Битва за королевство [010067300059A000][B+U589824+4DLC].nsp", "Pokémon Legends_ Arceus …"

## v0.13.991 — MTP Games drive reads tickets again; MTP on by default next to USB storage
- The real cause behind v0.13.990's report (console log): every es call from the MTP drive failed with 0xE401 (invalid handle) — es was only opened by the Games menu, so with MTP alone no ticket could be read and only key-area content (no rights id) was dumped. `BuildNspEntries` / `BuildMergedNspEntry` now open es themselves. `mtp_enabled` defaults to on; the startup rule that switched MTP off when USB storage was also on is gone — the port already goes to what is plugged in (`haze::Init` drops the host stack, `haze::Exit` restores it). Docs: settings.md.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: verified over MTP (nxlink to the console) — Merged lists all 18 games with updates and DLC (e.g. Cuphead [B+U655360+1DLC]); Separate shows base + update + DLC, Cuphead opens at once. Open: NSP file names replace Cyrillic with `_` (folder names keep it).

## v0.13.990 — MTP Games drive lists every game; Games and Saves drives on by default
- User report (console, 2026-10-04): Merged showed 3 of 18 games, Separate folders empty (Cuphead, Mario Galaxy 2) or update only (Mario Wonder). Cause: an NSP needs each content's ticket and Hub read only common tickets, so games with a personalized ticket (eShop, DBI installs) failed, and one failed component dropped the whole game. Now `title_nsp.cpp` falls back to the personalized ticket (new es 15/17, converted to common by `PatchTicket`) with the common certificate chain from any common ticket (`es::GetAnyCommonCertificate`); Separate skips only the broken component, Merged keeps every component that builds and is named after what it holds. `mtp_show_games` / `mtp_show_saves` default to on.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — Merged lists all games, Cuphead / Galaxy 2 / Wonder show base + update + DLC, copying one works; Cuphead no longer hangs

## v0.13.989 — game restrictions switched at install too (plan F.11, part 2)
- Settings → Install → "Game restrictions (need sigpatches)": start without linked account, allow screenshots, allow video capture (off by default, stored in config.ini `[install]` by `control_patch`, not in App). After an install, each installed game/update gets `control_patch::PatchInstalled` (both install paths in `yati.cpp`); a failure is logged, the install still counts. Docs: settings.md, games.md anchor.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — turn "start without linked account" on, install a game that needs one, launch without a linked account

## v0.13.988 — game restrictions on an installed game: linked account, screenshots, video (plan F.11, part 1)
- Game details → **+** → "Restrictions": three switches read from the control data; a change patches every installed Control NCA of the game (base + update, SD + NAND): decrypt the RomFS section, patch control.nacp (`startup_user_account`, network license bit, `screenshot`, `video_capture`), rehash IVFC after verifying the stored hashes, update the fs header hash, encrypt, write a placeholder and re-register under the same content id, invalidate the ns control cache (`control_patch.cpp`, `nacp_patch.hpp` + host test with a synthetic IVFC tree and RomFS). New `ncm::ListAllKeys`, reused by the cleanup. Needs sigpatches.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — toggle each switch on an eShop game and a cartridge-dumped game, with and without an update, launch, screenshot/record; a refused layout must leave the game untouched

## v0.13.987 — Tools → System information (plan F.14, after DBI 905)
- Report in sections: firmware (version, name, hash, hardware, retail, DRAM id, device id, serial, nickname, language, region, parental controls), Atmosphère (version, target firmware, key generation, git commit, RCM patched, emuMMC, USB 3.0), battery and power (charge, raw, health, charger, charging, temperature, voltages and current limits on 17.0.0+), hardware (BT/Wi-Fi MAC, configuration id, battery lot). Saved to `/config/kefir/system-info.txt` and opened in the text viewer (`system_info.cpp`). Not yet: SD card CID, burnt fuses, MAX17050 registers, play activity.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — open it, check values against DBI's screen

## v0.13.986 — JKSV / Checkpoint folders restore for a new user when the game is installed (plan F.15)
- A save folder without metadata no longer stops with "Backup folder metadata is missing…": it goes through `PlanAccountSaveCreation` like a ZIP without metadata, sized from the installed game's NACP, or "… is not installed. Install the game…" when it is not (`save_restore_route.cpp`). Docs: saves.md.
- host tests: pass (full) · nro: built (ReleaseWithInstall) · switch: pending — restore a JKSV folder for a user without a save of an installed game

## v0.13.985 — Tools → Clean system junk works (plan F.4, after DBI 905)
- One list of switches, then "Run selected" (`system_cleanup.cpp`): old game updates (older than the newest of the same game, SD+NAND, ns record re-pushed), lost content on SD / NAND (content ids no registered meta uses, meta ncas kept), unfinished installs (CleanupAllPlaceHolder), unused tickets (common + personalized whose rights id no installed content uses; new es Delete/Count/ListCommon), `/atmosphere/erpt_reports`, `/atmosphere/contents` folders of games without an app record (sysmodules never match), saves of removed users (off by default). Notification shows items removed and space freed. Not taken: downloaded system update, ticket cache, "fix tickets" (no reliable API yet). `system_cleanup_plan.hpp` + host test.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — run with all on, check games still launch (eShop + pirated + cartridge with update), freed space shown

## v0.13.984 — force a game's language; translation packs set it on install (plan F.8)
- Game details → **+** → "Force language" (only the game's languages + Off) writes Atmosphère `[override_config] override_language` into `/atmosphere/contents/<tid>/config.ini` (other keys kept, minIni); the Languages stat shows "Forced: …". Installs read `kefir_lang.json` from the PFS0 root (`{"format":1,"title_id":…,"language":"en-US"}`, both stream and random-access paths) and apply it after the title is registered. Format for the swuk_shop_nx repacker: `docs/dev/KEFIR-LANG-PACK.md`. `forced_language.hpp` + host test.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — force English on a game, launch, check language; Off; install an NSP with kefir_lang.json

## v0.13.983 — file browser extracts RAR, 7z, TAR, GZ, XZ, BZ2 (plan F.9b)
- "Extract" (was "Extract zip") now also takes rar/7z/tar/tgz/gz/xz/txz/bz2/tbz2 via libarchive (`archive_extract.cpp`, reads through `fs::File` so SD, USB and mounts work, seekable for 7z/rar); entries leaving the target folder are skipped (`archive_extract_plan.hpp` + host test); a bare .gz/.xz/.bz2 becomes one file without that extension. New build dependency `switch-libarchive` (README, CI step). New result code `ArchiveRead`.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, +430 KB, no first-party warnings) · switch: pending — extract a .rar, a .7z and a .tar.gz to the current folder, cancel a big one

## v0.13.982 — Phase S done: every docs screen shot in English and Ukrainian from the DocsDemo build (S.6)
- 88 recipes + 2 web pages, all taken in en and uk (176 + 4 PNGs, each checked) with `tools/docs/shoot.ps1 -Lang en,uk` in one unattended Eden run; the 49 old English shots retaken from DocsDemo for one look. `user` (console or PC side only): install-mtp-explorer, network-ftp-client, sharing-mtp-pc, console-transfer-ip-entry (Eden keyboard opens outside the frame), sharing-web-album (Eden album holds the owner's screenshots). uk shots synced into the guide site clone (switch-hub, branch kefir-hub, local commit ef9ff16e, not pushed).
- DOCS_DEMO: minimized install = background session (the badge over a working menu). Tools: shots.json `ini` / `startup` / `fresh` / `crop` / `web`, shoot.ps1 stops the Hub before writing config.ini, Sync retries the `ready` file, Hide-OwnData also hides /games and /pictures, sync_site_shots.py skips binaries and creates the image folder; demo save backups moved to `dumps/<title id>/` (the game-name folder changes with the UI language); fixtures for pictures, a text file, the changelog `____` section end. docs build: pass (en, uk; 59 links, 0 broken).
- Found, not changed (product): restoring a save looks in `dumps/<game name>` with the name in the console language, so backups made under another system language are only found through the title id folder; the USB badge says USB 3.0 because Eden's system_settings.ini forces it.
- host tests: pass · nro: built (DocsDemo, ReleaseWithInstall; 0 demo symbols in release) · switch: n/a

## v0.13.981 — DocsDemo: frozen demo scenes, game card, USB drive, console transfer (Phase S.4)
- DOCS_DEMO only: `[demo] scene=<name>` opens a frozen screen after start (`demo_scene.cpp`, `demo_install.cpp`: install queue review over fixture paths with deferred analysis, SD queue mid-install with speed graph, minimized, screensaver, summary 3 installed / 1 failed, MTP and FTP sessions, USB queue, Extract Options, firmware install prompt, TegraExplorer restore prompt; DemoSession never starts a thread or a source). PC Install (USB) stays on "Waiting for PC"; the titles.json `gamecard` game is the inserted card; a read-only SD folder is a USB drive (`ums0:/` in the header); Console Transfer takes a fictional sending console and lists its backups from an http fixture; microSD size from titles.json `sd`. Fixtures: demo /games files, USB drive folder, SMB location (TEST-NET 192.0.2.30, never reached). eden.ps1 also hides the owner's /games files while shooting; Test-Path -LiteralPath (names with [..] were read as wildcards). shoot.ps1: scene shots get their own launch per language.
- Recipes + en PNGs: install-sd-card-queue-review/-queue-progress/-minimized-badge/-screensaver/-summary, install-mtp-progress, network-ftp-progress, install-usb-waiting/-queue, console-transfer-remote-list/-te-confirm, install-gamecard-games-row, file-browser-split/-sources, settings-sources, software-extract-options, updater-firmware-confirm. `console-transfer-ip-entry` = user (Eden's keyboard opens outside the frame). The USB badge reads "USB 3.0 Enabled" as Eden's system_settings.ini leaves USB 3.0 forced (marker says USB 2.0).
- host tests: pass · nro: built (DocsDemo, ReleaseWithInstall; 0 demo symbols in release) · switch: n/a

## v0.13.980 — DocsDemo: network replies from fixtures (Phase S.3)
- DOCS_DEMO only: every http(s) request is answered from `sdmc:/config/kefir/demo/http/<host>/<path>` (`demo_http.cpp`, name rules in `demo_http_path.hpp` + host test; POST = path.<fnv1a32 of body>; the log prints each URL, its file and a missing POST body), nothing reaches the network. Ownfoil discovery finds one fictional shop; Wi-Fi shows two saved networks; account link/unlink is refused in demo builds (a stray A on "Link and reboot" during a recipe ran the real link in Eden; the account save stayed closed, nothing was written). Fixtures (fictional): App Store repo + generated icons/screens, Themezer page + previews, nx-links (Kefir 930, firmware 22.5/22.1/20.5), Kefir changelog, Hub release 0.14.0 (no .nro asset, so nothing installs), Ownfoil Home Shop catalog + title page, nx-cheats-db for Borshch Royale, translations cache, Kefir version file; images by `tools/docs/make_demo_images.py`. shoot.ps1: per-recipe `"ini"` and `"startup"` (own launch per language).
- Recipes + en PNGs: software-appstore-grid/-entry, themes-themezer-grid, updater-main/-changelog/-downgrade-warning/-hub-update-prompt, network-ownfoil-servers/-catalog/-install-panel, kefir-settings-translate, settings-about, system-tools-wifi, cheats-select. Moved to S.4 (scene): software-extract-options (needs a typed URL), updater-firmware-confirm (needs a downloaded firmware). Docs: Ownfoil opens the catalog directly when one server is saved (network.md says to select a server first).
- host tests: pass · nro: built (DocsDemo, ReleaseWithInstall; 0 demo symbols in release) · switch: n/a

## v0.13.979 — MTP Games drive: a Mods folder in every game folder (plan F.12)
- With the Separate or Both dump format each game folder lists `Mods` (localized): the game's `/atmosphere/contents/<tid>/` on the SD card, readable and writable (create, write, rename, delete files and folders); NSP files stay read-only, `.`/`..` segments are rejected (`ParseGamesPath` → `PathKind::ModsPath`, host test), drive free space = SD free space so PCs allow copies. Docs: sharing.md.
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — copy a mod folder into Games/Separate/<game>/Mods from Windows, rename/delete it, check it lands in /atmosphere/contents/<tid>

## v0.13.978 — split the MTP Games drive proxy (no behaviour change)
- `haze_game_proxy.cpp` (598 lines) → class in `include/haze/haze_game_proxy_internal.hpp`, filesystem ops in `haze_game_proxy.cpp`, game scan and NSP caches in `haze_game_proxy_catalog.cpp`; room for the per-game mods folder (plan F.12).
- host tests: not run (no logic change) · nro: built (ReleaseWithInstall, same size as 0.13.975) · switch: pending (MTP Games drive lists and copies as before)

## v0.13.977 — DocsDemo: demo saves, save backups, linked users (Phase S.2)
- DOCS_DEMO only: `save_discovery.cpp` appends one account save per titles.json save (owner = Eden profile at that index); `ListUsers` shows the first two profiles as linked. `tools/docs/make_demo_backups.py` writes Kefir Hub backup archives (`.nx_save_meta.bin`, owner uids from Eden profiles.dat) into fixtures `dumps/`: three dated Stonks Tycoon backups (Pixel), Borshch Royale for Pixel and Guest. Eden profiles Pixel, Kotyk, Guest were already set up. `eden.ps1`: Start-Hub moves the owner's own backups on the Eden SD (real games and nicknames) to `user/sdmc-hidden-by-docs`, shoot.ps1 / `Restore-OwnData` put them back; nothing is deleted.
- Recipes + en PNGs: `saves-list`, `saves-backup-options`, `saves-select-backup`, `saves-restore-confirm` (dialog only, No focused), `saves-backup-group`, `users-list`, `users-delete-hold` (dialog only, never held).
- host tests: pass · nro: built (DocsDemo, ReleaseWithInstall; 0 demo symbols in release) · switch: n/a

## v0.13.976 — Users: the separator in user headers shows as a dot
- Users grid header and the profile backup lists (restore library, remote list) printed "В·" (a UTF-8 "·" saved through CP1251) between the nickname and the link status; now "·". No other such bytes in sphaira/ or i18n.
- host tests: pass · nro: built (with v0.13.977) · switch: pending (Users screen header)

## v0.13.975 — Phase F: fill free space with zeros, hex view, mods size/delete, backup before save delete
- Tools: "Fill free SD space with zeros" works (was "Coming soon") + new "Fill free NAND space with zeros" (`zero_fill.cpp`: one ncm placeholder of free space − 64 MiB, written with zeros, always deleted; B cancels). File browser → Advanced Options → "View as hex" (`TextMode::Hex`, streamed pager, `text_helper::FormatHexLine/ReadHexPage` + host test, fixed-cell drawing for aligned columns). Game card shows mods size; "Delete mods" (keeps `cheats/`); deleting games with mods offers "Delete with mods". Deleting a live save first writes an AUTO backup (save is kept if the backup fails). Phase F added to plan.md (DBI comparison).
- host tests: pass (quick) · nro: built (ReleaseWithInstall, no first-party warnings) · switch: pending — fill SD/NAND (cancel too), hex view of a large file, mods size/delete + delete with mods, save delete leaves an AUTO zip

## v0.13.974 — DocsDemo: demo games with names, covers, contents and cheats (Phase S.1)
- DOCS_DEMO only: wraps `nsGetApplicationControlData` (NACP: name in the UI language in every slot, publisher, version, cover JPEG), `nsListApplicationContentMetaStatus` (base, updates, add-ons on the titles.json storage) and the ncm calls behind sizes and the move plan (`ncmContentMetaDatabaseList/ListContentInfo/Get`, `ncmContentStorageGetRightsIdFromContentId`); `title_info.cpp` skips the nxtc cache and `LoadControlManual` for demo ids, `lang` clears the title cache; Build ID for demo games from titles.json (`cheats_lookup.cpp`). Fixtures: cover `borshch-royale.jpg` (press-f.jpg had no game), two Stonks Tycoon cheat files.
- Recipes + en PNGs: `games-list`, `games-details`, `games-move-summary`, `cheats-files` (uk replay checked: Ukrainian game names). `cheats-select` moved to S.3 (cheats come from CheatSlips online). Stale files removed from build/ReleaseWithInstall romfs (ru.json, two .te); release romfs now equals a clean copy.
- host tests: pass · nro: built (DocsDemo, ReleaseWithInstall; 0 demo symbols in release) · switch: n/a

## v0.13.973 — DocsDemo: focus-free Eden input, every language on one screen (Phase S.0b)
- DOCS_DEMO only: the Hub reads button presses from `sdmc:/config/kefir/demo/input.txt` (`demo/demo_input.cpp`, one hook in `App::Poll`; commands `demo_cmd.hpp`: buttons, `wait`, `lang <code>` = new language + menus rebuilt on the main screen, `ready`); the old-forwarder notice is skipped. `eden.ps1` B/W/Shot/Lang go through that file (PostMessage removed), `Set-HubLang` writes language codes; `shoot.ps1` launches Eden once and loops the languages per shot. Recipe `index-tools-tab` + startup steps in shots.json.
- Checked: `shoot.ps1 -Lang en,uk -Only index-tools-tab` with Eden in the background, no clicks: both PNGs, correct labels per language, EmuNAND row (PNGs not committed, S.6 retakes all).
- host tests: pass (new tests/test_demo_cmd.cpp) · nro: built (DocsDemo, ReleaseWithInstall) · switch: n/a (release path unchanged when OFF)

## v0.13.972 — DocsDemo build switch (Phase S.0)
- `option(DOCS_DEMO OFF)` + `DocsDemo` preset (build/DocsDemo/kefir-hub.nro); `source/demo/`: titles.json read once, `-Wl,--wrap=nsListApplicationRecord` appends the six demo ids after the real records. Eden has no BIS fs (fsp-srv cmd 11), so the header had no NAND row: `#if DOCS_DEMO` hooks in `fs::GetStorageSpaces` (NAND space from titles.json `nand`) and the header EmuNAND label (App::IsEmummc unchanged). `nm`: demo symbols only in DocsDemo ELF, 0 in ReleaseWithInstall (the planned `strings nro | grep __wrap_` is 0 for both: nro has no symbols).
- Eden network (decides S.3): DNS and TCP work, HTTPS fails in the handshake (`code: 0 SSL connect error`, Eden ssl service) in the normal build; App Store screen itself not opened (Eden needs window focus for keys: PostMessage alone is ignored while unfocused). Games in Eden: 6 entries (ids, placeholder icons), EmuNAND 18.60 GB row shown.
- host tests: pass · nro: built (DocsDemo, ReleaseWithInstall) · switch: n/a (demo build only; release path unchanged when OFF)

## unreleased
- docs: battery calibration drafts: the drain is full load and brightness down to 3.2 V (v0.14.308).
- docs: Hub docs published at https://hub.customfw.xyz/ (Pages custom domain of this repo; customfw.xyz/kefir-hub/ redirects there): indexed, canonical links and per-language sitemap.xml (`DOCS_SITE_BASE` in build.sh → `site_url`), robots.txt; the guide preview moves to /guide/ and stays noindex. docs build: pass (local, DOCS_SITE_BASE set).
- docs: online preview https://customfw.xyz/kefir-hub/ (GitHub Pages, `.github/workflows/docs-preview.yml`): Hub docs from branch `docs` (en, `/uk/`) and the reworked guide from rashevskyv/switch branch `kefir-hub` under `/guide/`, rebuilt on push to either (switch sends `guide-updated`); edit link on every page, noindex. mkdocs.yml: repo_url/edit_uri/noindex/language links from env (unset locally = as before). docs build: pass.
- test: tests/test_demo_fixtures_contract.py (plan S.5) — DOCS_DEMO fixtures: titles.json ids/icons (256x256 JPEG)/save owners, every JSON http fixture parses, demo save backups carry a valid 128-byte .nx_save_meta.bin of a demo game with an owner, shots.json entries are recipes or user; runs in tests/run.sh. host tests: pass.
- docs: plan S.0b — focus-free input for Eden (commands from a file in DOCS_DEMO) and every language shot on one screen without restarting Eden.
- chore: screenshots in any UI language — recipes (`docs/site/shots.json`: button presses recorded by `tools/docs/eden.ps1` Rec/Shot), replay per language `tools/docs/shoot.ps1 -Lang uk,en` (sets `[config] language`, `[demo] scene`), fixtures `docs/site/fixtures/sdmc/` (six meme demo games with covers for Phase S), `tools/docs/sync_site_shots.py` (uk shots into the guide site, `inc/hub-shot.html`), shotlist recipe column; plan Phase S (DOCS_DEMO build). Scripts checked in PowerShell 7 with stubs; not yet run against Eden.
- docs: install/usb requirements and site inc/zadig.txt — Windows USB driver now installed by DBI Backend Qt 2.9.0 (WinUSB), ns-usbloader/Fluffy still need libusbK via Zadig, udev rule on Linux; plan D.1 done.
- docs: skill `update-docs` (.agents/skills, stub in .claude/skills; rule 5 in AGENTS.md) — how any agent keeps docs/site, screenshots, video scripts and the guide site in step with the code; tools/docs (eden.ps1, web-shot.mjs, check_site_links.py); label check warns about doc labels missing from the code; Console Transfer listed as under review.
- docs: video tutorial scripts `docs/video/01..09` (scene table, UK+EN voiceover, draft subtitles via `docs/video/srt.py`); docs fixes from the site pass (Album needs R on Kefir, assoc ini, /firmware is cleared), uk docs use «папка».
- docs: user docs site `docs/site` (MkDocs, EN+UK, 23 pages written from code); UI names as `[[en.json key]]` resolved from prod i18n per language (`tests/test_doc_labels_contract.py`); `shot` markers + `docs/site/shotlist.py` for screenshots; coverage map `docs/dev/DOCS-COVERAGE.md`, code findings `docs/dev/AUDIT-2026-10-02-docs.md`. docs build: pass; host tests: pass.
- chore: context diet — AGENTS.md/CLAUDE.md/plan.md, CHANGELOG from git history, junk untracked, one test-build skill, graphify hook.
- docs: README 435 -> 109 lines; its feature detail moved into docs/wiki (new Interface-and-Navigation.md).
- test: drop C++ source-text assertions from Python contracts (9 files deleted, static functions removed from 21); i18n JSON checks kept.
- docs: plan 2.2 table — every remaining Python test mapped to its C++ mirror (1 PURE part, 1 DROP, rest SEAM/KEEP).
- test: tests/run.sh honours `// LINK: <libnx-free .cpp>` lines in host C++ tests.
- test: DBI root-marker and save-entry matrix moved from Python model to tests/test_dbi_root_marker.cpp (real path_util.hpp).
- test: drop test_shutdown_lifecycle_contract.py (Python MockSystem of exit interleavings; mirrors no callable C++, hardware-only).
- docs: docs/dev/ARCHITECTURE.md — directory map, 19 Menu structs, thread map, god-node rules, build/test, i18n.
- docs: wiki Developer-Guide.md (architecture, changelog, build, host tests); README feature headings verified in wiki.
- docs: tools/i18n-translate/README.md (translate, add a language, parity check); module_catalog README checked (its test_catalog has 1 stale source-text test).
- test: `tests/run.sh --quick` runs host C++ tests + dead-symbol guard only (~20 s).
- chore: tools/dev/check.ps1 runs `tests/run.sh --quick` (or `-Full`) in WSL from Windows (not executed here: no PowerShell/WSL in this environment).
- test: drop source-text assertions — tests/test_save_restore_contract.cpp (only grepped .cpp text) deleted; test_catalog.py loses its uninstaller_menu.cpp text check (was the 1/9 failure; 8/8 pass).
- chore: .graphifyignore excludes docs/dev/CHANGELOG.md, docs/dev/history/, graphify-out/; after `graphify update .` CHANGELOG (was #2, 640 edges) is gone from God Nodes.

## v0.13.971 — restore of an uninstalled game's save names the game
- Restoring a backup whose game is not installed (no control data, archive without owner/metadata) now says "<game> is not installed. Install the game to restore its save." instead of "Application control data is missing save data owner." New status `GameNotInstalled`; 26 translations; docs saves.md EN+UK.
- host tests: pass; nro: built; switch: pending (restore a backup of an uninstalled game, e.g. from the Backups tab).

## v0.13.970 — Backup owner names: safety copies and two users with one nickname
- Found in Eden on the user's `/dumps` + DBI saves: safety copies (`recovery.zip`, no `.dbi_save_info.ini`) showed an id code; they now take the name from another backup of the same uid. The user's console has two accounts named "nin10do": tiles and rows now add the same `(XXXX)` tag the user picker already uses, so the two are told apart.
- Also seen, not changed: same game + owner from Kefir Hub and DBI is one tile (in the first source's section) with one row per source; backups that hold only metadata (Celeste, 1-2-Switch from v0.13.907) are left out of the library as before.
- host tests: pass; nro: built; switch: pending.

## v0.13.969 — Backups show the owner's name from the archive
- A backup of a user who is not on this console showed an id code (C37BD4AE); DBI shows the nickname. The metadata reader now keeps "Account=" from `.dbi_save_info.ini` (DBI and Kefir Hub archives both write it; `path::IniAccountName`, host-tested on the user's files) and `FormatBackupAccount` uses it when the uid is not a console account, so tiles, rows, the header, the user question and the confirmation say "Shark". The single-backup "Restore for user" question now also names the game, owner and date. Folder backups are not covered.
- host tests: pass; nro: built; switch: pending (Backups tab names).

## v0.13.968 — Backups tab: no "Restore all", a one-save tile opens its actions
- User decision: a tile now holds one owner, so "Restore all" had nothing to combine. Removed (`RestoreAllForGame`, `PromptRestoreAllDestinations`); a tile with one backup group opens Backup Action directly, as DBI does; a tile with several (slots, Device + BCAT) lists them first. Several saves at once = select tiles with X. Back from Backup Action returns to the list only when there is one.
- host tests: pass; nro: built; switch: pending (B5).

## v0.13.967 — Backups tab: one tile per game and user
- User decision after the Fall Guys report: backups of one game from different users are no longer one tile with a cross-user "Restore all". The Backups tab groups by game + owner uid (device/BCAT backups of a game share an owner-less tile); the owner is drawn on a strip at the bottom of the icon (grid), after the name (list) and in the header. Back navigation finds the tile by game and owner.
- Compared in Eden with DBI 810 on the user's own `/switch/DBI/saves` (DBI v119 from the card does not start in Eden: OpenBisFileSystem is not implemented): DBI lists one row per backup with the owner nickname from `.dbi_save_info.ini`; we show an id code for users not on the console (not changed yet).
- host tests: pass; nro: built; switch: pending (B3, B5).

## v0.13.966 — Restore: say whose backup the user question is about; a clash asks again
- User report (Fall Guys, "Duplicate restore target slot selected"): the card holds two DBI backups of the game from two users (Shark, not on this console; nin10do). "Restore all" asked "Restore for user" twice with nothing telling the backups apart, so both went to one user. The question now reads "Restore for user (game · backup owner · date)" (`BackupPickerTitle`), and a clash explains itself and asks that save again instead of ending the restore (stops if the console has one user).
- The old message key is replaced in all 26 locales (translated by hand). host tests: pass; nro: built; switch: pending (B5 with Fall Guys).

## v0.13.965 — Saves: tab switch reuses the scanned backup library
- Evidence (`scratch/log-saves-session-v934.txt`): Installed tab scans in ~20 ms, Deleted and Backups in ~980 ms each time, all of it in `ReadBackupEntries` (opens every archive). `ScanHomebrew(true)` on a tab switch reuses the last result; any other rescan and every `OnFocusGained` (dialog, transfer or another screen closed) drops the cache.
- Still ~1 s: the first visit to Deleted/Backups after opening the screen or after any action. Known limit: files added over MTP/FTP while the screen stays open and focused appear after the next action.
- host tests: pass; nro: built; switch: pending (tab switch speed, B2: a new backup is listed right away).

## v0.13.964 — Star/Unstar on L3
- Homebrew, Themes and Themezer: Star/Unstar moves from R3 to L3, so it no longer overlaps with R3 (expand a minimized task). Docs EN+UK, wiki and video scripts 08/09 updated.
- host tests: pass; nro: not built (built with v0.13.965); switch: pending.

## v0.13.963 — Batch save restore: one account question, one confirmation
- Restoring several selected saves asks "Restore for user" once for the whole batch (new item "Choose for each save" keeps the per-save question; the batch asks per save by itself when two selected backups would land in the same slot of one account). `CanShareAccount` in `save_batch_util.hpp`, host-tested.
- The paged confirmation (Item 1 of N, Next/Back/Restore) is replaced by one dialog that lists every save and its target (first 6, then "+N"). Three unused `PromptBatchRestoreTargets` overloads removed. New string translated in all 26 locales by hand (the translation proxy was down); docs EN+UK updated.
- Not changed: "Restore all" of one game still asks the user per account save. host tests: pass; nro: built; switch: pending (B5).

## v0.13.962 — Minimize/Expand on R3; File Browser Split back on L3
- User decision after v0.13.961: the background-task badge (install queue, MTP/FTP/web transfers) is minimized and expanded with R3 from any menu; File Browser Split returns to L3. In the install review queue "Package target" moves from R3 to L3 to free the button. L3 Launch in Games no longer collides.
- Known overlap: while a task is minimized, R3 expands it instead of Star/Unstar in Homebrew, Themes and Themezer.
- Docs (EN+UK), wiki, README, video scripts 01/02/03 and the guide site updated; script 09 restored. Screenshots with the stick glyph in the footer or badge still show the old button: retake pending.
- host tests: pass; nro: built; switch: pending (A10).

## v0.13.961 — File Browser Split on R3; minimized install badge shows Finished (A10)
- File Browser: Split moved from L3 to R3, because L3 expands a minimized background task from any menu.
- Minimized install badge: after the last package (Summary, or an MTP/FTP session still waiting for more files) it shows "Finished" and a full bar instead of N/N with an empty bar; "Cancelled" for a cancelled session. Docs (EN+UK), video script 09 and subtitles updated. Screenshots `file-browser-list` and `file-browser-picker` still show the L3 glyph next to Split: retake pending.
- Hardware: section A re-run by the user after v0.13.960 — all PASS (3.2 and H3 closed). host tests: pass; nro: built; switch: pending (A10: R3 Split, Finished badge).

## v0.13.960 — MTP progress-box state machine (3.2), no behaviour change
- The five `g_mtp_*` flags are one `MtpTransferState g_mtp_state`; every change goes through pure transitions in `include/haze/mtp_transfer_state.hpp` (`OnFileStart`, `OnFileDone`, `OnUserCancel`, `OnWorkerCancel`, `OnUiLaunch`, `OnUiClosed`, `OnSessionEnd`, `OnInit`, `TransferredBytes`). Call sites in `haze_helper.cpp` / `haze_internal.cpp` keep the mutex and apply the returned action.
- New `tests/test_mtp_transfer_state.cpp` (79 checks on the real header: Switch cancel, PC cancel, idle-window cancel, late-file relaunch, exit during transfer, repeated cancel). Deleted: `tests/test_mtp_cancellation_models.py` (Python model of itself; the contract test keeps the real patch-chain scenarios) and `tests/test_mtp_progress_calc.cpp` (local copies; its one real function is now tested through the header).
- host tests: pass; nro: built; switch: pending (re-run checklist section A).

## v0.13.959 — USB waiting-screen test exercises the real code (2.8, 1 of 10)
tests/test_usb3_indicator.cpp re-implemented the badge text choice and the warning-card position locally. Both now live in ui/menus/dbi/usb_status_text.hpp (UsbStatusTextKey, WaitingWarningY), dbi_draw.cpp calls them, and the test includes that header. No behaviour change: same five strings, same max(text bottom + 35, 470). Nine copy-tests remain in 2.8. host tests: pass · nro: built (checkpoint v0.13.959) · switch: pending (PC Install (USB) waiting screen shows the same badge text)
## v0.13.958 — fix the -Werror build (1.5)
The first -Werror build failed on warnings my path filter had missed because they are reported inside dependency headers: save_restore_route.cpp included libhaze's internal `haze.hpp` (unused there), which redefined ON_SCOPE_EXIT/R_TRY/R_THROW/R_SUCCEED for the rest of that file and pulled in two vapours warnings — include removed; `-fdiagnostics-all-candidates` was passed to the two C sources — now C++ only. Clean `ReleaseWithInstall` build with -Werror, 0 first-party warnings. host tests: pass (--quick) · nro: built · switch: pending (no behaviour change)
## v0.13.957 — graph holes: net.hpp parses, the rest are marked (3.5)
net.hpp: the braced default argument `= {}` stopped the tree-sitter parser for the whole header; `= nullptr` is the same empty std::function and parses. defines.hpp (macro-generated enumerators), nxlink.h / ams_su.h (extern "C" brace under #ifdef in a C header) and hbl/source/main.c (attribute macro before the name) have no trivial rewrite and carry a `// graphify: parse stop` note. host tests: pass (--quick) · nro: built (checkpoint v0.13.959) · switch: pending (no behaviour change)
## v0.13.956 — warning-free first-party build with -Werror (1.2)
Inventory after recompiling every first-party object: 21 warnings in sphaira/ (0 in hbl/, sysmodule/). Fixed all: 11 ternaries mixing Result with an FsError/Result_ enumerator (cast to Result), 4 missing switch cases in file_picker (default), unused GetFsSaveAttr deleted, enum|enum in devoptab_mtp_usb (u8 casts), a %lld/s64 format in yati_pipeline. `-Werror` is now on for the sphaira target (dependencies are separate targets and unaffected). 1.3: `tests/run.sh` exits 0 in WSL. host tests: pass · nro: built (checkpoint v0.13.959) · switch: pending (no behaviour change)
## v0.13.955 — starts in the Eden emulator
main.cpp: with no argv (Eden starts an .nro without one) use `sdmc:/switch/kefir-hub.nro` instead of exiting; when acc:u0 fails for lack of a launch property, fall back to acc:u1. Both paths are unused on a console (hbloader passes argv; acc:u0 works). Lets the docs screenshots be taken in Eden. host tests: pass (--quick) · nro: built (same change in a separate copy) · eden: starts, reaches the Homebrew tab · switch: pending (start from Album and from a title, as before)
## v0.13.954 — save restore: one confirmation, no cut-off mid-save, cancel is not an error
Hardware feedback on v0.13.953. (1) Restore asked twice: an untranslated «Restore save data to <slot>?» from ResolveRestoreTarget and then the real confirmation; a single matching slot is now taken without a prompt and the remaining confirmation names the game and the account. (2) Cancelling while a save was being rewritten left it half-written: ProgressBox::SetCancelDeferred — from the moment RestoreSaveZip starts rewriting until that save is written and verified, a confirmed cancel is only remembered; it is applied afterwards, so a batch stops before the next save. Cancel before the rewrite still stops at once. (3) A user cancel showed «Restore failed!»; it is now the toast «Restore cancelled.» (existing string). host tests: pass · nro: built (checkpoint v0.13.954) · switch: pending (B2/B4/B5: one prompt; cancel during a restore)
## v0.13.953 — save restore no longer requires MTP to be off
Restore refused whenever MTP was running, which with auto-MTP means whenever a PC is connected. The real conflict is narrower: the MTP «Saves» storage caches the save filesystems a PC browsed, and a mounted save cannot be opened again. haze::ReleaseSaveMounts() closes that cache before a restore; the «MTP is currently active» message now appears only while the PC has a file of a save open. host tests: pass · nro: built (checkpoint v0.13.953) · switch: verified on v0.13.953 (restore with MTP on)
## v0.13.952 — PC-side MTP cancel is detected at once (H2, second pass)
v0.13.949 on hardware: after Cancel in Explorer the box still decayed for ~a minute. Cause: Windows stops sending data and issues the Still Image class Cancel Request (0x64) on the control endpoint, which libhaze never read; SendObject waited until Windows sent its next command and swallowed that as file data (the 16-byte «EOT» in scratch/A4.txt). libhaze patch 25: the bulk-out read also waits on the interface setup event; a Cancel Request during an object transfer retires the read, drops the partial file and ends without a response; Get_Device_Status is answered OK. The installer no longer restarts MTP after a source interruption (that restart killed the copy Windows started next; ShouldRestartMtp/ScheduleMtpRestart removed). Control-transfer servicing is written without hardware access: if it is wrong the cancel is still detected and Windows falls back to its own timeout. host tests: pass · nro: built (checkpoint v0.13.953) · switch: verified on v0.13.953 (A4, A1, A8, cancel on PC then a new copy)
## v0.13.951 — uk: «Параметри» for every Options label
uk.json: the 24 values that read «Опції …» now read «Параметри …», the same word as the + panel title (v0.13.950). host tests: i18n contract pass · nro: not built · switch: pending
## v0.13.950 — uk translation fixes; translator context notes
uk.json: Target «Ціль» (was «Макет»), Legacy «Застарілі», HB Menu kept as is, Options «Параметри» (was the same word as Settings), Install «Встановити» (verb), Enable sysMMC/emuMMC as toggle labels, «Налаштування Kefir», «чити», «папка» instead of «тека». tools/i18n-translate/context.json gives translate.py notes for ambiguous keys (`--only-context --force` re-translates them). host tests: pass (--quick + translator tests) · nro: not built · switch: pending (look at the strings in the UI)
## v0.13.949 — serialize web server stop/start (3.7f)
web.cpp: StartShareServer (main thread) could run while WebShareStop (the server's ProgressBox worker) was still joining workers — both wrote g_share_threads/count/port. Start and stop now take one lifecycle mutex; `g_share_port` and `g_share_offline` are atomics. Closes plan 3.7 (a–f). host tests: pass (--quick) · nro: built (checkpoint v0.13.949) · switch: pending (C4; stop the web server and start it again at once)
## v0.13.948 — atomic install-thread flag (3.7e)
install_stream_menu_base.cpp: `s_install_thread_created` is written by the transport thread that starts the background install worker and read on teardown from another thread; it is now std::atomic<bool>. host tests: pass (--quick) · nro: built (checkpoint v0.13.949) · switch: pending (A1, A6)
## v0.13.947 — no join on a thread that never started (3.7d)
ProgressBox, the download queue/workers and the threaded transfer core checked threadStart only for logging (or returned early) and then called threadWaitForExit on a thread that never ran — a hang on the error path. Each now records whether the thread started and joins only then; ProgressBox reports the failure through its done callback and closes, the transfer core clears the running flag of the missing thread and returns the start error through its normal teardown. host tests: pass (--quick) · nro: built (checkpoint v0.13.949) · switch: pending (smoke: any transfer, a download, app exit)
## v0.13.946 — bounded path append in recursive directory creation (3.7c)
fs.cpp CreateDirectoryRecursively appended each component with `strncat(path, dir, dir.size())` (bounded by the source, not the destination); it now uses FsPath::operator+=(string_view), which clamps to FS_MAX_PATH-1 and logs a truncation. host tests: pass (--quick) · nro: built (checkpoint v0.13.949) · switch: pending (smoke: create nested folders)
## v0.13.945 — bounded fallback NRO name (3.7b)
nro.cpp: the name of an NRO without a valid NACP was copied with `strncpy(..., len - 4)` — no destination bound and an underflow for names shorter than 4 chars; now clamped to sizeof(name)-1 and `len >= 4` is checked. host tests: pass (--quick) · nro: built (checkpoint v0.13.945) · switch: pending (smoke: homebrew list)
## v0.13.944 — bounded FsPath copies (3.7a)
FsPath::From(std::string/string_view) copied without a bound or terminator and operator+=(string/string_view) appended the whole source; both now clamp to FS_MAX_PATH-1, terminate and log a truncation, and operator+=(char) no longer writes past a full buffer. Not compilable on host (libnx). host tests: pass (--quick) · nro: built (checkpoint v0.13.945) · switch: pending (smoke: file browser, long paths)
## v0.13.943 — log MTP object creation to diagnose the folder drop (H3, diagnostics only)
No console log of a folder drop exists, and the code path reads correct (SendObjectPropList -> Association -> FsProxy::CreateDirectory), so no behaviour is changed. libhaze patch 24 logs every SendObjectPropList (storage, parent, format, name) and FsProxy::CreateDirectory logs its result: the next folder drop shows whether the host never asks, the parent lookup fails, or the directory create fails. H3 stays open. host tests: pass · nro: built (checkpoint v0.13.945) · switch: pending (A2 with a folder, then send log.txt)
## v0.13.942 — Backups tab shows source sections for games; DBI saves folder from dbi.config (H7)
Sections by origin existed only for loose (system) backups: game tiles were put in one unlabeled section, so with game backups nothing was visible. ComputeGridSections now labels game sections too (Kefir Hub / DBI / JKSV / Checkpoint / Other); a game with several sources sits under its highest-precedence one. DBI root = `SavesFolder` from /switch/DBI/dbi.config (path::SdFolderFromConfigValue, host-tested), fallback /switch/DBI/saves; JKSV and Checkpoint roots unchanged. host tests: pass · nro: built (checkpoint v0.13.945) · switch: pending (B3)
## v0.13.941 — remove MTP device-root routing (H8)
User decision: delete it. libhaze patches 5 and 6a no longer route uploads addressed to the device root (packages -> Install, the rest -> microSD, v0.13.913); SendObjectInfo/SendObjectPropList resolve the storage root only, and trees patched with the routed shape are upgraded in place. Wiki line about copying to the «Nintendo Switch device» removed. The Install storage and copying into microSD are unchanged. host tests: pass · nro: built (checkpoint v0.13.945) · switch: pending (A1, A2 file copy)
## v0.13.940 — save scan logs an unreadable space once (H10)
`fsOpenSaveDataInfoReader` for space 100 (ProperSystem) fails on every scan with 2002-6001; the value only looked like it grew by 0x00400000 per call because fs sets the reserved upper bits of the Result — the low 22 bits are constant and nothing is left open (a failed open returns no reader). The line is now logged once per run per space with `R_VALUE`. `account uid is not found: 0x0` is the default-user lookup on a console with two users (no preselected user), unrelated to H5/H6. host tests: pass · nro: built (checkpoint v0.13.940) · switch: pending (log check only)
## v0.13.939 — batch restore asks once per save slot; same-named accounts are distinguishable (H6)
B5: a game backed up by two tools (e.g. Kefir Hub + DBI) for one account is two backup groups, so «Restore» asked for the user twice and the second answer hit «Duplicate restore target slot»; RestoreBackupGroups and RestoreAllForGame now keep only the newest group per slot (BackupGroupKey). The two «nin10do» rows are two real accounts (different uids, same nickname): the user pickers append the last 4 uid hex digits when nicknames collide. The «(Minecraft)» title was the batch's current item, not a stale one. New pure header save_batch_util.hpp + tests/test_save_batch_util.cpp. host tests: pass · nro: built (checkpoint v0.13.940) · switch: pending (B5)
## v0.13.938 — restore from a live save entry no longer fails revalidation (H5)
Exact failing comparison: RestoreSavesPicked/RestoreSaves required `check_info.backup_source == group.backup_source`, but a group built from a live save (MakeBackupGroupFromLiveEntry) spans all sources and kept the default `Other`, so every Kefir Hub/DBI/JKSV archive was reported as «changed or no longer available» (since v0.13.882). Revalidation now checks identity (BackupGroupKey) only and logs a failure; the live group is labelled with its newest archive's source. Target label: rescanned action entries keep the list name, and the "Corrupted" NACP placeholder is never shown (falls back to Unknown). host tests: pass · nro: built (checkpoint v0.13.940) · switch: pending (B4, B2)
## v0.13.937 — empty saves are not written as invisible backups (H4)
The /dumps/12Switch archive (892 bytes, Device save) holds only DBI metadata: an empty save still produced a ZIP because the root collection always exists, and the Backups tab drops archives without payload (restore refuses them too). BackupSaveInternal now skips a save with no files or folders, and the toast says "No save data found for this title" when nothing was written. Device backups are not filtered and `show_backups` only gates the mixed view. host tests: pass · nro: built (checkpoint v0.13.940) · switch: pending (B1 → B2)
## v0.13.936 — PC-side MTP cancel closes the box and drops the partial file (H2)
scratch/A4.txt: Windows ends the data phase with a short packet, so libhaze saw a normal EOT, kept a truncated file (116 MB of 443 MB) and reported success; the ProgressBox then waited out its 1.5 s idle window. SendObject now treats EOT before the declared size as a host cancel: WriteEnd is reported aborted (box closes at once), the partial file is deleted, the response is IncompleteTransfer (libhaze patch 23 + ops_so_body_new_tail). host tests: pass · nro: built (checkpoint v0.13.936) · switch: v0.13.949 FAIL on A4 (box still decays ~1 min; fixed again in v0.13.952)
## v0.13.935 — MTP survives a Switch-side cancel (H1)
libhaze patch 21–22: SendObject cleared the cancel flag in its scope exit, so the main loop never saw a local cancel, left the thread with usb:ds closed and app_usb handed the port to host mode (the v0.13.922 recovery was unreachable). Now every broken transport re-enumerates in device mode (log: `[USB] MTP re-enumerated in device mode after a local abort`); Exit during recovery skips the re-init; `0x828C` (status of the URB we cancel ourselves) is no longer reported as a failed cancel. Keeping the PTP session open without re-enumeration is not done: the host is mid data phase and libhaze has no STALL/Get_Device_Status path; drain-to-EOT (v0.13.918) breaks the ≤2 s goal on large files. host tests: pass · nro: built (checkpoint v0.13.936) · switch: verified on v0.13.949 (A3, A5, A6, A11; A7 covered by A3)
## v0.13.934 — build checkpoint (ReleaseWithInstall)
Verified clean build for v0.13.929-933 (safe string copies, thread lifecycle parity, test cleanup); [100%] Built target sphaira_nro in WSL. host tests: pass · nro: built · switch: pending

## v0.13.933 — thread lifecycle parity
Audit of all 19 threadCreate sites (+ utils::CreateThread users): create → threadWaitForExit → threadClose on normal, error and Exit paths. Fixed 4 error-path defects: ftpsrv Init and utils::CreateThread leaked the created thread when svcSetThreadCoreMask failed; title_info Init leaked it when threadStart failed; nxlinkExit joined/closed even when not running (stale handle after a failed re-init). Not compiled on host (needs libnx). host tests: pass (--quick) · nro: not built · switch: pending (FTP/NX-Link toggle, title icons)
| thread (site) | create | wait + close | result |
|---|---|---|---|
| download queue + workers (`download.cpp` 28, 86) | `Init` | `Exit` → `ThreadEntry::Close` | ok; start/core-mask failure → Close waits on an unstarted thread (noted, not changed) |
| forwarder check (`forwarder_auto_install.cpp` 339) | `StartCheck` | `StopCheck` (app exit) | ok |
| FTP (`ftpsrv_helper.cpp` 277) | `Init` | `Exit` | fixed: core-mask failure path |
| log flush (`log.cpp` 98) | `ensure_thread_started` | `stop_thread` (log_file_exit / log_nxlink_exit) | ok |
| NTP (`ntp.cpp` 411) | `Start` | `Stop` | ok |
| NX-Link (`nxlink.cpp` 511) | `nxlinkInitialize` | `nxlinkExit` | fixed: no join/close unless running |
| transfer read/write (`threaded_file_transfer_core.cpp` 411, 415) | `TransferInternal` | ON_SCOPE_EXIT | ok; t_write start failure → waits on unstarted thread (noted) |
| title info (`title_info.cpp` 393) | `Init` (ref-counted) | `Exit` | fixed: threadStart failure path |
| install session (`dbi_menu.cpp` 93, 123) | `Menu::Menu` | `~Menu` (m_thread_created) | ok |
| FS metadata (`filebrowser_view.cpp` 81) | `FsView::FsView` | `~FsView` | ok |
| stream installer (`install_stream_menu_base.cpp` 266) | `OnInstallStart` | `JoinInstallThread` (next start, TeardownWorker) | ok |
| ProgressBox (`progress_box.cpp` 53) | ctor | dtor | ok; create/start failure → dtor waits on unstarted thread, box never completes (noted) |
| yati read/decompress/write (`yati.cpp` 129-137) | `InstallNcaInternal` | ON_SCOPE_EXIT after each start | ok |
| `utils::CreateThread` (`utils/thread.hpp` 12): web workers, mDNS, upload writer, curl push/pull, Async | callers | `WebShareStop`, `StopMdnsResponder`, `finish_writer`, `~PushPullThreadData`, `~Async` | fixed: core-mask failure path |
| MTP responder | libhaze (`haze::Initialize`) | `haze::Exit` | not a sphaira threadCreate |
## v0.13.932 — bounded string copies
45 strcpy/strcat/sprintf sites: 14 literal-into-large-buffer tagged `// literal, bounded`; 30 replaced (snprintf with sizeof(dst) / NAME_MAX+1 for devoptab dirnext; FsPath From/+= now truncate at FS_MAX_PATH via memmove/strncat; fs.cpp trailing "/" via bounded strncat); 1 dead commented strcat removed. Not compiled on host (needs libnx; host g++ 11 lacks if consteval) — FsPath/hasher/tik-path logic checked in a scratch copy only. host tests: pass (--quick) · nro: not built · switch: pending
## v0.13.931 — atomic mDNS address
web_mdns.cpp: `g_mdns_ip` -> std::atomic<u32> (set by StartMdnsResponder from the main thread or the web ProgressBox worker, read by the mDNS thread). Plan 3.1 closed: the task grep has 0 unannotated non-atomic globals. Not compiled on host (needs libnx). host tests: pass (--quick) · nro: not built · switch: pending
## v0.13.930 — atomic web share counters
web.cpp: `g_share_ip`, `g_share_resume_gen`, `g_share_thread_count` -> std::atomic (written by StartShareServer on the main thread, read/written by the server ProgressBox worker in TickShareNetwork/WebShareStop). Not compiled on host (needs libnx). host tests: pass (--quick) · nro: not built · switch: pending
## v0.13.929 — annotate remaining single-thread and mutex-guarded globals
Comment-only: nxlink `g_is_running` (g_mutex), i18n `g_languages_scanned` (main thread, startup), auto_update `g_notify_shown` (g_job_mutex), title_info `g_ref_count` (g_mutex), filebrowser `g_smb_ref_count` (main thread), remote_input `g_*` (g_mutex), steamgriddb `g_api_key_cache_loaded` (g_api_key_mutex), wifi `g_connect_request_active` (main thread); per-line tags on haze `g_mtp_*` (g_mtp_ui_mutex). Every use checked. host tests: pass (--quick) · nro: not built · switch: pending
## v0.13.928 — build checkpoint (ReleaseWithInstall)
Verified clean build for v0.13.923-927 global-lock annotations; [100%] Built target sphaira_nro in WSL. host tests: pass · nro: built · switch: pending
## v0.13.927 — annotate FTP running flag
ftpsrv_helper.cpp: `g_is_running` is only touched under `g_mutex`; comment added, no code change. host tests: pass · nro: not built · switch: pending
## v0.13.926 — annotate log globals
log.cpp: `g_file_open`, `g_buffer_len`, `g_thread_running`, `g_thread_stop` are only touched under `mutex` (checked at every use, incl. the flush thread); comments added, no code change. host tests: pass · nro: not built · switch: pending
## v0.13.925 — annotate MTP shared state
haze: `g_is_running` is only touched under `g_mutex` and the `g_mtp_*` state only under `g_mtp_ui_mutex` (checked at every use); comments added, no code change. Audit F3's g_is_running race claim does not hold. host tests: pass · nro: not built · switch: pending
## v0.13.924 — atomic account-daemon flag
account_link: `g_daemons_terminated` -> std::atomic<bool> (written on ProgressBox workers, consumed on the main thread); `g_launch_link_prompted` annotated main-thread only. host tests: pass · nro: not built · switch: pending
## v0.13.923 — atomic network cache flags
net.cpp: `g_cache_value`/`g_cache_valid` -> std::atomic<bool> (TryConnect workers clear them while the UI reads); `g_request_open`, `g_cache_ts` annotated. host tests: pass · nro: not built · switch: pending
## v0.13.922 — keep MTP active during USB recovery
Recovery flag set before local cancel; no haze::Exit during controlled USB detach; MTP restarts if enabled but stopped. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.921 — fix libhaze cancel patch compilation and verify build
Fixed duplicate R_TRY_CATCH from patch_libhaze_cancel.cmake in ptp_responder.cpp; patch idempotent. host tests: py contracts pass · nro: built · switch: pending
## v0.13.920 — abort cancelled MTP transfer promptly
Local MTP install cancel stops reading the file without draining to EOT; libhaze re-inits broken transport. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.919 — select language from bundled translations
Language list from bundled JSON `__language_name`; language stored as text code in config.ini, numeric values migrated. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.918 — drain MTP transfers after install cancellation
After cancel libhaze drains the transfer, then sends TransactionCanceled; libhaze patches split cancel/cleanup/usb. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.917 — avoid MTP restart after install cancellation
User-confirmed cancel ends the PTP transaction; MTP stays active for the next transfer. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.916 — fix compilation errors and verify build
Dropped `<haze/results.hpp>` from haze proxies (R_* macro clash); added `haze::ResultCancelled()`. host tests: py contracts pass · nro: built · switch: pending
## v0.13.915 — add first-run language choice and 26 localizations
First-run language picker, 26 locales, ru.json removed; i18n completeness contract. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.914 — fix MTP install cancellation and shutdown
Cancel-install dialog takes input over active session; exit joins worker before stopping MTP. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.913 — route MTP device root uploads
MTP writes to device root: packages go to Install proxy, other files to microSD. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.912 — fix compilation errors and verify build
Fixed libhaze `operator==` for ams::Result and `transfer_success` scope; patch dedup on reconfigure. host tests: py contracts pass · nro: built · switch: pending
## v0.13.911 — fix MTP transfer cancellation
B -> Yes cancels the active MTP file to microSD; partial file deleted; URB 0x748C treated as abort. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.910 — default forwarders to 39-bit with optional fourth core
Forwarders default to 39-bit address space and 3 CPU cores; 4 cores optional with warning. host tests: i18n JSON checked · nro: not built · switch: pending
## v0.13.909 — expose current app forwarder in plus menu
"+" menu gets Install Title Mode forwarder above Settings. host tests: not run · nro: not built · switch: pending
## v0.13.908 — fix MTP SD copy routing and minimized progress
MTP copies packages to SD (no root interception); collapsed install bar shows overall progress. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.907 — fix CollectBackups namespace collision and verify build
Fixed `path` shadowing in CollectBackups (save_backup_pub.cpp). host tests: py contracts pass · nro: built · switch: pending
## v0.13.906 — target hbmenu for Kefir Hub forwarders
Forwarder target is /hbmenu.nro when HB Menu replacement is on, else current NRO path. host tests: not run · nro: not built · switch: pending
## v0.13.905 — write save backups to selected folder
Save dumps go to configurable backup_root (default /dumps). host tests: py contracts pass · nro: not built · switch: pending
## v0.13.904 — finish MTP progress banner lifecycle
MTP progress box closes after the last file; timer reset per file. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.903 — fix MTP transfer UI lifecycle and build warnings
MTP banner lifecycle via g_mtp_transfer_active/seq under g_mtp_ui_mutex. host tests: py contracts pass · nro: not recorded · switch: pending
## v0.13.902 — update README and wiki documentation for release
README and docs/wiki synced to release. host tests: n/a (docs) · nro: not recorded · switch: pending
## v0.13.901 — update USB queue during package transfer
Live SPHQ queue polled after a FileRange read. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.900 — fix compilation errors and verify build
Ownfoil compile fixes. host tests: py contracts pass · nro: built · switch: pending
## v0.13.899 — synchronize live USB queue
DBI Backend Qt sends ordered SPHQ list with revision; ReviewQueue applies it. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.898 — recognize empty SPHQ queue
Empty SPHQ reply handled. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.897 — restore initial DBI USB list request
Initial DBI List/SPHQ request after Awoo listen. host tests: not recorded · nro: not built · switch: pending
## v0.13.896 — add Ownfoil client
## v0.13.895 — install packages recursively from folders
## v0.13.894 — group game backups and restore all
## v0.13.893 — return from nested file browser with minus
## v0.13.892 — fix batch restore target call
## v0.13.891 — simplify backup restore menus
## v0.13.890 — fix HB Menu title scroll access
## v0.13.889 — improve backup titles and icon fallback
## v0.13.888 — remove duplicate icons save layout
## v0.13.887 — wrap save backup navigation past section header
## v0.13.886 — restore backup without save slot prompt
## v0.13.885 — remove empty rows between backup sources
## v0.13.884 — align backup dividers and title labels
## v0.13.883 — remove first backup grid gap
## v0.13.882 — group backup sources and restore folder backups
Backups grouped by origin (Kefir Hub, DBI, JKSV, Checkpoint, Other). host tests: not recorded · nro: built · switch: pending
## v0.13.881 — restore saves for uninstalled games
Restore a save without the game installed, using ZIP metadata. host tests: py contracts pass · nro: not built · switch: pending
## v0.13.880 — show DBI save backups
DBI ZIP backups listed (payload_count carried with metadata). host tests: not run · nro: not built · switch: pending
## v0.13.879 — close remaining file-size audit
Remaining 25 files over 600 lines split by responsibility. host tests: pass · nro: built · switch: pending
## v0.13.878 — split installer, menus and contract suites
yati.cpp, menus and tests split. host tests: pass · nro: built · switch: pending
## v0.13.877 — split transfer pipeline
threaded_file_transfer.cpp split. host tests: py contracts pass · nro: built · switch: pending
## v0.13.876 — split App implementation by responsibility
app.cpp split. host tests: py contracts pass · nro: built · switch: pending
## v0.13.875 — split web responsibilities
web.cpp split. host tests: py contracts pass · nro: built · switch: pending
## v0.13.874 — split save operations
save_menu_ops.cpp split. host tests: py contracts pass · nro: built · switch: pending
## v0.13.873 — split save menu responsibilities
save_menu.cpp split. host tests: py contracts pass · nro: built · switch: pending
## v0.13.872 — split save path responsibilities
save_paths.cpp split. host tests: py contracts pass · nro: built · switch: pending
## v0.13.871 — remove dead code and restore clean build
Dead code removed; accumulated compile blockers fixed. host tests: py contracts pass · nro: built · switch: pending
## v0.13.870 — add Game Tools save-slot manager
## v0.13.869 — create and grow save slots safely
## v0.13.868 — admit DBI backups through exact restore route
## v0.13.867 — fix compilation errors and verify build
## v0.13.866 — fail closed on save deletion errors
## v0.13.865 — expose all save types over read-only MTP
## v0.13.864 — make MTP Saves read-only
## v0.13.863 — make backup freshness conservative
## v0.13.862 — distinguish backup rank provenance
## v0.13.861 — retain exact backup library members
## v0.13.860 — check ordinary SD backup publication
## v0.13.859 — reject mismatched save identity before backup export
## v0.13.858 — refuse unsafe RAW save container restore
## v0.13.857 — import selected SD save folders through checked ZIP staging
## v0.13.856 — decode JKSV ZIP metadata through shared admission
## v0.13.855 — commit ZIP restore chunks through closed handles
## v0.13.854 — verify ZIP restores through fresh read-only mount
## v0.13.853 — require verified SD recovery before ZIP save restore
## v0.13.852 — reject obvious save undersize and remove growth guesses
## v0.13.851 — fix shutdown session admission and transport teardown
## v0.13.850 — validate ZIP payload accounting before restore
## v0.13.849 — require explicit existing restore targets
## v0.13.848 — discover exact save slots and use actual space
## v0.13.847 — show MTP saves by game and user
## v0.13.846 — fix host test blockers
## v0.13.845 — share ZIP save restore backend
## v0.13.844 — make ZIP save restore fail closed
## v0.13.843 — fix backup account restore flow
## v0.13.842 — align backup metadata columns
## v0.13.841 — polish save metadata and restore
## v0.13.840 — fix compilation errors and verify build
## v0.13.839 — finish save actions compilation fixes
## v0.13.838 — fix save actions GCC build
## v0.13.837 — enrich save backups and actions
## v0.13.836 — keep web sharing awake and fix cancel dialog
## v0.13.835 — fix transliterated russian strings and uninstalled save titles
## v0.13.834 — clean saves backup actions
## v0.13.833 — improve selection mark contrast
## v0.13.832 — separate save popup from tabs
## v0.13.831 — fix compilation errors and verify build
## v0.13.830 — move selection checks to tile corners
## v0.13.829 — add save category tabs
## v0.13.828 — harden SysNAND forwarder safety
## v0.13.827 — fix Wi-Fi connection reliability
## v0.13.826 — add wi-fi management menu under tools
## v0.13.825 — fix firmware cleanup false failure
## v0.13.824 — informative error dialogs and network gate in updater
## v0.13.823 — localize firmware update and reboot notifications
## v0.13.822 — silence error on user creation cancellation
## v0.13.821 — improve downgrade warning readability
## v0.13.820 — fix downgrade staging and translation layout
## v0.13.819 — simplify translation install UI
## v0.13.818 — separate interface translation languages
## v0.13.817 — restore translation removal contract
## v0.13.816 — remove locked translations offline
## v0.13.815 — fix post-806 regressions
## v0.13.814 — preserve DBI translation files during firmware cleanup
## v0.13.813 — background translation replacement and deferred reboot on removal
## v0.13.812 — remove themes and translations on all firmware updates
## v0.13.811 — remove themes and translations on downgrade and warn about Nintendo folder
## v0.13.810 — automated post-downgrade fix via TegraExplorer and Maintenance Mode warning
## v0.13.809 — fix duplicate HR and separator navigation in DBI menu
## v0.13.808 — pin top DBI items, add separator and alphabetical sorting
## v0.13.807 — move fan curve from Kefir settings to Tools
## v0.13.806 — sort interface translation languages
## v0.13.805 — prefer standard HTTP port
## v0.13.804 — automated firmware-to-translation mapping and FW 22.5.0+ support
## v0.13.803 — fix global list focus draw order
## v0.13.802 — add kefir.local mDNS discovery
## v0.13.801 — avoid TegraScript compound conditions
## v0.13.800 — integrate profiles and playtime restore
## v0.13.799 — add test-build skill and fix compilation errors
## v0.13.798 — restore immediate NTP display with timezone
## v0.13.797 — harden remote NAND backup transfer
## v0.13.796 — receive and restore NAND backups from another console
## v0.13.795 — legend actions parity, direct restore, and console transfer share in Manage Backups context menu
## v0.13.794 — Manage Backups context menu with Select All, Delete and Rename
## v0.13.793 — diagnostic dashboard for dump script and 5s auto-reboot to Hekate
## v0.13.792 — payload swap fallback for legacy Hekate and bidirectional Hekate restore
## v0.13.791 — restore payload.bin in goHekate, early disarm in TE scripts and payload integrity audit
## v0.13.790 — embed TegraExplorer in RomFS, payload version auto-sync, dump script pause and hekate reboot
## v0.13.789 — auto launch TegraExplorer via hekate payload fallback on backup
## v0.13.788 — archive NAND transfer backups
## v0.13.787 — restore exact selected NAND transfer pack
## v0.13.786 — harden remote update check, stream-free version parsing and auto-update install destination
## v0.13.785 — fix svcCallSecureMonitor build error, SetRegion_HTK compatibility and DBI USB status/target sync
## v0.13.784 — accurate EmuNAND detection, header NAND label and SysNAND forwarder safeguard
## v0.13.783 — strict only-if-newer remote update detection via version_compare
## v0.13.782 — fix account link detection via Baas administrator IPC
## v0.13.781 — consistently center folder and file labels in icon layout
## v0.13.780 — diagnostic firmware, target translation tag and release URLs preview in interface translation menu
## v0.13.779 — on-the-fly image viewer rotation via shoulder buttons L and R
## v0.13.778 — move file browser layout setting into view options submenu
## v0.13.777 — dynamic minus button navigation to homebrew screen or app exit
## v0.13.776 — single-prompt concise notification on incomplete TegraExplorer restore
## v0.13.775 — eliminate interior tab overlap from vector folder icon
## v0.13.774 — prompt reboot after setting user profile avatar
## v0.13.773 — fix minimized install touch badge compile error and verify build
## v0.13.772 — direct firmware-matched interface translations and metadata fallback
## v0.13.771 — USB install Minimize / Expand and dedicated origin identification
## v0.13.770 — disable B and map X to Cancel installation for FTP/MTP/HTTP
## v0.13.769 — unify vector folder outline and remove interior tab overlap
## v0.13.768 — fix menu list selection outline draw priority and z-order
## v0.13.767 — transport-specific install success notifications and i18n decoupling
## v0.13.765 — fix MTP install actions and stat row label spacing
## v0.13.764 — fix USB unplug UI teardown
## v0.13.763 — refresh automatic install plan
## v0.13.762 — clarify install storage targets
## v0.13.761 — correct install queue delivery version
## v0.13.760 — add install queue sorting and free space
## v0.13.759 — repair transport install window
## v0.13.758 — serialize background MTP batch installs
## v0.13.757 — unify transport install queue UI
## v0.13.756 — clean TegraExplorer dump progress
## v0.13.755 — stabilize Kefir Hub forwarder title id
## v0.13.754 — allow zero identity BAAS placeholders
## v0.13.753 — persist account link diagnostics
## v0.13.752 — simplify user backup management
## v0.13.751 — link profiles with unique donor pool
## v0.13.750 — show cumulative install storage progress
## v0.13.749 — preserve BAAS payload during account linking
## v0.13.748 — delete linked users; backup all accounts before delete
## v0.13.747 — nand pack date, nicknames, delete only from list
## v0.13.746 — drop TE busy-wait that RESET-crashes dump
## v0.13.745 — nand pack list multi-select delete
## v0.13.744 — dump progress, pack library, no sticky toast
## v0.13.743 — dump_auto deletes one-shot temp files
## v0.13.742 — TE dump RESULT stats green/red
## v0.13.741 — TE dump_auto known-tree clear and reboot
## v0.13.740 — fix TE dump_auto combinepath on nested save files
## v0.13.739 — fix MTP haze split (SUPPORTED_EXT bound, FsSaveProxy members)
## v0.13.738 — fix Games split includes for title_nsp/ncm/save_paths
## v0.13.737 — include account_user.hpp in slim users_menu.cpp
## v0.13.736 — split USB queue, MTP haze, and File Viewer TUs
## v0.13.735 — split Games menu into game/ TUs
## v0.13.734 — split Settings menu into settings/ TUs
## v0.13.733 — USB auto-install balances usable space; live yellow storage bar
## v0.13.732 — split File Browser into filebrowser/ TUs
## v0.13.731 — split Users menu and group account domain
## v0.13.730 — auto TE dump for profiles & play hours; Ultrahand reopen hint
## v0.13.729 — restore profiles & play hours via TE auto
## v0.13.728 — manage user backups and sidebar navigation
## v0.13.727 — add portable account backup archives
## v0.13.726 — fix config folder deletion and descriptions
## v0.13.725 — defer network source connection
## v0.13.724 — browse Console Transfer HTTP sources
## v0.13.723 — simplify Console Transfer addresses
## v0.13.722 — Restore Backup TE apply link (no Horizon 0010 write)
## v0.13.721 — SnapshotOk accepts TE dump; auto-continue restore
## v0.13.720 — Restore Backup one user+NA, proven Replace only, no playtime
## v0.13.719 — Restore Backup Replace when NA unproven; keep ns/friends
## v0.13.718 — raw 0010 Undo snapshot, no unpack
## v0.13.717 — one Nintendo Account per baas, no other-console bootloop
## v0.13.716 — receive user backups over HTTP
## v0.13.715 — simplify user backup sharing
## v0.13.714 — add restore backup sources
## v0.13.713 — share Console Transfer sources over HTTP
## v0.13.712 — add Console Transfer hub placeholder
## v0.13.711 — match same-console restore by pack UID, do not clone
## v0.13.710 — same-console restore asks to replace existing profile
## v0.13.709 — restore onto existing NA; auto-write play hours via TE
## v0.13.708 — rollback path via TE; restore dialog before link
## v0.13.707 — load hekate after dump, do not stay in TegraExplorer
## v0.13.706 — name rollback script Undo_restore_if_wont_boot.te
## v0.13.705 — dump locked 0010 only via /startup.te
## v0.13.704 — mount romfs before reading dump.te
## v0.13.703 — launch TegraExplorer via hekate autoboot fallback
## v0.13.702 — hekate > payloads > tegraexplorer path in UI
## v0.13.701 — say Hekate Payloads TegraExplorer, not RCM
## v0.13.700 — dump locked 0010 via startup.te and TegraExplorer
## v0.13.699 — snapshot 0010 before restore with TE rollback
## v0.13.698 — warn then reboot; skip duplicate Nintendo Account on restore
## v0.13.697 — do not write 00F0 under Horizon; reboot after ACCOUNT stop
## v0.13.696 — honest play-hour backup restore and empty PlayEvent parse
## v0.13.695 — restore user backup with remapped play hours
## v0.13.694 — export account link, overwrite backups, dates and delete
## v0.13.693 — remap baas UID on restore and Icon link dots
## v0.13.692 — put Backup user under its own Options heading
## v0.13.691 — put Backup user and Restore Backup back in Options
## v0.13.690 — fix user backup stack overflow and L/R Backup Restore
## v0.13.689 — fix user backup restore build
## v0.13.688 — complete user backup and restore backup
## v0.13.687 — move Users Icon labels above tiles
## v0.13.686 — clarify account link safety
## v0.13.685 — separate Users Icon captions
## v0.13.684 — clarify account link save safety
## v0.13.683 — improve Users Icon labels
## v0.13.682 — fix false suspended-app gate in applet
## v0.13.681 — fix launch account-link prompt stacking
## v0.13.680 — remove account diagnostics and add Unlink
## v0.13.679 — MainMenu B back and launch account-link warning
## v0.13.678 — link only unlinked account profiles
## v0.13.677 — add manual account diagnostics
## v0.13.676 — probe administrator account linkage
## v0.13.675 — classify official accounts from save tokens
## v0.13.674 — Official vs Fake status and coloured labels
## v0.13.673 — streamline paste replacement confirmation
## v0.13.672 — label DBI translation file
## v0.13.671 — confirm file replacements
## v0.13.670 — romfs official link launch/Users UX
## v0.13.669 — LinkAllFromRomfsDonor live apply with safety filters
## v0.13.668 — LinkKind Fake vs Official status in Users
## v0.13.667 — romfs Kefir donor + LoadRomfsDonorPackage
## v0.13.666 — dump 0010 via copied file lists
## v0.13.665 — dump full account save 0010 /su
## v0.13.664 — add read-only official-link save layout probe
## v0.13.663 — match BaaS export by content
## v0.13.662 — fix NAS export condition precedence
## v0.13.661 — avoid nested NAS prefix loop in export
## v0.13.660 — draw System Tools focus text above border
## v0.13.659 — fix live DBI queue compatibility and metrics
## v0.13.658 — sync live DBI queue additions and metrics
## v0.13.657 — fix TimeStamp update method in dbi_menu & verify WSL build
## v0.13.656 — sync DBI backend queue selection
## v0.13.655 — continue DBI queue after skipped package
## v0.13.654 — improve queue scrolling and screen-off options
## v0.13.653 — keep System Tools focus border on top
## v0.13.652 — extend payload label scan
## v0.13.651 — unified manual firmware file and folder picker
## v0.13.649 — add downgrade warning QR dialog
## v0.13.648 — add manual firmware ZIP install
## v0.13.647 — add safe payload handoff and touch hold
## v0.13.646 — fix NAS filename matching in export script
## v0.13.645 — pair account save iterator fix with TegraExplorer
## v0.13.644 — read account link data from su directory
## v0.13.643 — fix account transfer script diagnostics
## v0.13.642 — auto-select NAND for account transfer
## v0.13.641 — restore account link status semantics
## v0.13.640 — fix compilation and verify NRO build and tests
## v0.13.639 — prepare offline official link transfer
## v0.13.638 — respect system timezone after clock sync
## v0.13.637 — export selected official account link
## v0.13.636 — query Horizon account link status
## v0.13.635 — clarify Nintendo Account link status
## v0.13.634 — use Horizon user creator and select SGDB games
## v0.13.633 — remove embedded user avatar presets
## v0.13.632 — make user backup paths UID-unique
## v0.13.631 — harden readable user backup export
## v0.13.630 — readable user backup export
## v0.13.629 — NAND dump never kills services; TegraExplorer dump.te fallback
## v0.13.628 — vector folder tiles, centered names, SGDB search keyboard
## v0.13.627 — avatar picker on create; delete user without killing account
## v0.13.626 — folder silhouette around Icon-layout previews
## v0.13.625 — image picker A selects; Fit Image only after zoom
## v0.13.624 — fix IsIconLayout compile, ReleaseWithInstall built
## v0.13.623 — never terminate ns when dumping play hours
## v0.13.622 — user UID in all layouts, folder mosaics, avatar crop
## v0.13.621 — backup user does not delete; delete requires hold A
## v0.13.620 — Users list layout, create-before-complete, avatar image picker
## v0.13.619 — fix avatar JPEG compile, ReleaseWithInstall built
## v0.13.618 — encrypt profile and play-hour restore in Hub via FS commit
## v0.13.617 — decrypt profiles and play hours on console, restore via TegraExplorer
## v0.13.616 — Users manager with grid, avatars, backup and delete
## v0.13.615 — mount account save via system_save_data_id
## v0.13.614 — import official Nintendo Account link instead of Linkalho-only stub
## v0.13.613 — Users menu with Linkalho-style offline account link
## v0.13.612 — explain sys-patch and FunControl instead of ErrorBox
## v0.13.611 — draw menu under the web-server overlay again
## v0.13.610 — Module Manager running counter and filter
## v0.13.609 — After reboot Enabled/Disabled uses the same green/grey
## v0.13.608 — Module Manager status dot green on, grey off
## v0.13.607 — drop Overlay memory, keep Sysmodule RAM
## v0.13.606 — Overlay memory bar and retry per-module RAM via debug
## v0.13.605 — Module Manager shows System RAM used and free
## v0.13.604 — drop Task Manager, show per-module RAM
## v0.13.603 — Task Manager lists every process using RAM
## v0.13.602 — Module Manager shows where RAM actually goes
## v0.13.601 — drop Software Network Downloads, match Tools icon set
## v0.13.600 — menu action icons, Games options, Tools tiles
## v0.13.599 — fix crash when nxlink exits with a file viewer open
## v0.13.598 — pass INVALID_HANDLE to svcGetSystemInfo
## v0.13.597 — Module Manager RAM via svcGetSystemInfo
## v0.13.596 — remote editor shows a closed-session overlay
## v0.13.595 — remote editor Save no longer closes the session
## v0.13.594 — Game Tools folder, system-tool stubs, Module Manager in Tools
## v0.13.593 — L3 launches the focused game from the Games list
## v0.13.592 — MTP Games drops Unmerged, localizes folder names
## v0.13.591 — MTP Games puts forwarders in their own folder
## v0.13.590 — replace dynamic_cast with virtuals (-fno-rtti)
## v0.13.589 — Games list uses the same badge pills as icon layouts
## v0.13.588 — keep NAND/SD move UI alive so Cancel works
## v0.13.587 — NAND/SD move shows the NCA being copied
## v0.13.586 — detect USB flash after MTP, open and close that drive
## v0.13.585 — do not hold USB as gadget when plugging a flash drive
## v0.13.584 — blue NAND/SD bars only on storages that hold the game
## v0.13.583 — MTP Games dumps — compatible, separate, or both
## v0.13.582 — USB plug identifies flash vs PC (open browser / auto MTP)
## v0.13.581 — restore only-if-newer auto-update for GitHub release
## v0.13.580 — Ask skip is a full-width row; Minus skips, Plus updates
## v0.13.579 — tap Ready — restart to relaunch Kefir Hub
## v0.13.578 — drop On demand; Ask dialog is Later / Skip this update / Update
## v0.13.577 — Auto-update is a folder in General, not a sidebar category
## v0.13.576 — stop the header N/M counter from jittering
## v0.13.575 — parse ### changelog headings; About update vs refresh notes
## v0.13.574 — Saves settings for filters, default location, WebDAV
## v0.13.573 — Network shows FTP and MTP toggles, then their folders
## v0.13.572 — Auto-update category at the top of Settings
## v0.13.571 — Y toggles boolean lines in the text editor
## v0.13.570 — toggle 0/1 with A; fix swkbd overflow after applet
## v0.13.569 — pass StopToken to silent auto-update ToFileAsync
## v0.13.568 — non-silent update uses the download transfer icon
## v0.13.567 — force auto-update from GitHub latest for mode testing
## v0.13.566 — silent auto-update with header progress and update modes
## v0.13.565 — text-file open menu before viewing; L/R+Up/Down in range legend
## v0.13.564 — stop auto-forwarder from stalling launch and duplicating HOME icons
## v0.13.563 — ask to save unsaved remote editor changes on B
## v0.13.562 — make the remote CodeMirror editor fill the window
## v0.13.561 — Edit on PC / phone from the file browser Options
## v0.13.560 — full-page CodeMirror editor for remote file edit
## v0.13.559 — expand an existing text selection from either edge
## v0.13.558 — stretch the line outline across the whole text selection
## v0.13.557 — file edit and paste reuse the existing remote input page
## v0.13.556 — paste multiline text from PC/phone at the editor cursor
## v0.13.555 — edit text files in the browser on PC or phone
## v0.13.554 — Create Folder in extract picker defaults to the archive name
## v0.13.553 — Enter in Direct Download sends the URL
## v0.13.552 — add Close picker to folder-picker Options
## v0.13.551 — picker Create Folder only, minus returns to extract options
## v0.13.550 — keep zip-extract row lines still, pad selection off the stripes
## v0.13.549 — smaller zip-extract checks, X/Y select, create folder in picker
## v0.13.548 — remove previous Kefir Hub HOME icon when installing a new one
## v0.13.547 — after zip app install, offer launch instead of the folder
## v0.13.546 — full-screen zip extract with tree, checkboxes, named folder
## v0.13.545 — use Manual video capture on forwarders, Auto crashed am
## v0.13.544 — treat OptionBox glyph as part of the caption again
## v0.13.543 — center OptionBox buttons, honest auto-forwarder notices
## v0.13.542 — enable forwarder capture, collapse stacked http(s), friendly URL errors
## v0.13.541 — label single-NRO zip action as install to /switch
## v0.13.540 — wrap OptionBox button labels, keep plus glyph fixed
## v0.13.539 — install a single zip NRO to /switch/stem, drop extract-to-root
## v0.13.538 — hide remote-input Paste on desktop, keep it on phone
## v0.13.537 — GameCard row, drop dead install screens, zip extract defaults
## v0.13.536 — fix nacp_util::GetName in forwarder_auto_install.cpp
## v0.13.535 — optimize auto-forwarder with fast-path check and avoid touching /Games folder
## v0.13.534 — clean legacy HBL forwarders and generate native KefirHub forwarder on the fly
## v0.13.533 — fix auto-forwarder thread lifecycle to guarantee threadClose and bypass in Application mode
## v0.13.532 — ensure 64-bit integer-safe NRO bounds and pre-body read validation
## v0.13.531 — validate contiguous OverrideHeap and check NRO code/BSS bounds
## v0.13.530 — clean NRO launch handoff and eliminate duplicate FS commit
## v0.13.529 — Fix List null controller dereference in Forwarder Editor and improve dual-pane D-Pad navigation
## v0.13.528 — Fix HBL loader NRO segment bounds, BSS zeroing, AppletType detection & full heap restoration
## v0.13.527 — Separate Network Downloads and Custom Link into dedicated bottom section in Software Menu
## v0.13.526 — Move Network Downloads and Custom Link to Software Menu, focusing Updater on Kefir and Firmware
## v0.13.525 — USB 3.0 indicator, graceful download cancellation, universal remote input (QR/Web) & direct NRO d...
## v0.13.519 — AppStore EntryMenu layout anti-overlap & instant launch state transition
## v0.13.518 — AppStore installed version display, RetroArch LibRetro Nightly 7z extractor & clean network teardown
## v0.13.516 — AppStore EntryMenu launch confirmation guard
## v0.13.515 — UPA-13 confirmed ROM database compatibility aliases
## v0.13.514 — UPA-11 GameCard theme roles and safe storage ratio
## v0.13.513 — UPA-10B localized UTF-8 MTP display names
## v0.13.512 — UPA-10A usable-title core and ASCII-safe NSP export naming
## v0.13.511 — UPA-09 forwarder editor touch/controller focus matrix
## v0.13.510 — UPA-08A discovery gate and UPA-08B raw FTP mutation adapter
## v0.13.509 — UPA-07B MTP delete/rename/directory operations mutation coverage
## v0.13.508 — UPA-07A MTP upload/final-close shared mutation policy integration
## v0.13.507 — UPA-06 shared homebrew mutation policy and complete Web success coverage
## v0.13.506 — UPA-05 playtime worker UI-thread isolation and race elimination
## v0.13.505 — UPA-04A MTP zero-byte upload support and patch shape verification
## v0.13.504 — UPA-03 centralized GitHub and direct URL validation
## v0.13.503 — UPA-02B GHDL ZIP type detection and safe non-ZIP destination
## v0.13.502 — UPA-02A GHDL operation identity, cancel and temp isolation
## v0.13.501 — UPA-01 GitHub downloader callback ownership and selection safety
## v0.13.500 — guard NRO heap after return
## v0.13.499 — auto-update and tools UI
## v0.13.496 — auto-update and tools UI
## v0.13.495 — pixel-balanced split & full-width justified 2-row footer layout
## v0.13.491 — fix flush thread stack overflow
## v0.13.490 — fix cstring include in static logger
## v0.13.489 — zero-heap static logging buffer and image load ordering
## v0.13.488 — increase sysmodule boot timeouts for slow SD cards
## v0.13.487 — stabilize microSD FS sync, background logger and NanoVG image decoding
## v0.13.469 — unify pending UI and updater work
## v0.13.468 — stabilize cURL shutdown
## v0.13.467 — version HTTP user agent
## v0.13.466 — stabilize menu header subheadings
## v0.13.465 — add multi-line text editing
## v0.13.464 — fix Homebrew search path build
## v0.13.463 — add local forwarder icon crop editor
## v0.13.460 — refine text editor controls
## v0.13.458 — add Homebrew settings
## v0.13.457 — decouple text viewer read-only viewport scrolling
## v0.13.456 — add streamed text viewer pager
## v0.13.454 — add localized NSP install diagnostic messages
## v0.13.453 — harden PFS0 NSP parser
## v0.13.452 — restore NRO loader affinity
## v0.13.451 — add custom NRO search paths
## v0.13.450 — harden NRO icon normalization
## v0.13.449 — add read-only NFS source
## v0.13.448 — limit NTP notifications
## v0.13.447 — harden ZIP extraction paths
## v0.13.446 — enable HOS clock auto correction
## v0.13.445 — persist NTP time via set:sys
## v0.13.444 — trace NTP synchronization on screen
## v0.13.443 — write NTP time via system-user service
## v0.13.442 — prevent file browser association crash
## v0.13.440 — add install queue package skip and queue cancel controls
## v0.13.439 — fix immediate NTP time synchronization
## v0.13.438 — add USB 3.0 Kefir toggle
## v0.13.437 — finalize text editor delivery
## v0.13.433 — Add TICO core launchers and forwarders
## v0.13.432 — Improve ROM forwarder titles and validation
## v0.13.431 — Fix missing includes in file_viewer and format specifier
## v0.13.430 — Interactive screensaver controls via analog sticks
## v0.13.429 — Document delivery and audit
## v0.13.413 — Rebind the web server after a sleep, close it if the address moved
## v0.13.412 — Plan where every queued title lands before installing any of it
## v0.13.404 — End the header gap before NAND, not before SD
## v0.13.403 — The header gap is a slot, sized by what the title leaves
## v0.13.402 — Time the shutdown too, and account for frames
## v0.13.401 — Sub heading moves to the header, marked rows get a background, boot timings
## v0.13.400 — Measure the footer hint row when it changes, not every frame
## v0.13.399 — Fling scrolling, wrap past the Updater's captions, select-and-advance
## v0.13.398 — Wrap every list, unmerge the footer, mark list rows like the file browser
## v0.13.397 — Game details page, DBI-style list rows, nxlink that stops on a dead socket
## v0.13.386 — Drop the unused half of the curl Api, fold i18n's three lookups
## v0.13.385 — One case-insensitive path compare instead of five
## v0.13.384 — One copy of the firmware version logic, with tests
## v0.13.383 — Delete dead code the compiler could never warn about
## v0.13.382 — Mount every selected folder, not just one
## v0.13.381 — A ".." row, and Mount acts on what the cursor is pointing at
## v0.13.380 — Mount the highlighted folder, not the folder you are standing in
## v0.13.379 — Root means the same thing in the browser and over HTTP
## v0.13.378 — Survive a failed reconnect; reset the recovery guard per session
## v0.13.377 — Retry a failed post even when the endpoint reports healthy
## v0.13.376 — Retry a stalled post in place; open endpoints like libusbhsfs does
## v0.13.375 — Align USB posts to the real max packet size, not a hardcoded 512
## v0.13.374 — Never hold an MTP data phase open across a reader stall
## v0.13.373 — Never cancel an MTP transaction; size the request to the reader
## v0.13.372 — Stop RemoveDevice from nulling the sd card's devoptab slot
## v0.13.371 — Fix yati shutdown deadlock and settle MTP cancels properly
## v0.13.370 — Clear USB endpoint halts instead of tearing the MTP link down
## v0.13.369 — Stream MTP file reads in one long transaction
## v0.13.368 — Survive MTP session drops mid-install, halve read transactions
## v0.13.367 — MTP host self-heal, devoptab NULL-hole crash, honest listing errors
## v0.13.366 — One mount, shared by FTP, HTTP and MTP
## v0.13.365 — Close remaining MTP host races and read-path gaps
## v0.13.364 — Rewrite MTP host transport, protocol and session handling
## v0.13.363 — Fix folder mounting over FTP and HTTP
## v0.13.362 — Fix USB transfer handling - eventWait check, retry with delay, memcpy UB fix, re-enable pre-fetch
## v0.13.361 — Strict MTP interface filter (only ifClass 0x06), revert pre-fetch to prevent USB system crash
## v0.13.360 — Fix MTP mount path (keep trailing slash) + pre-fetch root entries during scan
## v0.13.359 — Store dir path in Dir struct and use full device-qualified paths for stat() fallback on DT_UNKNOWN
## v0.13.358 — Add stat fallback for DT_UNKNOWN devoptab entries in fs.cpp
## v0.13.357 — Fix USB DMA read buffer post size to prevent endpoint packet babble
## v0.13.356 — Strip device prefix in ResolvePathToHandle to fix empty MTP directory listing
## v0.13.355 — Fix MTP Host empty directory listing and active session disconnect probe
## v0.13.291 — Show confirmation prompt when cancelling MTP installations (via B or Stop).
## v0.13.290 — Optimize Stream buffering for MTP installs to prevent speed drop and USB timeout.
## v0.13.288 — feat: close sidebar with START button
## v0.13.287 — fix: resolve MTP stall by returning short stream reads early
## v0.13.286 — fix: resolve Yati member compilation error in InstallNcaInternal
## v0.13.285 — fix: replace scary error dialog with friendly notification on install cancel
## v0.13.284 — fix: resolve deadlock on cancel, add verbose condvar logging to installer
## v0.13.283 — fix: replace if with while for condvarWait to fix 3% install hang
## v0.13.282 — fix: MTP install hangs on EOF, block input while expanded, Stop button, dynamic badge
## v0.13.281 — fix: robust handling of EOF and short reads during MTP install
## v0.13.253 — feat: R/W speed graph, install-hang fixes, ReleaseWithInstall builds
## v0.13.252 — fix: send auth across redirects, wrap-around browsing, cursor-first metadata
## v0.13.251 — fix: WebDAV Digest auth, friendly network errors, persistent source badges
## v0.13.250 — fix: robust WebDAV/HTTP listing and root-level source management
## v0.13.249 — fix: validate remote sources and WebDAV sync
## v0.13.248 — fix: verify install no-sleep guard
## v0.13.247 — fix: clarify game badges and storage totals
## v0.13.246 — fix: scroll long HB menu card titles
## v0.13.245 — fix: align game badges and detail controls
## v0.13.244 — fix: mark and filter unavailable game records
## v0.13.243 — fix: crashes when browsing HTTP/WebDAV sources
## v0.13.242 — feat: stack game content badges vertically
## v0.13.241 — feat: allow changing network source protocol
## v0.13.240 — feat: refine games selection and details UX
## v0.13.239 — feat: rebuild games UI around DBI details
## v0.13.238 — feat: harden game details and applet mode
## v0.13.237 — feat: implement WebDAV, FTP, HTTP browsing, System Root and status badges
## v0.13.236 — feat: handle location name collisions and show protocol type in source lists
## v0.13.235 — feat: accept any HTTP response code from 200 to 599 as successful connection test
## v0.13.234 — feat: simplify HTTP connection testing using HEAD request without PROPFIND
## v0.13.233 — feat: preserve focus index and scroll offset on SettingsMenu and SourceEditMenu focus restore
## v0.13.232 — feat: show all configured network locations in file browser mount picker and restrict non-smb bro...
## v0.13.231 — feat: implement sidebar context menu, connection testing, and auto url copying for network sources
## v0.13.230 — feat: fix translation removal target lock, filter empty translations, and add auto language switc...
## v0.13.225 — feat: wrapping submenus, translation package updates, language/region filtering
## v0.13.223 — fix: resolve Use-After-Free crash on add network source by replacing PopToMenu with Pop
## v0.13.222 — feat: implement single source of truth for saves sync and support FTP and local locations
## v0.13.221 — feat: integrate WebDAV saves config as a shared source and fix swkbd crash
## v0.13.220 — feat: WebDAV, FTP, HTTP storage sources, settings management, and battery layout fix
## v0.13.219 — Harden SMB network sources
## v0.13.217 — Integrate localized sysmodule catalog
## v0.13.216 — Correct and validate sysmodule catalog
## v0.13.215 — Complete sysmodule catalog with newly verified modules and overrides
## v0.13.213 — feat(modules/settings): UX improvements to Module Manager and Settings touch navigation
## v0.13.212 — Fix install-queue UI bugs (id 57-59) in PC Install (USB)
## v0.13.210 — DBI Backend protocol extension - file sizes in LIST response
## v0.13.209 — MTP copy progress popup, WebDAV settings folder, File Browser Sources picker
## v0.13.208 — MTP Saves drive (S6 / id 37) - read-only decrypted game saves
## v0.13.207 — Review fix for S5 - revert MTP toggle when haze::Init() fails
## v0.13.206 — MTP storage options
## v0.13.205 — Cheats i18n, ProgressBox overflow, selection outline clipping, zip name sanitize
## v0.13.204 — Review follow-ups for S1/S4 - stdio auto-sync upload and cancel result code
## v0.13.203 — Shared /dumps constant and honest Location/Sync tooltips
## v0.13.202 — Sync resilience - continue past failed transfers, summarise at end
## v0.13.201 — Fix auto-sync after Backup ignoring the selected backup location
## v0.13.200 — Fix DeletePath/MovePath directory regression from Step 14.4
## v0.13.193 — Fix web.cpp duplication and restore LF line endings
## v0.13.192 — Decompose web.cpp and extract web_http and web_screenshots
## v0.13.191 — Mark Phase 11 complete, document comment-restoration fixes for Phases 10-11
## v0.13.190 — Decompose cheat game select menu and isolate CheatDownloadMenu
## v0.13.181 — docs(walkthrough): add missing entries for (Step 6.2) and move to top
## v0.13.180 — docs(walkthrough): add missing entries for (Step 6.2) and move to top
## v0.13.146 — Complete MTP, module manager, and WebDAV updates
## v0.13.133 — Allow concurrent web server clients and show install progress from any device
## v0.13.131 — Fix case-sensitive NCA/tik/cert lookup causing install failures (YatiNcaNotFound)
## v0.13.130 — Use NanoVG vector arrow for submenu indicator, remove arrow from PC Install (USB)
## v0.13.129 — Fix compilation error due to extra closing brace in filebrowser.cpp
## v0.13.128 — Reorder context menu options and add submenu arrows
## v0.13.127 — Integrate WebDAV auto-sync, update battery charging indicators, and cleanups
## v0.13.126 — Fix Themezer exit crash, hide ZL/ZR from legend, and add Down/Right auto-navigation
## v0.13.125 — Fix early namespace closure compile error in filebrowser.cpp
## v0.13.124 — Reorganize file options menu to Windows-like layout and translate descriptions
## v0.13.123 — Update Themezer page navigation, layout, and Ukrainian translations
## v0.13.122 — Add Connection Options sidebar to Tools menu for Plus button
## v0.13.121 — Support deleting Favorite themes via R3 in Themes menu
## v0.13.120 — Merge ZL/ZR legend for theme pages and fix Screenshot translation
## v0.13.119 — Reorganize Software -> DBI menu and move PC Install (USB) to it
## v0.13.118 — Fix sorting tooltips and Show Hidden translations in Homebrew menu
## v0.13.115 — Fix status bar overlapping and vertically align NAND/SD labels
## v0.13.114 — Implement saves synchronization with remote WebDAV and auto-sync after backup
## v0.13.113 — Add SMB network storage mount support and play via NXMP
## v0.13.112 — Implement Phase 8.1 - Play with NXMP from File Browser
## v0.13.111 — Fix thread safety and cleanup in USB and DBI menus
## v0.13.110 — Add support for DBI Backend USB protocol
## v0.13.109 — Fix install_location migration bug for fresh users
## v0.13.108 — Set default install location to Auto and support all 5 location priority types in Settings UI
## v0.13.107 — Implement Target layout and Tags filters in Themezer client
## v0.13.106 — Fix thread safety in BackgroundInstaller, optimize status bar storage polling, and resolve audit...
## v0.13.105 — Support background MTP game installation from any interface screen
## v0.13.104 — Support for custom install location priority and free space reserve threshold
## v0.13.103 — Support for NACP v2 format introduced in FW 20.0+
## v0.13.102 — Reorganize status bar UI with dual NAND/SD storage capacity bars and static charging icon
## v0.13.101 — Add List layout to Saves, move Layout to Save Options top level, fix selection checkmark on icon
## v0.13.100 — Fix sidebar option label scrolling - scroll label text instead of value
## v0.13.99 — Localize all hardcoded strings in settings_menu, add Save/Fan/Kefir translations to i18n
## v0.13.98 — Ignore 0x1002 error when deleting translations, localize Translate Interface title
## v0.13.95 — Auto-crop and upscale icon symbols, use exact background color from example
## v0.13.94 — Sliced Tools icons with transparency, render dark icon background in C++ code
## v0.13.93 — Slice and apply new Tools icons, improve HoldConfirmBox dynamic fonts and line spacing, translate...
## v0.13.91 — Merge App Store and Software menus under Software, update uk.json translations and always render...
## v0.13.89 — Center Install button in changelog, translate all changelog text, refactor fast scroll through Li...
## v0.13.88 — Move Install button to center to prevent overlap with Cancel, translate all changelog labels, fix...
## v0.13.87 — Show changelog preamble only when target version description is not found in the file
## v0.13.86 — Require full scrolling of Kefir changelog to focus and activate Install button, and fix version d...
## v0.13.85 — ZL/ZR fast scrolling (except settings), and Left/Right page-middle navigation in List View
## v0.13.84 — Always show Kefir changelog, skip auto-skip logic, and handle download cancellation without showi...
## v0.13.83 — Fix double keydown events using stopImmediatePropagation, move AppendConfirmModal out of header,...
## v0.13.82 — Fix confirmation double execution, deduplicate confirm modals, and resolve title service lifecycle
## v0.13.80 — Fix infinite recursion on START button press in MenuBase
## v0.13.76 — Fix file item focusing scroll-margin-top, add Backspace parent folder navigation, and implement i...
## v0.13.74 — Fix compilation error in PopupList B1, remove dead SanitizeRelativePath B2
## v0.13.73 — Fix resource leaks A2, remove dead ShareMode A3, optimize title initialization A4
## v0.13.72 — Context menu for Web Server & Screenshots in Tools, change route to /album, fix upload queue esca...
## v0.13.71 — Fix compilation errors: restore namespace structure and use explicit type in progress box lambda
## v0.13.70 — Fix review comments: deduplicate progress box, case-insensitive screenshots, document P2-7, facto...
## v0.13.69 — Clean up code and expand HTTP read limit to 16 KB
## v0.13.68 — Optimize web server memory allocation using constexpr string_view
## v0.13.67 — Fix active download cancellation and cleanup dead code
## v0.13.66 — Implement Screenshot Gallery and integrate into Tools menu
## v0.13.65 — Remove obsolete Share Images and image/gallery page builders dead code
## v0.13.64 — Extract NAND/SD target heuristic into ChooseInstallTarget helper
## v0.13.63 — Add deletion logging in HandleDelete
## v0.13.62 — Convert ScanDirectoryRecursive to DFS and increase server thread stack to 128KB
## v0.13.61 — Make ProgressBox pointer and mute flag atomic to eliminate data races
## v0.13.60 — Add socket stream timeouts and cancellation checks
## v0.13.59 — Fix image share and gallery routing
## v0.13.54 — Web SPA, sequential transfer queue, direct game installation, battery anim, touch stop, dynamic s...
## v0.13.53 — feat(web): drag-prevention and list-container element ID fixes
## v0.13.52 — feat(web): custom checkbox styling, keyboard navigation (ArrowKeys, Space, Esc, Delete, Enter), a...
## v0.13.15 — Improvement: Invert panning controls and fix themezer ProgressBox/LazyImage collisions
## v0.13.14 — Improvement: Add solid overlays and 3s hold confirm actions
## v0.13.12 — Feature: Add Image Theme Creator
## v0.13.11 — Combine L/R and ZL/ZR buttons in the bottom legend bar as single items with slash dividers and co...
## v0.13.10 — Trigger actions on release (UP) instead of press (DOWN) for widget buttons, and filter out chord/...
## v0.13.9 — Reduce spacing in button legend bar, display L/R always, shorten Bezier label, and enable horizon...
## v0.13.8 — Implement Bezier Helper Mode as an auxiliary overlay (green curve) that preserves the original cu...
## v0.13.7 — Implement 3-point Bezier Easy Curve Mode and fix graph sensor marker drawing layers
## v0.13.6 — Query actual hardware fan speed level using fanControllerGetRotationSpeedLevel in sysmodule
## v0.13.5 — Fix fan control IPC conflicts, add SoC temperature sensing, and implement smooth fan inertia visu...
## v0.13.3 — FunControl sysmodule version tag (not a Kefir Hub release)
