# [[Saves]]

Back up game saves to the microSD card (or a USB drive), restore them, delete them, and keep a copy on a WebDAV server. Kefir Hub also finds and restores backups made by DBI, JKSV and Checkpoint.

**Where:** [[Tools]] → [[Game Tools]] → [[Saves]]

<!-- shot: saves-list | Saves screen, Installed Games tab, several game tiles, subheading with user name and "Account" -->

## Find your way around
The screen has three tabs. Switch with **L** and **R**, or tap a tab.

| Tab | Shows |
|---|---|
| [[Installed Games]] | Every installed game, with or without a save. |
| [[Deleted Games]] | Saves that are still on the console for games you have uninstalled. |
| [[Backups]] | Backups found on the microSD card, grouped by the app that made them: [[Kefir Hub]], [[DBI]], [[JKSV]], [[Checkpoint]], [[Other]]. |

[[Installed Games]] lists every game that has an icon on the HOME menu, with or without the game itself on the console: a game on the memory card or in the console memory, an archived game (its save is kept), and a cartridge game whose card is not inserted. [[Deleted Games]] lists only saves of games that have no icon on the HOME menu.

The line under the title shows which users and which save types are listed. By default you see only the current user's normal game saves (`Account` type).

### Save-type badges

Game tiles show small colored badges for their actual save types, matching the style on the [[Games]] screen:

| Badge | Meaning |
|---|---|
| `Acc` | Standard user save data belonging to a profile on the console. |
| `Device` | Console-wide device save data shared by all users (for example in Animal Crossing). |
| `BCAT` | Background Content Asynchronous Delivery data (distribution events, deliveries). |
| `Cache` | Cache storage save data. |
| `Temp` | Temporary save data created during gameplay. |
| `Sys` / `SysBCAT` | Console system-level save data. |

Games with multiple save types (such as Device and BCAT) show badges for every type present. Repeated save slots of the same type (for example across multiple user profiles) are grouped into a single badge. Installed games that have not yet created a live save show no save-type badge. In List layout, the badges appear in the row to the left of the save size. Badge labels stay in English in every interface language.

Buttons:

- **A** — actions for the focused save (or for all selected saves).
- **X** — select or unselect; **Y** — invert the selection; **B** — clear the selection, then leave.
- **+** — [[Save Options]].

Opened from a game's details ([[Backup and restore]], see [Games](games.md#manage-save-slots)), the screen shows only that game, for all users and all save types, without tabs.

## Choose users and save types
1. Press **+**.
2. [[Accounts]]: tick [[All Accounts]], or tick single users.
3. [[Data Types]]: tick the save types to show. `System` saves are shown on their own; ticking `System` hides the other types.

## Back up a save
1. On [[Installed Games]] or [[Deleted Games]], focus the game (or select several with **X**).
2. Press **A** and choose [[Create backup]]. (Or press **+** → [[Create backup]].)
3. [[Backup Options]] opens:
    - [[Location]] — where to write. `sd://dumps` is the default. [[Choose Folder...]] lets you pick another folder on the microSD card or on a USB drive; the last 5 picked folders are remembered.
    - [[Auto-sync after backup]] — also upload the new backup to WebDAV (see [Sync with WebDAV](#sync-backups-with-webdav)).
    - [[ACCOUNTS]] — which users' saves to back up (shown when the console has more than one user). All relevant save types (Account, Device, BCAT, and Cache) are included in the bundle automatically.
4. Choose [[Start Backup]] at the top.

<!-- shot: saves-backup-options | Backup Options sidebar: Start Backup, Location sd://dumps, Auto-sync after backup, ACCOUNTS with two users -->

When it finishes you see [[Backup successful!]].

Kefir Hub backs up only saves that changed. It compares each save with its newest backup in the chosen [[Location]]. A save that has not changed since that backup is skipped, so the folder never gets two identical copies. If nothing changed you see [[All selected saves are already up to date.]] A save with no files in it is skipped too; if nothing was written you see [[No save data found for this title]].

When some selected saves were backed up and some were unchanged, the dialog reads "[[Backups created:]] N" and "[[Already up to date:]] M" on two lines. Two users with the same nickname are told apart everywhere in Saves by the last 4 characters of their user ID, for example "nin10do (B486)" and "nin10do (9BBD)": in the [[ACCOUNTS]] list of [[Backup Options]] / [[Restore Options]] and in the restore confirmation. [[Restore for user]] puts the cursor on the user who made that backup. After a restore the dialog lists the [[Safety copies of the replaced saves:]] and says how to undo: [[File Browser]] → `recovery.zip` → **+** → [[Restore save data]]. Backups of two users of one game made within the same second no longer fail the whole batch; the second file gets the next second in its name.

<!-- draft (v0.14.640): a manual backup can be minimized
- press **R3** in the backup progress window: it shrinks to a badge in the top right corner and you keep using Kefir Hub; **R3** again opens it; the upload of [[Auto-sync after backup]] stays in the badge too
- until the backup ends, another backup, restore and delete of saves answer [[A save backup is still running. Wait until it ends.]]
- when another background task already runs, the window cannot be minimized
-->

## Where backups are stored
Default folder: `/dumps` on the microSD card.

| Save | File |
|---|---|
| Game saves (all types except system) | `/dumps/<Game name>/<YYYYMMDD>/<Title ID>_<type letter>_<YYYYMMDDHHMMSS>_<slot>.zip` |
| System saves | `/dumps/Save System/<Save ID>/<YYYY.MM.DD @ HH.MM.SS>.zip` |
| Safety copies made during a restore | `/dumps/recovery/<date>_<time>_<Save ID>_<number>/recovery.zip` |

The type letter is `A` (user save), `B` (BCAT), `D` (device), `T` (temporary) or `C` (cache). Game saves use the same ZIP layout as DBI, so DBI can restore them and Kefir Hub can restore DBI backups.

If you pick another [[Location]], the same layout is created inside that folder.

## Backups made by other apps
The [[Backups]] tab and every restore look in these folders on the microSD card:

| App | Folders |
|---|---|
| Kefir Hub | `/dumps` |
| DBI | `/switch/DBI/saves`, `/DBISaves` |
| JKSV | `/JKSV`, `/switch/JKSV` |
| Checkpoint | `/switch/Checkpoint/saves`, `/Checkpoint/saves` |

DBI and Kefir Hub backups are ZIP files. JKSV and Checkpoint backups are folders; they are restored the same way.
JKSV, Checkpoint and old DBI backups do not record the save size, so restoring one for a user who has no save of
that game yet needs the game installed: Kefir Hub then takes the size from the game.

To make Kefir Hub look in another folder too:

1. Open [[Tools]] → [[Settings]] → [[Saves]] → [[Save Backup Search Paths]].
2. Choose [[Add folder]] and pick a folder on the microSD card. Only microSD folders can be added.

!!! tip
    Backups on a USB drive do not appear in the [[Backups]] tab. To restore one, start the restore from [[Installed Games]] and set [[Location]] to that drive.

## Restore a save
!!! warning
    Close the game before restoring. A restore is refused while MTP (USB file transfer to a PC) is running; turn MTP off first.

1. On [[Installed Games]] (or [[Deleted Games]]), focus the game and press **A** → [[Restore]]. (Or **+** → [[Restore]].)
<!-- draft v0.14.553: [[Restore Options]] > [[ACCOUNTS]] has two rows, not check boxes. [[From account]]: [[All Accounts]] or one user who has a backup (also a user of another console). [[TO ACCOUNT]]: check boxes. [[Same as backup]] (default) or one or more users of this console; each ticked user receives the save. Several backups of one save for one user: the newest is restored. -->
2. [[Restore Options]] opens. Set [[Location]] to the folder containing the backups. The default location also searches the configured backup library. Changing location updates the available sources and account options.

    Check [[Backup Source]]. Kefir Hub is selected when its backups are available. To use another app's backups, select that source. A source already selected on the [[Backups]] tab stays selected. Choose [[Start Restore]].
3. For a user save, [[Restore for user]] asks which user gets the save. You can restore one user's backup to another user.
4. If that user already has a save, confirm the target. If the game has several slots, pick one in [[Select restore target slot]].
5. If there is more than one backup, pick it in [[Select backup]]. Backups are listed newest first by date and time.
6. Confirm the last dialog with [[Yes]].

<!-- shot: saves-select-backup | Select backup list with three dated backups -->
<!-- shot: saves-restore-confirm | Final restore confirmation: game name, safety recovery note, No / Yes -->

Before overwriting, Kefir Hub saves the current save as a safety copy in `/dumps/recovery/`. After the restore a dialog shows where it is. When it finishes you see [[Restore successful!]].

[[Restore]] no longer asks for the user when the backup's user is clear. It picks the same user (made on this console), or else the one console user with the same name as in the backup (the same people on another console, or users made again). It asks only when no user, or two users with that name, fit.

To always choose the user yourself, use [[Restore for a specific user]] in the backup actions (**A**).

On the [[Backups]] tab, the **+** options start with [[Backup actions]]. It opens the same menu as **A** ([[Restore]], [[Restore for a specific user]], [[Verify integrity]] and the rest). The separate [[Restore]] item there is gone.

The owner caption under a backup tile (for example [[All saves (bundle)]]) gets a smaller font when it is long, and it scrolls on the selected tile. Before, it was cut on both sides.

## Restore from the Backups tab
1. Open the [[Backups]] tab. Each game has a tile for each backup source. A tile contains the complete save bundle for that source: user accounts, Device, BCAT, and Cache saves.
2. Focus a tile and press **A**. [[Backup Action]] opens.
3. In [[Backup Action]], choose [[Restore]] to restore the complete save bundle (or choose [[Individual saves...]] to inspect and restore a single save slot or user). Continue as in [Restore a save](#restore-a-save) from step 3.

<!-- shot: saves-backup-group | Backups tab: unified game tiles representing complete save bundles -->

[[Backup Action]] also has:

| Action | What it does |
|---|---|
| [[Restore]] | Restores all available saves in this game's bundle (or the chosen slot). |
| [[Verify integrity]] | Checks every ZIP of this group and lists damaged ones. Folder (RAW) backups cannot be checked. |
| [[Delete older backups]] | Deletes all but the newest backup of each group. |
| [[Open in file browser]] | Opens the folder that holds the newest backup. |
| [[Individual saves...]] | Lists each save in the bundle individually (by user account or save type) to restore or delete single slots. |
| [[Select all backups for this user]] | Selects this user's backups of all games (when inspecting an account save). |
| [[Select all backups for this game]] | Selects every backup group of this game. |
| [[Delete]] | Deletes all backups of this group from the microSD card. |

## Restore when the game has no save yet
If the console has no save slot for the backup, Kefir Hub creates one and restores into it. This works for
`Account` (the user you pick), `Device` and `BCAT` saves, main slot only. The slot gets its size and owner:

- from the backup itself, when it is a Kefir Hub or DBI backup (these carry the save metadata). The game does
  not have to be installed. When you install the game later, it uses the restored save;
- from the installed game, when the backup is a JKSV or Checkpoint folder (no metadata inside).

If the backup has no metadata and the game is not installed, the restore stops with a message that names the
game and asks you to install it.

To restore a save for a game you have uninstalled, either keep the console's save (it stays under [[Deleted Games]] and can be restored there), or install the game again first.

## Restore several saves at once
Select several saves (or several backup groups), then choose [[Restore]]. [[Restore for user]] asks once which user gets all of them; pick [[Choose for each save]] there to answer for every save separately. If two of the selected backups are the same game from different users, it asks for each save; the question names the game, whose backup it is and its date. Give each backup a different user, or restore just one of them. Then one dialog lists every save and where it goes; confirm it with [[Yes]]. The saves are restored one by one: if one fails, the ones before it stay restored.

- The confirmation lists each game by name with the user it goes to. It shows no title ids.
- A save that cannot be restored no longer stops the rest. The Hub skips it and restores the others. The end shows [[Restored: ]] N / M and, under [[Not restored:]], each failed game with the reason (save in use, backup does not match, raw save file, or an error code).
- A third button, [[Without a copy]], restores without first keeping a copy of the save that is replaced. [[Restore]] keeps the copy in `/dumps/recovery` as before.
- The note to close the running game shows only when a game is really suspended in the background (Kefir Hub started from the Homebrew Menu or the Album). When Kefir Hub is started as a title, it is that game itself. The note about MTP is gone: Kefir Hub checks by itself whether a PC holds a save open.

- With several saves, the confirmation no longer lists them, because you just selected them. It says how many: [[Saves to restore: ]] N.
- The restore box has a second bar for the whole restore, for example [[Done:]] 3 / 40 with a percentage, above the bar of the current save.
- The biggest saves are restored last. When the console memory runs out, the smaller ones are already in.
- In a bulk restore, the backup check box says [[Checking backups...]] and shows which backup of how many it is checking.
<!-- draft
- since 0.14.323: several saves get one question only, and it comes first: [[Saves to restore: ]] N with [[No]], [[Without a copy]], [[Restore]]; after it come the user pickers (if any), then [[Checking backups...]], then the restore itself; no second [[Yes]] dialog after the check (the old text "one dialog lists every save ... confirm it with [[Yes]]" is no longer true)
- [[Without a copy]] and [[Restore]] now act the same way, only the copy differs; before, the answer was sometimes lost during the check and the Hub asked again
- [[Restore for a specific user]] with several saves asks the same first question, then which user, then checks and restores
- since 0.14.339: when no save of the selected games is on the console, the first question is [[Saves to restore: ]] N with [[No]] and [[Restore]] only (no [[Without a copy]], nothing to copy); when some are, the copy is made only of those, a new save gets none
- since 0.14.339: one game with backups from several programs (Kefir Hub, DBI, JKSV, Checkpoint): only the newest backup is restored, the others are left out, no question; the old message "This user already gets another backup of this game..." is gone (the "Give each backup a different user, or restore just one" sentence above is no longer true for the same user)
- since 0.14.406, [[Backups]] tab: **Y** ([[Invert]]) inverts the marks of the group under the cursor only ([[Kefir Hub]], DBI...), the other groups keep theirs; **R2 + Y** ([[Select all / none]], shown in the footer as ZR+Y) selects the whole list, or clears it when all is selected (replaces the 0.14.339 line: Y no longer selects all or none of the group)
- since 0.14.406, [[Backups]] tab: **+** has [[Delete]] under [[Backup actions]]: it deletes the selected backups (or the one under the cursor) after the confirm box; they go to the [[Trash]] (the table row "On [[Backups]] only [[Restore]] is shown" is no longer true)
-->

## Undo a restore
The safety copy from `/dumps/recovery/` is an ordinary save ZIP of the save as it was before the restore.

It shows up on the [[Backups]] tab as one more archive in the [[Kefir Hub]] group of that game.

1. Open the [[Backups]] tab and press **A** on the game.
2. Find the safety copy in the [[Kefir Hub]] group. Its date is when the save was last written before the restore,
   not the time of the restore, so it may not be at the top.
3. Restore it as any other backup, see [Restore from the Backups tab](#restore-from-the-backups-tab).

<!-- TODO(verify): the recovery restore flow is being finished; recheck these steps. -->

## Delete a save from the console
!!! note
    Before deleting, Kefir Hub makes an automatic backup of each save (`AUTO - <user> - <date>.zip`, on the [[Backups]]
    tab), so a save deleted by mistake can be restored. If that backup fails, the save is not deleted.

1. On [[Installed Games]] or [[Deleted Games]], focus the game (or select several), press **A** → [[Delete]].
2. In [[Delete Options]] pick the users and save types, then [[Delete Saves]].
3. Confirm with [[Delete]].

<!-- draft
- since 0.14.758 [[Delete Options]] opens with the users the list is set to (**+** → accounts), not always with [[All Accounts]]
- live saves and backups ticked together ([[All]] tab): [[Delete]] asks to select only one kind, as **A** already did; before, the live save of a game whose backup was ticked was deleted too
-->

A save whose data is gone can now be deleted. This happens when the user partition was formatted, for example when a compressed emuMMC was made: the record stays, but the data is not there. Before, deleting such a save failed with error 2002-1002.

The first time the saves open after Kefir Hub starts, it looks for such saves. When it finds some, it says how many and why, and offers [[Keep]] or [[Remove]]. [[Remove]] deletes all of them at once ([[Removing saves without data]]) and shows how many were removed. These saves cannot be backed up or restored, because nothing is left to save.

## Delete backups
- One game: on the [[Backups]] tab, **A** on the game → choose a line → [[Delete]].
- Old backups only: [[Delete older backups]] keeps the newest one of each group.

Deleting backups removes the ZIP files from the microSD card, including DBI backups of that game.

## [[Trash]] {#trash}
<!-- draft
- (v0.14.381) new page [[Tools]] → [[Tools]] → [[Trash]]: [[Saves, save backups and profiles that the Hub deleted. Restore them or delete them for good.]]
- what goes there: a save backup deleted with [[Delete]], [[Delete older backups]] or [[Delete backups]]; a profile backup that is deleted or replaced; [[Delete user]] puts a profile backup and a copy of every save of the user there before it deletes them; [[Saves of removed users]] in [[Clean system junk]] puts a copy of each save there first
- a deleted save from the console still gets its `AUTO - ...zip` backup on the [[Backups]] tab, as before
- header: [[Kept for 30 days, or until the card is low on space]]. Items older than 30 days go at Hub start; when less than 1 GB is free, the oldest go first. The Hub then shows [[Trash: old items removed: ]] N
- each row: the name, then the kind ([[Save backup]], [[Profile backup]], [[User profile and its saves]], [[Save]]), the date and the size
- **A** on a row: [[Back]], [[Delete forever]], [[Restore]]. [[Restore]] puts the files back where they were: [[Put back where it was. Restore a save from its backup in Saves, a profile in Users.]] A file whose place is taken stays in the Trash: [[Some files stay in the Trash: a file with the same name is already in their place.]]
- [[Delete forever]] and the last row [[Empty the Trash]] need a hold on **A**
- files: `/config/kefir/trash/<date-time>/files/<original path>`; each delete and restore is written to `/config/kefir/actions.log` (date, what, name, where the copy is)
- not covered: deletes in the file browser, over MTP, FTP or the web page, NAND backups, homebrew
- [[Clean system junk]] also puts the mods of removed games here, as [[Mods of removed games]]
- (v0.14.593) kind [[Boot quarantine]]: when the console did not finish starting two times in a row, Kefir moves third-party boot files (KIPs, patches, sysmodule flags) here, so that the console can start; the Hub says so once at its next start, with [[Keep]] and [[Open the Trash]]; [[Restore]] puts the files back; they stay 30 days
-->

<!-- draft
- (v0.14.381, page since v0.14.384) [[Tools]] → [[Settings]] → [[Saves]] → [[Auto backup]] opens a page: [[Copy changed saves on each Hub start, upload them, size limit and excluded games.]]
- [[Auto backup of changed saves]], on by default: [[On each Hub start, copy the saves that changed since their last backup. The new copy replaces the older automatic one.]] A save with a fresh manual backup is not copied again
- [[Auto-sync after backup]]: [[Shared with Backup: upload every new backup, manual or automatic, to the save sync location.]] It is the same switch as in [[Remote]]
- [[Upload auto backups]], off by default: [[Upload each new automatic copy to the save sync location, also when "Auto-sync after backup" is off.]] The place is [[Save sync location]] (or the first WebDAV location); after the upload the older automatic copy is deleted on the server too (one copy there as well); with no WebDAV location or no network the copies stay on the card only
- [[Size limit]]: [[Off]], 16 MB, 64 MB, 256 MB, 1 GB. [[Saves bigger than this are left out of the auto backup.]]
- [[Excluded games]] (a section of the same page): [[Games and save types that the auto backup leaves out.]] [[Add game]] lists the games with saves on this console, then the type: [[All]], [[Account]] or [[Device]]. **A** on a row → [[Remove from the list?]] → [[Remove]]. The list is in `/config/kefir/autobackup_exclude.txt`
- the auto backup copies the saves of every user and the device saves of the games
- it runs in the background as a corner badge of a fixed size: the game name, the save number of the total (for example 3 / 12), the bar of the current save and under it the bar of all; at the end the Hub shows [[Saves backed up: ]] N (nothing when no save changed)
- the copies are normal backups on the [[Backups]] tab (`/dumps`); one automatic copy per save: the new copy replaces the older automatic one (the old file is deleted, not moved to the Trash); an empty save keeps its last copy
- the first start copies every save, later starts only the changed ones; it stops when less than 2 GB is free; a save that a suspended game holds is copied on a later start
- an install over MTP or the network stops it after the save it copies now; the install then starts (the other saves are copied at the next Hub start)
- (v0.14.397) while it runs, opening a saves list ([[Installed Games]], [[Deleted Games]], [[Backups]], [[Tools]] → [[Saves]], or [[Backup and restore]] of a game) shows a box [[Auto backup of changed saves]]: [[Auto backup of saves is running. Wait until it ends.]] The list opens by itself when the auto backup ends; **B** closes the box and the list does not open. Before, a backup or restore started then failed
- (v0.14.441) that box has two buttons: [[Wait until it ends]] and [[Stop auto backup]]; it shows the real progress of the auto backup
-->

<!-- draft (v0.14.500): Switch 2
- on Switch 2 [[Auto backup of changed saves]] is available too, but off by default there (not tested on Switch 2 yet); Switch 1 keeps on by default
- on Switch 2 the save actions create save and increase save size are no longer hidden
-->

## Sync backups with WebDAV
You need a WebDAV network location. Add one in [[Tools]] → [[Settings]] → [[Saves]] → [[Save sync location]] → [[+ Add network location]], or in the file browser (see [File browser](file-browser.md)).

**Two-way sync:**

1. Select the games whose backups you want to sync.
2. Press **+** → [[Sync with remote]]. With more than one WebDAV location, pick one in [[Select Sync Location]].
3. Backups missing on the server are uploaded; backups missing on the microSD card are downloaded. Files with the same name are never overwritten.

Only the backup library on the microSD card is synced: `/dumps` and `/switch/DBI/saves`. On the server the backups go to the folder `sphaira-saves`. Downloaded backups are not applied: use [Restore](#restore-a-save) afterwards.

**Automatic upload after each backup:** turn on [[Auto-sync after backup]] (in [[Backup Options]] or in settings). Only the new backup ZIP is uploaded, to the location set in [[Save sync location]] (or the first WebDAV location if none is set).

**Use server backups when restoring:** turn on [[Include remote backups]] (in [[Restore Options]] or in settings). Before the backup list is shown, backups that exist only on the server are downloaded. This works when one save is selected on [[Installed Games]] or [[Deleted Games]].

## Options
Press **+**. The title of the menu is the name of the chosen game, or the number of chosen games:

| Option | What it does | Default |
|---|---|---|
| [[Create backup]] / [[Restore]] / [[Delete]] | Same as the entries of **A**. On [[Backups]], [[Backup actions]] opens the menu of **A** and [[Delete]] moves the chosen backups to the Trash. | — |
| [[Sync with remote]] | Two-way WebDAV sync, see above. | — |
| [[Layout]] | [[Grid]], [[HB Menu]] or [[List]]. | [[Grid]] |
| [[Sort]] / [[Order]] | Sort by [[Updated]], [[Alphabetical]] or [[Size]] (all saves of the game together); [[Descending]] or [[Ascending]]. [[Descending]] means A to Z and biggest first. | [[Updated]], [[Descending]] |
| [[Accounts]] | Users whose saves are listed. | Current user |
| [[Data Types]] | Save types that are listed. | `Account` |
| [[Show saves]] | Which groups are listed when the screen is opened from a game's details. | — |
| [[Advanced]] → [[Compress backup]] | Compresses the files inside the backup ZIP. Off makes larger, faster backups. | On |
| [[Advanced]] → [[Auto backup on restore]] | Has no effect: a safety copy is always made before a ZIP restore. | On |

[[Tools]] → [[Settings]] → [[Saves]]:

| Option | What it does | Default |
|---|---|---|
| [[Installed game saves]], [[Deleted game saves]], [[Backups]] | Same as [[Show saves]]. | On, On, Off |
| [[Default location]] | The [[Location]] preselected for backup and restore. | `sd://dumps` |
| [[Compress backup]] | As above. | On |
| [[Auto backup on restore]] | As above. | On |
| [[Save Backup Search Paths]] | Extra microSD folders searched for backups. | none |
| [[Auto-sync after backup]] | Upload each new backup to WebDAV. | On |
| [[Include remote backups]] | Download server-only backups before restoring. | Off |
| [[Save sync location]] | The WebDAV location used by auto-sync. | [[None]] |

## Problems
**[[Please select only live saves or only backups.]]** Your selection mixes saves from the console and backups. Select only one kind.

**[[No backups found for selected saves.]]** No backup for that game and user was found in [[Location]] or the other apps' folders. Check [[Location]] in [[Restore Options]], or add the folder to [[Save Backup Search Paths]].

**[[Selected backup archive has changed or is no longer available.]]** The file was moved, deleted or does not belong to this save. Reopen [[Saves]] and pick again.

**[[Application control data not found for installed title.]]** Kefir Hub cannot create a save for a game that is not installed. Install the game, or start it once.

**[[RAW container restore is unsupported.]]** The backup is a raw save image, not a ZIP or a folder. Kefir Hub cannot restore it.

**[[No WebDAV network location configured for sync. Add one in settings.]]** Add a WebDAV location, see [Sync backups with WebDAV](#sync-backups-with-webdav).

**[[Auto-sync failed!]]** The backup was made, but the upload failed. Check the network and the WebDAV location, then run [[Sync with remote]].

**MTP message when restoring.** Turn off MTP (USB file transfer) and close the game, then try again.

<!-- draft
Troubleshooting. A save can hold folders with a path longer than 768 characters.
Backup stores all of them: the deep folders go to .khub_long in the ZIP, with map.json. Restore puts them back.
Another tool restores them as the .khub_long folder.
-->
