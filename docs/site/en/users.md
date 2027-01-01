# [[Users]]

Manage the user profiles on this console: create, rename, change the avatar, delete, link profiles to a
Nintendo Account offline, and back up all profiles with their play hours.

**Where:** [[Tools]] → [[Tools]] → [[Users]]

<!-- shot: users-list | Users screen in the default Grid layout, three profiles: two Linked (green), one Not linked (red) -->

Before launching TegraExplorer, Kefir Hub compares the memory-card payload with its bundled copy. It installs the bundled copy if the file is missing, or updates an older version. An equal or newer version on the card stays unchanged. If installation fails, Hub does not launch it.

## The profile list
Each profile shows its avatar, name, link status and user ID. The status is one of:

| Status | Meaning |
|---|---|
| [[Linked]] (green) | The profile has a Nintendo Account link. This can be a real account or a link made by Kefir Hub; the list does not tell them apart. |
| [[Not linked]] (red) | The profile has no Nintendo Account link. |
| [[Link status unavailable]] (grey) | Kefir Hub could not read the link status of this profile. |

Buttons on this screen:

- **A** or **+** opens [[Options]] for the selected profile.
- **X** marks a profile, **Y** inverts the marks. Marked profiles are used by [[Delete user]] and [[Unlink Nintendo Account]].
- **B** clears the marks; with nothing marked it goes back.

## Create a profile
1. Press **A** and choose [[Create user]].
2. The console's own user creator opens. Pick a name and an icon there and finish.
3. The new profile appears in the list.

A console holds at most 8 profiles. With 8 profiles, Kefir Hub shows a message and does not open the creator.

## Rename a profile
1. Select the profile, press **A**, choose [[Rename]].
2. Type the new name on the keyboard and confirm.

A name holds up to 31 Latin characters or up to 15 Cyrillic letters. A longer name is cut without a warning.

## Change the avatar
1. Select the profile, press **A**, choose [[Change avatar]].
2. In [[Choose an avatar]] pick one of:
    - an avatar of another profile on this console;
    - an image from `/config/kefir/avatars/` (`.jpg`, `.jpeg`, `.png`, `.bmp`) — these appear as tiles;
    - [[From SD]] — choose any image on the memory card, then crop it;
    - **SteamGridDB** — type a game name, then pick an icon. This needs internet and a SteamGridDB API key;
      without a key, Kefir Hub shows a QR code so you can paste the key from a phone.
3. Kefir Hub writes the avatar and asks to reboot. The new avatar shows on the HOME Menu after the reboot.
   Press [[Reboot]] now or [[Later]].

<!-- shot: users-avatar-picker | Choose an avatar screen: profile avatars, From SD tile and SteamGridDB tile -->

## Delete a profile
1. Select the profile (or mark several with **X**), press **A** and choose [[Delete user]].
2. Kefir Hub offers to back up all profiles on the console first (name, avatar, Nintendo Account link). Choose [[Back up all profiles]] or [[Without backup]]. The backup goes to `/config/kefir/account_backups/`.
3. If the profiles have game saves, Kefir Hub offers to back them up too. Choose [[Choose saves]], mark the games with **X** and press **A**. Or choose [[Skip]]. The saves go to your save backup folder, see [Saves](saves.md).
4. Hold **A** to confirm.
5. The profiles and their saves are deleted.

You cannot delete every profile: at least one must stay.

**Undo.** Before it deletes a profile, Kefir Hub always puts a copy of the profile and of its saves in the [[Trash]]. If the copy fails, nothing is deleted. The copy stays there for 30 days, or until the memory card is low on space. To get the profile back:

1. Open [[Tools]] → [[Tools]] → [[Trash]], press **A** on the row [[User profile and its saves]] and choose [[Restore]].
2. Restore the profile in [[Users]] → [[Manage Backups]].
3. Restore the saves in [[Saves]].

<!-- draft v0.14.899
- On Nintendo Switch 1, restore the saves in [[Games and Saves]], tab [[Backups]] (the [[Saves]] tile is now part of it)
-->

If you skipped a backup, the confirmation box still warns that the profile cannot be restored. The copy in the [[Trash]] is made in this case too.

### Unlink a Nintendo Account

[[Unlink Nintendo Account]] first offers [[Back up all profiles]] or [[Without backup]]. The backup keeps the Nintendo Account link, so a restore undoes the unlink. Kefir Hub also keeps a copy in `/config/kefir/account_link_rollback/`.

If a profile shows [[Link status unavailable]], Kefir Hub cannot read its link and does not link it again. Unlink this profile first, then link it.

If you choose [[Link to OpenPak]] on a profile that still has a Nintendo Account link, Kefir Hub offers [[Unlink and reboot]]. After the restart it asks at once: [[Link to OpenPak]] or [[Later]].

<!-- draft v0.14.885: when the sign-in screen ran to its end and the console then refuses the link, the error box says [[Failed to link Nintendo Account.]] with the error code, not that the sign-in could not be opened -->
<!-- draft v0.14.954: [[Unlink and reboot]] is offered every time the console refuses the link with error 2124-0130, also for a profile that the console reports as not linked to a Nintendo Account but that still has an account link (for example left by an offline link). The message is [[The profile %s already has an account link (to a Nintendo Account, or one left from before), so it cannot be linked to OpenPak yet. Kefir Hub removes it now and restarts the console. After the restart it offers to link the profile to OpenPak.]] -->
<!-- draft v0.14.954: error 2124-0130 without a network account on the profile still shows the error box only -->
<!-- draft v0.14.959: when the sign-in worked and the console's account service then refuses the link (an error of module 2124, for example 2124-3121), the error box also says [[Try this: create a new user profile (Users → Create user) and link the new profile.]] Tell the reader: create a new profile with [[Create user]] and link the new one. It is a suggestion; it does not always help -->
<!-- draft v0.14.959: when a download of a cheats pack, a translation or a Kefir Hub update fails, the error box now names the cause where it knows it (no server address found, the server did not answer) -->

<!-- shot: users-delete-hold | Hold-to-confirm dialog for deleting one user -->

## Link profiles to a Nintendo Account offline
Some games refuse to start unless the profile is linked to a Nintendo Account. They only check that a link
exists. Kefir Hub can create such a link without internet, using accounts built into Kefir Hub ("donors").

What happens:

- Every profile with [[Not linked]] gets a link. Each one gets a different donor. Profiles that are already
  linked are not changed.
- Game saves are not deleted or changed.
- The console reboots right after linking.
- Before writing, Kefir Hub copies the link files it replaces to `/config/kefir/account_link_rollback/`.

Steps:

1. Press **A** and choose [[Link Nintendo Account]].
The launch offer to link unlinked profiles never comes on sysMMC. [[Link Nintendo Account]] on sysMMC first warns: a donor account on the original system gets the console banned as soon as sysMMC goes online; [[Back]] is the default, [[Link anyway]] goes on.
2. Confirm with [[Link and reboot]].
3. After the reboot, the profiles show [[Linked]].

<!-- shot: users-link-confirm | Confirmation dialog for Link Nintendo Account with Link and reboot button -->

!!! danger
    Use this only on emuMMC (emuNAND) that is isolated from Nintendo servers. A donor link carries a ban risk;
    it works only because the console does not talk to Nintendo servers.
    The donor link is not your Nintendo Account. The same donor accounts are built into every copy of Kefir Hub.

## Remove a Nintendo Account link
1. Mark the linked profiles to unlink with **X**. With nothing marked, only the profile under the cursor is unlinked.
2. Press **A**, choose [[Unlink Nintendo Account]]. Kefir Hub offers to back up all profiles first: choose [[Backup all accounts]] or [[Skip]].
   Then confirm with [[Unlink and reboot]].
3. The console reboots.

This removes any link, including a real Nintendo Account, not only donor links.

If you unlinked a real Nintendo Account on emuMMC, link the profile again through [[Link Nintendo Account]] in
Kefir Hub, not through System Settings.

## The link reminder at startup
When Kefir Hub starts on the emuMMC and at least one profile is [[Not linked]], it offers to link them:

- [[Link and reboot]] links all unlinked profiles, as described above, and restarts the console.
- [[Link through OpenPak]] does not link the profiles by itself. It opens [[Users]] with the list of console profiles and OpenPak accounts. There you create an account or sign in, and link each profile. See [Kefir settings](kefir-settings.md#openpak).
- [[Later]] opens a window with two buttons. [[Close]] closes the reminder until the next start of Kefir Hub. [[Don't remind again]] turns it off. You can still link profiles in [[Users]].

The reminder is not shown when Kefir Hub runs over a suspended game in applet mode, or when an unfinished profile
restore is waiting (Kefir Hub shows the restore message instead).

There is no menu switch to turn the reminder back on. To do it, open `/config/kefir/config.ini` and set
`account_link_prompt_skip=0` in the `[config]` section.

<!-- shot: users-launch-reminder | Startup dialog "Some user profiles are not linked" with Later, Link through OpenPak, Link and reboot -->

## Back up and restore profiles & play hours
The [[CONSOLE MOVE]] part of [[Options]] copies every profile on the console together with the play hours
(the play time the HOME Menu and activity log show). The main use is moving to another console, see
[Console Transfer](console-transfer.md#move-profiles-and-play-hours). You can also use it as a backup of this
console.

### Back up
1. Press **A**, choose [[Backup profiles & play hours]], confirm with [[Backup]].
2. Kefir Hub copies the profiles and play hours to `/config/kefir/nand_transfer/` as a `.kefir-nand.zip` file.
3. If the system is using one of these files at that moment, the console restarts into TegraExplorer by itself,
   copies them there, and returns to hekate. Start Kefir again and open Kefir Hub: it reports that the dump is done.
   If TegraExplorer did not finish the dump, Kefir Hub offers [[Later]], [[Cancel operation]] and [[Retry]].
   Nothing restarts the console unless you choose [[Retry]].
   [[Later]] (or **B**) closes the message without rebooting. The unfinished dump stays on the card, and the
   message does not come back until Kefir Hub starts again. [[Cancel operation]] abandons this attempt: it removes
   the temporary folder, its scripts and reminders, and keeps every completed backup. [[Retry]] creates the target
   folder again and restarts TegraExplorer. If the folder cannot be prepared, Kefir Hub reports it and does not reboot.

   Completed backups and safety backups are kept. If cleanup fails, Kefir Hub shows an error.

### Restore
!!! warning
    Restore replaces **all** profiles on this console with the ones in the backup. With play hours, the play history
    of this console is replaced too. Make a SYSTEM backup in hekate first.

1. Press **A**, choose [[Restore profiles & play hours]].
2. Select a backup and press **A**.
3. Choose [[Profiles only]] or [[Profiles + play hours]]. A backup without play hours offers [[Restore profiles]].
4. Kefir Hub prepares the restore and shows what will happen. Press [[Launch TegraExplorer]].
5. The console restarts into TegraExplorer, writes the backup, and returns to hekate. Do not touch the console
   while TegraExplorer works.
6. Start Kefir again and open Kefir Hub. It shows whether the restore finished.

The restore goes to the system you run Kefir Hub from (emuMMC or sysMMC).
If the console does not boot afterwards, see [Undo a profiles restore](console-transfer.md#undo-a-profiles-restore).

<!-- shot: users-restore-mode-dialog | Restore dialog with Cancel, Profiles only, Profiles + play hours -->

### Manage backups
[[Manage Backups]] lists the backups in `/config/kefir/nand_transfer/`. Each row shows the name, date, number of
profiles and whether play hours are inside.

- **A** opens the backup: the profiles in it with names and avatars. **A** there restores it.
- **X** marks backups, **−** deletes the marked (or selected) backups after a confirmation.
- **+** opens a menu with the name of the backup: [[Open]], [[Restore]], [[Rename]], [[Send to another console]],
  [[Receive from another console]], [[Delete]], then [[Select All]] and [[Clear selection]].

<!-- shot: users-nand-library | Manage Backups list with two .kefir-nand.zip packs, one marked -->

## Options
| Option | What it does |
|---|---|
| [[Rename]] | Changes the profile name. |
| [[Change avatar]] | Picks a new avatar; takes effect after a reboot. |
| [[Create user]] | Opens the console's user creator. Up to 8 profiles. |
| [[Delete user]] | Deletes the selected or marked profiles and their game saves. |
| [[Link Nintendo Account]] | Links all unlinked profiles with built-in donors; reboots. |
| [[Unlink Nintendo Account]] | Removes the link from marked profiles, or from the profile under the cursor; reboots. |
| [[Backup profiles & play hours]] | Copies all profiles and play hours to the memory card. |
| [[Restore profiles & play hours]] | Writes a backup to this console through TegraExplorer. |
| [[Manage Backups]] | Lists, opens, renames, deletes and sends profile backups. |
| [[Receive from another console]] | Downloads backups from another console, see [Console Transfer](console-transfer.md). |
| [[Restore from another console]] | Downloads one backup from another console and restores it. |
| [[Layout]] | [[List]], [[Icon]] or [[Grid]]. Default: [[Grid]]. |

<!-- shot: users-options | Options sidebar of the Users screen: PROFILE, NINTENDO ACCOUNT, CONSOLE MOVE, VIEW -->

## Problems
**"Linking is unavailable in applet mode while a game is suspended".** Close the game, or start Kefir Hub as an
installed title, then try again.

**"Failed to link Nintendo Account."** Linking stops when a profile shows [[Link status unavailable]] or when there
are not enough unused donors for all unlinked profiles. Check `/config/kefir/log.txt` (lines starting with `[ACC]`).

**The new avatar does not show.** Reboot the console.

**"Cannot delete every user profile. Keep at least one."** Create another profile first, or delete fewer.

**"Could not start TegraExplorer".** Check that the memory card is writable and has free space. Hub must finish installing or updating the payload before launch. You can copy `TegraExplorer.bin` to `/bootloader/payloads/` yourself and try again.

**The console does not boot after a restore.** See [Undo a profiles restore](console-transfer.md#undo-a-profiles-restore).
