# [[Saves]]

Back up game saves to the microSD card (or a USB drive), restore them, delete them, and keep a copy on a WebDAV server. Kefir Hub also finds and restores backups made by DBI, JKSV and Checkpoint.

**Where:** [[Tools]] → [[Game Tools]] → [[Games and Saves]]. On Nintendo Switch 2: [[Tools]] → [[Saves]].

<!-- shot: saves-list | Games and Saves screen, Installed Games tab, several games, one focused -->

## Find your way around
The screen has three tabs. Switch with **L** and **R**, or tap a tab.

| Tab | Shows |
|---|---|
| [[Installed Games]] | Every installed game, with or without a save. |
| [[Deleted Games]] | Saves that are still on the console for games you have uninstalled. |
| [[Backups]] | Backups found on the microSD card, grouped by the app that made them: [[Kefir Hub]], [[DBI]], [[JKSV]], [[Checkpoint]], [[Other]]. |

[[Installed Games]] lists every game that has an icon on the HOME menu, with or without the game itself on the console: a game on the memory card or in the console memory, an archived game (its save is kept), and a cartridge game whose card is not inserted. [[Deleted Games]] lists only saves of games that have no icon on the HOME menu.

The line under the title shows which users and which save types are listed. By default you see only the current user's normal game saves (`Account` type).

<!-- draft v0.14.899
- Nintendo Switch 1: the [[Games]] and [[Saves]] tiles are now one tile, [[Games and Saves]], in [[Tools]] → [[Game Tools]]. The screen has the same three tabs and opens on [[Installed Games]]. Nintendo Switch 2 keeps the two tiles
- Nintendo Switch 1: the [[Installed Games]] tab is the games list of the [[Games]] page: launch, [[Game Details]], search, sorting, **+**. The line under the title with users and save types, and the save-type badges, are on [[Deleted Games]] and [[Backups]]
- Nintendo Switch 1, saves of installed games: tick games with **X** (or put the cursor on one), press **+**, select [[Saves]]. The menu has the actions of [[Save Action]]: [[Create backup]], [[Restore]], [[Delete]], WebDAV sync
- Nintendo Switch 1, saves of one game: **A** on the game opens [[Game Details]]; on its [[Saves]] tab **A** on a row gives the actions for one user's save
- **L** and **R** change the tab of the screen; on [[Installed Games]] **L** goes to [[Backups]] (the tabs wrap around)
- Nintendo Switch 2, [[Installed Games]] tab of [[Saves]]: **A** on an installed game opens [[Game Details]] on the [[Saves]] tab. With games ticked (**X**), **A** opens [[Save Action]]
- Fix the steps on this page for Nintendo Switch 1: where they say **A** or **+** → [[Create backup]] / [[Restore]] / [[Delete]] on [[Installed Games]], use **+** → [[Saves]]. On [[Deleted Games]] **A** works as before
- On Nintendo Switch 1 the **Buttons** list and "Choose users and save types" are for [[Deleted Games]] and [[Backups]]
-->

<!-- draft
- Nintendo Switch 2: [[Installed Games]] also shows every game that runs from a file, each as its own tile with the green badge `File`; in the default sort order they come first
- a game that is installed and also runs from a file has two tiles: the installed one with the console saves, the `File` one with the saves that the loaders keep on the memory card
- **A** on a `File` tile opens [[Save Action]]: [[Create backup]], [[Restore]], [[Delete]], [[Details]] (the game card on its [[Saves]] tab, where **+** is [[Open in file browser]]). A `File` tile takes no mark, so it is not in a backup of many games
- the save of such a game is a folder that a loader (NX2 Flow, N Launcher, BreRun) keeps on the memory card. More than one folder: [[Which save?]] lists them with the loader, the slot and the user. A folder that all users share: [[Whose save is it?]] asks for the user to write into the backup
- [[Create backup]] makes the same archive in the same place as for an installed game: `/dumps/<game>/<date>/`, shown on the [[Backups]] tab. It can be restored to the installed game, also on a Nintendo Switch 1 when the game is a Switch 1 game
- [[Restore]] takes any backup of the game, also one made from the installed game or on a Nintendo Switch 1. [[Where to restore?]] lists the folders that the loaders on the console use for this game; the folder is made if it is not there. The save that is replaced gets a backup first, unless you select [[Without a copy]]
- [[Delete]] moves the folder to the Trash for 30 days
- [[Restore]] on the [[Backups]] tab does the same for a game that only runs from a file: [[Where to restore?]] lists the loaders' folders. For an installed game it restores to the console save
- a loader's folder that all users share holds normal and device saves together: restoring one of them replaces the whole folder. Before that, the Hub makes an ordinary backup of the folder; restore that backup to undo
-->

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
    - [[Send to server]] — which new backups to upload to WebDAV: [[Nothing]], [[Auto backups]] or [[All new backups]] (see [Sync with WebDAV](#sync-backups-with-webdav)). This is the same option as in Settings.
    - [[ACCOUNTS]] — which users' saves to back up (shown when the console has more than one user). All relevant save types (Account, Device, BCAT, and Cache) are included in the bundle automatically.
4. Choose [[Start Backup]] at the top.

<!-- shot: saves-backup-options | Backup Options sidebar: Start Backup, Location sd://dumps, Send to server, ACCOUNTS with two users -->

When it finishes you see [[Backup successful!]].

Kefir Hub backs up only saves that changed. It compares each save with its newest backup in the chosen [[Location]]. A save that has not changed since that backup is skipped, so the folder never gets two identical copies. If nothing changed you see [[All selected saves are already up to date.]] A save with no files in it is skipped too; if nothing was written you see [[No save data found for this title]].

When some selected saves were backed up and some were unchanged, the dialog reads "[[Backups created:]] N" and "[[Already up to date:]] M" on two lines. Two users with the same nickname are told apart everywhere in Saves by the last 4 characters of their user ID, for example "nin10do (B486)" and "nin10do (9BBD)": in the [[ACCOUNTS]] list of [[Backup Options]] / [[Restore Options]] and in the restore confirmation. [[Restore for user]] puts the cursor on the user who made that backup. After a restore the dialog lists the [[Safety copies of the replaced saves:]] and says how to undo: [[File Browser]] → `recovery.zip` → **+** → [[Restore save data]]. Backups of two users of one game made within the same second no longer fail the whole batch; the second file gets the next second in its name.

Press **R3** in the backup progress window to shrink it to a badge in the top right corner and keep using Kefir Hub. Press **R3** again to open it. The upload to the server stays in the badge too. Until the backup ends, another backup, restore, and delete of saves answer [[A save backup is still running. Wait until it ends.]]. When another background task already runs, the window cannot be minimized.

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

1. Open [[Tools]] → [[Settings]] → [[Saves]] → [[Backup folders]].
2. Choose [[Add folder]] and pick a folder on the microSD card. Only microSD folders can be added.

!!! tip
    Backups on a USB drive do not appear in the [[Backups]] tab. To restore one, start the restore from [[Installed Games]] and set [[Location]] to that drive.

## Restore a save
!!! warning
    Close the game before restoring. A restore is refused while MTP (USB file transfer to a PC) is running; turn MTP off first.

1. On [[Installed Games]] or [[Deleted Games]], focus the game and press **A** → [[Restore]].
2. [[Restore Options]] opens. Usually you can leave everything as it is. The options are:
    - [[Location]]: the folder with the backups. The default location also searches your backup library.
    - [[From account]]: whose backup to use. [[All Accounts]] is the default. The list can also have users of another console.
    - [[TO ACCOUNT]]: who gets the save. [[Same as backup]] is the default. Or tick one or more users of this console.
    - [[Backup Source]]: Kefir Hub, or another app such as DBI, JKSV or Checkpoint.
3. Choose [[Start Restore]].
4. If the game has several slots, pick one in [[Select restore target slot]]. If there is more than one backup, pick it in [[Select backup]]. The newest is first.
5. If this user already has a save, confirm with [[Yes]].

<!-- shot: saves-select-backup | Select backup list with dated backups, each with its user -->
<!-- shot: saves-restore-confirm | Final restore confirmation: game name, safety recovery note, No / Yes -->

Before it overwrites a save, Kefir Hub puts a safety copy of it in `/dumps/recovery/`. At the end you see [[Restore successful!]] and the place of the copy.

<!-- draft v0.14.925
- If the console keeps the record of a save but the data is gone (for example after a format of the emuMMC), a restore cannot open the save. Kefir Hub then asks to remove the record ([[Saves without data: ]] + number, buttons [[Keep]] / [[Remove]]). After [[Remove]], restore again
- A damaged save (the console cannot open it) cannot be backed up, restored or deleted in Kefir Hub: a delete needs a copy first. The error box now says so and points to System Settings > Data Management
-->

**Which user gets the save.** With [[Same as backup]], Kefir Hub picks the same user, or the one console user with the same name as in the backup. It asks you only when no user fits, or when two users have that name. To choose the user yourself, press **A** on a backup and choose [[Restore for a specific user]].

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
1. Mark several games or several backup groups with **X**, then choose [[Restore]].
2. Kefir Hub shows how many saves it will restore: [[Saves to restore: ]] N.
    - [[Restore]] keeps a copy of each save that it replaces, in `/dumps/recovery/`.
    - [[Without a copy]] restores without these copies. This button is there only when a marked game already has a save on the console.
    - [[No]] cancels.
3. If a user is not clear, Kefir Hub asks who gets the saves. You answer once for all saves, or choose [[Choose for each save]].
4. Kefir Hub checks the backups. If one is damaged, choose [[Skip]] to go on without it, or [[Stop]].
5. The restore starts. The window shows the progress of the current save and of the whole restore.

A save that cannot be restored does not stop the others. At the end you see [[Restored: ]] N / M and, under [[Not restored:]], each game with the reason.

If you marked several backups of the same save, for example from Kefir Hub and from DBI, Kefir Hub restores the newest one. The biggest saves are restored last.

**Mark backups faster.** On the [[Backups]] tab, **Y** ([[Invert]]) inverts the marks only in the group under the cursor. **ZR+Y** ([[Select all / none]]) marks the whole list or clears it.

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
2. In [[Delete Options]] pick the users and save types, then [[Delete Saves]]. The users that you chose for the list (**+** → accounts) are already selected.
3. Confirm with [[Delete]].

If both saves and backups are ticked on the [[All]] tab, Kefir Hub asks you to select only one kind.

**Saves without data.** After the user partition was formatted, for example when a compressed emuMMC was made, the console can keep records of saves whose data is gone. When you open the saves for the first time after a start, Kefir Hub looks for such records and tells you how many there are. [[Remove]] deletes all of them, [[Keep]] leaves them. They cannot be backed up or restored, because there is nothing left to save. A backup of several saves leaves them out and tells you how many there were.

## Delete backups
- One game: on the [[Backups]] tab, **A** on the game → choose a line → [[Delete]].
- Old backups only: [[Delete older backups]] keeps the newest one of each group.

Deleting backups removes the ZIP files from the microSD card, including DBI backups of that game.

## [[Trash]] {#trash}

The Trash keeps what Kefir Hub deleted, so you can undo a mistake. It is there on Switch 1.

**Where:** [[Tools]] → [[Tools]] → [[Trash]]

These things go to the Trash:

- a save backup that you delete;
- a profile backup that you delete or replace;
- a user that you delete, with all saves of this user;
- saves of removed users and mods of removed games that [[Clean system junk]] deletes;
- [[Boot quarantine]]: when the console did not start twice in a row, Kefir moves the boot files of other makers (KIPs, patches, start flags of sysmodules) here, so that the console can start. Kefir Hub tells you about it at the next start.

A save that you delete from the console does not go to the Trash. Kefir Hub makes a backup of it on the [[Backups]] tab. Files that you delete in the file browser, over MTP, FTP or the web page are gone at once.

Items stay for 30 days. When less than 1 GB is free on the card, Kefir Hub removes the oldest items first and shows how many it removed.

Press **A** on an item:

- [[Restore]] puts the files back where they were. If a file with the same name is already there, the old one stays in the Trash. After that, restore a save from its backup in [[Saves]], and a profile in [[Users]].
- [[Delete forever]] deletes it. Hold **A**.

The last row, [[Empty the Trash]], deletes everything. Hold **A**.

The files are in `/config/kefir/trash/`. The list of deletes and restores is in `/config/kefir/actions.log`.

### [[Auto backup]]

**Where:** [[Settings]] → [[Saves]] → [[Auto backup]]

At each start Kefir Hub copies the saves that changed since their last backup. It works in the background: a small badge in the corner shows the game and the progress. At the end you see [[Saves backed up: ]] with the number, or nothing when no save changed. The first start copies every save, so it takes longer.

| Option | What it does | Default |
|---|---|---|
| [[Auto backup of changed saves]] | Turns the automatic copies on or off. | On (Switch 2: Off) |
| [[Size limit]] | Leaves out saves that are bigger than this: 16 MB, 64 MB, 256 MB or 1 GB. | [[Off]] |
| [[Excluded games]] | Games and save types to leave out. [[Add game]] adds one; **A** on a row removes it. | — |

To send the copies to a server, use [[Settings]] → [[Saves]] → [[Server copies]] → [[Send to server]]. [[Auto backups]] uploads only the automatic copies. [[All new backups]] uploads automatic and manual backups. The upload of an automatic copy deletes the older automatic copy on the server.

The copies are normal backups on the [[Backups]] tab. Each save has one automatic copy: the new copy replaces the older one, and the older one does not go to the Trash.

- The auto backup stops when less than 2 GB is free on the card.
- A save of a suspended game is copied at a later start.
- An install over MTP or the network stops the auto backup after the current save. The rest is copied at the next start.
- If you open the saves while the auto backup runs, choose [[Wait until it ends]] or [[Stop auto backup]].

## Sync backups with WebDAV
You need a WebDAV network location. Add one in [[Tools]] → [[Settings]] → [[Saves]] → [[Server copies]] → [[Save sync location]] → [[+ Add network location]], or in the file browser (see [File browser](file-browser.md)).

**Two-way sync:**

1. Select the games whose backups you want to sync.
2. Press **+** → [[Sync with remote]]. With more than one WebDAV location, pick one in [[Select Sync Location]].
3. Backups missing on the server are uploaded; backups missing on the microSD card are downloaded. Files with the same name are never overwritten.

Only the backup library on the microSD card is synced: `/dumps` and `/switch/DBI/saves`. On the server the backups go to the folder `sphaira-saves`. Downloaded backups are not applied: use [Restore](#restore-a-save) afterwards.

**Automatic upload after each backup:** set [[Send to server]] (in [[Backup Options]] or in [[Settings]] → [[Saves]] → [[Server copies]]):

- [[Nothing]]: no backup is uploaded.
- [[Auto backups]]: only the automatic copies are uploaded.
- [[All new backups]] (default): automatic and manual backups are uploaded.

Only the new backup ZIP is uploaded, to the location set in [[Save sync location]] (or the first WebDAV location if none is set). Nothing is sent until you add a WebDAV location.

**Use server backups when restoring:** turn on [[Include remote backups]] (in [[Restore Options]] or in settings). Before the backup list is shown, backups that exist only on the server are downloaded. This works when one save is selected on [[Installed Games]] or [[Deleted Games]].

## Options
Press **+**. The title of the menu is the name of the chosen game, or the number of chosen games:

| Option | What it does | Default |
|---|---|---|
| [[Create backup]] / [[Restore]] / [[Delete]] | Same as the entries of **A**. On [[Backups]], [[Backup actions]] opens the menu of **A** and [[Delete]] moves the chosen backups to the Trash. | — |
| [[Sync with remote]] | Two-way WebDAV sync, see above. | — |
| [[Layout]] | [[Grid]] or [[List]]. | [[Grid]] |
| [[Sort]] / [[Order]] | Sort by [[Updated]], [[Alphabetical]] or [[Size]] (all saves of the game together); [[Descending]] or [[Ascending]]. [[Descending]] means A to Z and biggest first. | [[Updated]], [[Descending]] |
| [[Accounts]] | Users whose saves are listed. | Current user |
| [[Data Types]] | Save types that are listed. | `Account` |
| [[Show saves]] | Which groups are listed when the screen is opened from a game's details. | — |
| [[Advanced]] → [[Compress backup]] | Compresses the files inside the backup ZIP. Off makes larger, faster backups. | On |

[[Tools]] → [[Settings]] → [[Saves]]:

The list settings are in [[What to show]]. The server settings are in [[Server copies]].

| Option | What it does | Default |
|---|---|---|
| [[Installed game saves]], [[Deleted game saves]], [[Backups]] | Same as [[Show saves]]. | On, On, Off |
| [[Default location]] | The [[Location]] preselected for backup and restore. | `sd://dumps` |
| [[Compress backup]] | As above. | On |
| [[Backup folders]] | Extra microSD folders searched for backups. | none |
| [[Send to server]] | Which new backups are uploaded to WebDAV: [[Nothing]], [[Auto backups]] or [[All new backups]]. | [[All new backups]] |
| [[Include remote backups]] | Download server-only backups before restoring. | Off |
| [[Save sync location]] | The WebDAV location used by [[Send to server]]. | [[None]] |

## Problems
**[[Please select only live saves or only backups.]]** Your selection mixes saves from the console and backups. Select only one kind.

**[[No backups found for selected saves.]]** No backup for that game and user was found in [[Location]] or the other apps' folders. Check [[Location]] in [[Restore Options]], or add the folder to [[Backup folders]].

**[[Selected backup archive has changed or is no longer available.]]** The file was moved, deleted or does not belong to this save. Reopen [[Saves]] and pick again.

**[[Application control data not found for installed title.]]** Kefir Hub cannot create a save for a game that is not installed. Install the game, or start it once.

**[[RAW container restore is unsupported.]]** The backup is a raw save image, not a ZIP or a folder. Kefir Hub cannot restore it.

**[[No WebDAV network location configured for sync. Add one in settings.]]** Add a WebDAV location, see [Sync backups with WebDAV](#sync-backups-with-webdav).

**[[Auto-sync failed!]]** The backup was made, but the upload failed. Check the network and the WebDAV location, then run [[Sync with remote]].

**MTP message when restoring.** Turn off MTP (USB file transfer) and close the game, then try again.

**Troubleshooting.** A save can hold folders with a path longer than 768 characters. Backup stores all of them: the deep folders go to `.khub_long` in the ZIP, with `map.json`. Restore puts them back. Another tool restores them as the `.khub_long` folder.
