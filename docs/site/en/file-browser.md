# File Browser

Browse and manage files on the memory card, on USB drives and on network shares: copy, move, rename, delete,
pack and unpack ZIP archives, view images, read and edit text files, and open files in other apps.

**Where:** [[Tools]] → [[File Browser]]

<!-- shot: file-browser-list | File Browser in List layout inside /switch, header shows the path and 2 / 15 -->

<!-- draft
- The panel focus outline moves between docked sources and files, and between the two file panels.
- The focus outline moves between files and folders in the list and grid layouts.
-->

## Move around
The File Browser opens in the last folder you used on the memory card.

| Button | What it does |
|---|---|
| **A** | Open the folder or file |
| **B** | Go up one folder |
| **−** | Close the File Browser |
| hold **ZR** + **B** | Close the File Browser from any folder |
| **X** | Select the item and move to the next one |
| **Y** | Invert the selection |
| hold **R2** + **Y** | Select every item in the folder, or clear the selection when all are selected |
| **+** | [[File Options]] |
| hold **ZR** + **+** | [[Advanced Options]] |
| **L3** | Split the screen into two panes |

The first row of every folder is `..`. Press **A** on it to go up, like **B**.
At the top folder of the memory card, **B** opens the [list of sources](#switch-sources), or closes the
File Browser when the card is the only source.

The header shows the current path and the position in the list. When items are selected, it also shows
[[Selected]] with the count and their total size. Folders show how many files and folders they contain.

Some folders get a description next to their name:

- in `/atmosphere/contents/`, each title ID folder shows the game or system module name;
In `/atmosphere/contents/`, select title folders (or stand on one, or open one) and press **+** → [[Pack into romfs.bin]]. The Hub packs the `romfs` folder of each title into `romfs.bin`, one after another. The dialog and the free-space check are the same as in [Games](games.md#mods-folder).
- files and folders of the Kefir package (card root, `atmosphere/`, `bootloader/`, `config/`, `switch/` and others)
  show what they are for. The full list is on [What is on the microSD card](card-contents.md).

<!-- draft
- with more than the memory card, the list of [[Sources]] stands on the left: **Left** goes to it, **Right** goes back to the files; **L** and **R** turn the pages of the file list
- in the split screen: **L** opens or closes [[Sources]] over the active pane, **R** ([[Same folder]]) opens in the other pane the source and folder of the active pane
- at the top folder of any source, **B** moves the cursor to [[Sources]]; **B** in that list closes the File Browser. With only the memory card, **B** closes the File Browser at once, as before
- the side without the cursor fades back (no sheet over it): the files while the cursor is in [[Sources]], the list of [[Sources]] while it is in the files; no frame around a side
- the list of [[Sources]] gets a little narrower while the cursor is in the files (the files get the room) and widens again on return, with an animation
- in the narrow list a long name gets smaller text, and a drive that has no room for "free / total" shows the free size only
-->

## Open a file

In the list view a `.nro` row shows the app's own icon, as the grid view already did. Files without an icon keep the generic one.

Press **A** on a `.nro` to launch it. Press **+** → [[Install Forwarder]] to make a HOME Menu icon for it (see [Make a forwarder](#make-a-forwarder)).
**A** on a file does what fits the file type:

| File | What happens |
|---|---|
| `.nro` (homebrew) | Kefir Hub asks to launch it |
| `.nsp`, `.nsz`, `.xci`, `.xcz` (games) | Starts the install. See [Install from the memory card](install/sd-card.md) |
| `.png`, `.jpg`, `.jpeg`, `.bmp`, `.gif` | Opens the [image viewer](#view-images) |
| `.zip` | Opens the archive. See [Browse a ZIP archive](#browse-a-zip-archive) |
| text files (`.txt`, `.ini`, `.json`, `.log`, `.md` and others) | Asks: [[View as text]], [[Edit]] or [[Edit on PC / phone]]. See [Edit a text file](#edit-a-text-file) |
| any other file | Opens the list of apps that can open it, if there are any. See [Open a file in another app](#open-a-file-in-another-app) |

A folder with a firmware update (150 to 300 `.nca` files) asks [[Install firmware from this folder?]].
"Yes" opens the [Updater](updater.md), which validates and installs the firmware from that folder.

<!-- draft v0.14.914
- video files show a picture instead of the usual icon: the cover stored in the file, or a frame near 10 % of the length. Music files show their cover. A small mark in the corner says what the file is: play for video, a note for music. Files without a picture keep the usual icon.
- it works in [[List]] and [[Icon]], and in the window [[Choose a file]]. In the [[Icon]] layout the preview of a folder shows these pictures too.
- on network shares there are no such pictures: the Hub would have to read a part of every file.
- the music player shows the cover of the song.
-->
<!-- draft v0.14.919
- game files (`.nsp`, `.nsz`, `.xci`, `.xcz`, `.nup`, also the `.001` first part of a split one) show the icon of the game, on the microSD card and on USB drives, on both consoles
- it needs `/switch/prod.keys`; without the keys the usual icon stays. A DLC file has no icon of its own
-->
<!-- shot: file-browser-media | A folder with films: every file shows its picture and the play mark -->
<!-- shot: file-browser-music-player | The music player with the cover of the song -->

## Select several items
1. Press **X** on each item. The cursor moves to the next item.
2. Press **Y** to invert the selection.
3. Hold **ZR** and press **X** to select every item in the folder. Do it again to clear the selection.

<!-- draft
- a selected row is filled and has a bright bar at its left edge; there is no checkbox any more
- the same look in every list with X/Y select: games, homebrew, saves, users and their backups, Wi-Fi, the DBI install queue, game components, System Tools lists, ROM file lists
- icon grids keep the checkbox in the tile corner; the archive extract tree keeps its checkboxes
-->

Actions in [[File Options]] apply to the selected items. With nothing selected, they apply to the item under the cursor.

## Copy or move files
1. Select the files and folders, or put the cursor on one.
2. Press **+** and choose [[Copy]] or [[Cut]].
3. Go to the destination folder. It can be on another source, for example a USB drive, or in the other pane.
4. Press **+** and choose [[Paste]].
5. If a file with the same name is already there, Kefir Hub asks to [[Replace]] it.

Moving one item inside the same storage is instant. Everything else is copied with a progress window.

<!-- shot: file-browser-options | File Options panel, titled with the file name, with Paste, Cut, Copy, Rename visible -->

<!-- draft v0.14.954
- [[Cut]] then [[Paste]] of a folder into a place that already has a folder with that name now merges the two (before: an error). Files move one by one with a progress window; nothing is copied. Only on the microSD card and the console memory: USB and network drives keep the error. **B** cancels; what did not move stays where it was
- on a WebDAV server a move or rename onto an existing name now fails instead of overwriting what is there
- when a file of the same name is already there, the Hub asks [[Replace]] first, as for a copy
- a folder that stays because a file could not be moved keeps that file; the first error is shown
-->

<!-- draft
- in the split screen [[File Options]] has [[Copy to the other panel]] and [[Move to the other panel]] in place of [[Copy]] and [[Cut]]: one press, the items go straight into the folder that the other pane shows, no [[Paste]] step
- it takes the selected items, or the item under the cursor; an existing name asks [[Replace]] as before; [[Move to the other panel]] is grey for read-only files
- [[Copy]], [[Cut]] and [[Paste]] stay as they are with one pane
- a folder cannot be pasted into itself or into the folder it is already in: [[This is the source folder, or a folder inside it. Choose another folder.]]
- two copied items that would get the same Latin name on the microSD card (for example má and mạ): the paste stops at the second one with an error and does not overwrite the first
-->

## Delete files
1. Select the items, or put the cursor on one.
2. Press **+** and choose [[Delete]].
3. Kefir Hub asks [[Delete Selected files?]] Choose [[Yes]].

<!-- draft
- a folder on the memory card is deleted file by file: the box first counts the items ([[Scanning ]]), then the bar shows the share deleted and the time left
- **B** stops a delete after the current file; files already deleted stay deleted
- a big folder (tens of thousands of files, e.g. a game mod pack) takes minutes; the console stays usable meanwhile
- since 0.14.758 **+** has no [[Delete]] while the cursor is on `..` and nothing is ticked: there is nothing to delete
- since 0.14.791 a folder that looks empty but holds a name the console cannot read says so in a normal box and asks to delete it on a PC; without taking the card out: hekate, Tools, USB Tools, SD Card
-->

!!! warning
    Deleted files do not go to a recycle bin. They are gone.

## Rename a file or folder
1. Put the cursor on the item. Do not select anything.
2. Press **+** and choose [[Rename]].
3. Type the new name and confirm.

## Change the icon of a folder {#folder-icon}
<!-- draft v0.14.914
- cursor on a folder, **+** → [[Change icon]]. [[Remove icon]] shows the usual picture again (the option is there only when the folder has its own icon).
- the question [[Choose Icon Source]]: [[Local File]] or [[SteamGridDB]]. **B** goes back without a change.
- [[Local File]] opens [[Choose a file]]. A file can be: a picture (PNG, JPEG, BMP, GIF), an `.nro` (its icon), a video (a frame of it), a song (its cover). **+** there: [[Layout]], and [[Mount]] to take the file from a USB drive or a network share.
- a video opens paused near 10 % of its length, with [[Choose a frame for the icon]] at the top. **A** [[Take the frame]], **Y** [[Play]], **Left** / **Right** 5 seconds, **L** / **R** 1 minute, **ZL** / **ZR** [[One frame]], the left stick [[Scrub]].
- then the crop screen: move and zoom the picture, **A** [[Apply]]. SteamGridDB pictures go through it too.
- in the files the icon has a small mark of a folder in the corner, so that the folder does not look like a photo.
- icons lie in `/config/kefir/folder_icons/`. The Hub writes nothing into your folder, so a folder on a USB drive or on a network share can have an icon too.
- rename or move the folder in Kefir Hub: the icon goes with it. Do it on a PC: choose the icon again. Delete the folder: its icon goes too.
- the same option is in [Emulators](emulators.md) for a system and for a subfolder of games, and in [Homebrew](homebrew.md#folders) for its folders.
-->
<!-- shot: file-browser-folder-icon | The panel of a folder with Change icon and Remove icon; the folder has its own icon -->
<!-- shot: file-browser-icon-source | The question: Local File or SteamGridDB -->
<!-- shot: file-browser-icon-frame | A paused film with the line Choose a frame for the icon and the buttons -->

## Create a folder or file
1. Go to the folder where you want it.
2. Press **+** and choose [[Create Folder]]. For a file, choose [[Advanced]], then [[Create File]].
3. Type the name and confirm. You can type a path such as `games/new` to create several folders at once.

[[Create File]] makes an empty file.

<!-- draft
- names on the SD card: the console refuses or hides a file or folder whose name has other than Latin letters; its own file system does this, not Kefir Hub
- since 0.14.788 Kefir Hub writes such a name in Latin letters: `Українізація` becomes `Ukrainizatsiia`, `Pokémon` becomes `Pokemon`; a Japanese or Chinese character becomes its code (`u65e5`)
- this works for everything that writes to the card: new folders, renaming, copying, unpacking archives, downloads, MTP, FTP, the web page
- names already on the card do not change; give a file Latin letters before you copy it to the card on a PC
-->

<!-- draft
- New section "Create a folder named with a Title ID" (for mods and translations, e.g. under /atmosphere/contents or /kaihen/contents).
- Go to the parent folder, + > [[Advanced]] > [[Create folder with Title ID]] (also in picker mode).
- Switch 1 asks [[Installed Games]] or [[All games]]. All games adds games that have a ticket but are not installed; installed ones come first, the others are marked [[not installed]] and may show only the Title ID.
- Switch 2 has no question: it lists installed games.
- Choose a game; the folder (16 hex digits) is created in the current folder.
- List layout notes /kaihen, /kaihen/contents, /kaihen/layeredfs, and shows game names under Title ID folders in /kaihen/contents (as in /atmosphere/contents).
- since v0.14.783 a Title ID folder with no known name shows only its Title ID, on one line; earlier the Title ID was there twice.
-->

## Change how files are listed
Press **+** and choose [[View]].

| Option | What it does | Default |
|---|---|---|
| [[Layout]] | [[List]]: one row per item. [[Icon]]: picture thumbnails and folder previews | [[List]] |
| [[Sort]] | [[Alphabetical]] or [[Size]] | [[Alphabetical]] |
| [[Order]] | For [[Alphabetical]], [[Descending]] is A to Z and [[Ascending]] is Z to A. For [[Size]], [[Descending]] is largest first | [[Descending]] |
| [[Show Hidden]] | Show files and folders whose name starts with a dot | Off |
| [[Folders First]] | List folders before files | On |
| [[Hidden Last]] | Put hidden items at the end of the list | Off |

## Use two panes
1. Press **L3**. The screen splits; the new pane shows the same folder.
2. Press **Left** or **Right** on the **D-pad** to switch between the panes.
3. Each pane can show its own source. Copy in one pane, then paste in the other.
4. Press **L3** again to go back to one pane.

<!-- shot: file-browser-split | Split screen: microSD card on the left, USB drive on the right -->

<!-- draft
- step 1: the new pane opens the same source and the same folder as the first one, and gets the cursor
- the list of [[Sources]] is hidden in the split screen; **L** opens it over the active pane, **A** opens the chosen source in that pane, **L** or **B** closes the list
- step 3 changes: no "copy in one pane, paste in the other"; press **+** and choose [[Copy to the other panel]] or [[Move to the other panel]]
- **R** ([[Same folder]]) sends the other pane to the source and folder of the active pane
- a tap on a pane makes it active
-->

## Switch sources
The File Browser can show:

- the [[microSD card]];
- USB drives (FAT32, exFAT or NTFS) connected to the console;
- storage of a phone or camera connected over USB (shown as `MTP: <name>`);
- network shares you add: SMB, NFS (read-only), WebDAV, FTP or HTTP.

When you have more than the memory card, press **B** at the top folder of the card to see all sources, then press
**A** on one. Or press **+**, choose [[Sources]] and pick one under [[Mount]]. The current source is marked with a check mark.

<!-- draft
- when there is more than the memory card (a USB drive, a phone, a network location), the File Browser shows [[Sources]] on the left, about a quarter of the screen; the right side shows the files of the open source. With only the memory card the screen is as before
- each row: name, "free / total" space and a bar of the used space; a network source shows its protocol until it is opened, then its space when the server tells it (SMB, NFS); a long name scrolls
- the dot on a network source: green = connected, red = the last connection failed, grey = not tried yet
- the open source is marked; **Left** goes to the list, **A** opens a source, **Right** goes back to the files, **B** closes the File Browser
- the console album ([[Image System memory]], [[Image microSD card]]) is only in the list that you open with **L** in the split screen or with **+** → [[Sources]], not in the list that is always on the left
- **+** on the list: [[Mount USB drive]], [[Add network location]]; on a network source also [[Edit]], [[Rename]], [[Test Connection]], [[Properties]], [[Delete]]
- replaces "press **B** at the top folder to see all sources" and "pick one under [[Mount]]": **+** → [[Sources]] now moves the cursor to the list
-->
<!-- shot: file-browser-sources | List of sources on the left (microSD card, USB drive, a network source) with the cursor on the USB drive, files of the memory card on the right -->
<!-- shot: file-browser-split-sources | Split screen with the Sources list open over the active pane -->

### Open a USB drive
1. Connect the drive.
2. Press **+**, choose [[Sources]], then [[Mount USB drive]].

The drive opens at once. If MTP is running, Kefir Hub stops it: both use the same USB port.
A drive marked `[read-only]` is protected. Turn this off in [[Settings]] → [[Sources]] → [[USB storage read-only]].

<!-- draft v0.14.861, Switch 1:
- a drive with a GPT partition table shows every partition that is FAT32, exFAT or NTFS (before: only the first one)
- a drive that is pulled out during a copy gives an error; Kefir Hub does not hang
- a file that cannot be written to a read-only NTFS drive gives an error (before: it looked like a success)
- the free space of a drive larger than 2 TB is right
-->

<!-- draft
- New section "Install games from a phone" (like DBI): connect the phone to the console with a USB-C cable; on the phone pick USB mode "File transfer"
- Kefir Hub shows [[Phone connected]] with the storage name; [[Open in file browser]] opens the phone's storage (read-only); pick the NSP/NSZ/XCI and install it as from the card
- a USB drive or a phone opens in the folder last entered on it (kept by the device name); if that folder is gone, at the top folder
- the phone does not appear while the console's own MTP to a PC is running (same USB port)
-->
<!-- shot: file-browser-phone-connected | "Phone connected" box after plugging in an Android phone -->

### Install games from a phone
1. Connect the phone to the console with a USB-C cable.
2. On the phone, choose the USB mode **File transfer**.
3. In the [[Phone connected]] box, choose [[Open in file browser]].
4. Find the game file and install it.

<!-- draft
- a phone on a USB-C to USB-C cable can give power to the console; before, the Hub took it for a PC and started its MTP server ("waiting for a PC"); now the Hub checks its own USB host bus and, when the device that gives power is on that bus, does not start the MTP server
- if that device shows no files (a phone in "charge only" mode), about 2 seconds after the cable goes in the Hub shows the notification [[A USB device gives power to the console but shows no files. If it is a phone, unlock it and choose "File transfer" in its USB notification.]]; the user chooses "File transfer" in the phone's USB notification, then the Hub shows [[Phone connected]]
- a phone that stays plugged in is opened again after the Hub restarts (before, the cable had to be pulled out and plugged in again)
- a phone plugged into a console that is awake: the console gives power to the phone, and the phone shows no data and no USB notification (measured: 4 plug-ins of 4); after about 5 seconds the Hub shows the notification [[The console gives power to a USB device, and the device shows no data. If it is a phone: put the console to sleep and wake it, with the cable left in.]]
- what works (3 of 3): press the power button to put the console to sleep, wake it with the cable left in; or plug the cable into a sleeping console and wake it. Then the phone gives the power, shows its USB notification, and the Hub shows [[Phone connected]] once "File transfer" is chosen
- a phone that locks, or leaves "File transfer" mode, takes its files away with the cable in (measured: about 2.5 minutes after the last touch); after about 2 seconds, when no transfer runs, the Hub closes the phone and shows the notification [[The phone no longer shows its files. Unlock the phone and choose "File transfer" in its USB notification.]]; when the phone shows files again the Hub shows [[Phone connected]] again
-->
<!-- shot: file-browser-phone-no-files | notification "A USB device gives power to the console but shows no files..." after plugging in a phone in charge-only mode (console only: needs a real phone) -->

### Add a network share
1. Press **+** → [[Sources]] → [[Add network location]] (or [[Settings]] → [[Sources]] → [[+ Add network location]]).
2. Choose the protocol. The source is created at once with the protocol as its name (such as `WebDAV`, `WebDAV (2)`) and its settings page opens: [[Name]], [[Protocol]], the address fields ([[Server URL]] for WebDAV/HTTP/NFS, [[Server IP / Hostname]] + [[Share Name]] for SMB, [[Server IP / Hostname]] + [[Port]] for FTP), [[Username]], [[Password]], [[Test Connection]]. Every field asks how to type: [[Manual (Keyboard)]] or [[From Phone / PC]]. [[Server URL]] starts empty and shows an example of the address for the protocol (WebDAV `[https://example.com/dav](https://example.com/dav)`, HTTP `[http://192.168.1.10:8080/](http://192.168.1.10:8080/)`, NFS `nfs://192.168.1.10/export`).
3. Press **B** to return to the File Browser. The new source is in the list of sources and in [[Mount]].

Typing from a phone or PC gives three choices: [[Back]], [[Manual (Keyboard)]], [[From Phone / PC]] (press **B** for Back). The wait screen shows the console IP address (for example `192.168.50.69/input`) and a QR code opening that address. Pressing **B** on the wait screen closes it at once. The browser page is in the Hub language, hides a password while you type it, and says when the text arrived.

[[Test Connection]] reports why it failed: [[The server refused the login. Check the username and password.]] or [[Could not reach the server. Check the address and that the server is on.]]

At the list of sources, **+** has [[Edit]], [[Rename]], [[Test Connection]], [[Properties]] and [[Delete]] for the share under
the cursor. In [[Settings]] → [[Sources]], press **+** ([[Options]]) → [[Connect]] to open the File Browser on that source for any protocol. The same settings are in [[Settings]] → [[Sources]], see [Settings](settings.md).

Network sources in the File Browser show their name in the title (`FTP:/`), not the internal mount name, and keep the source name when walking up out of a folder. On FTP, files show their real size, [[Delete]], [[Rename]] and [[Create Folder]] work (removing a folder removes it with everything inside; [[Create File]] makes no file as an empty file cannot be uploaded), and a date is shown only when the server gives one. Cut and paste inside a share moves items, and pasting onto an existing name asks [[Replace]]. NFS is read-only. SMB connects to port 445 only (no port field). An archive on an HTTP server opens only when the server supports byte ranges (nginx and Apache do; a quick `python -m http.server` does not). A `.zip` opens as a folder on the memory card and on network shares (not on USB drives), and [[Restore save data]] is offered for a `.zip`. [[Extract selection]] in an archive is offered only when the `.zip` lives on the memory card; an archive on a network share can be browsed and its files viewed, but not extracted onto the card (copy the `.zip` to the card first).

Windows with a QR code (typing from a phone or PC, Web Sharing Server, Console Transfer, SteamGridDB API key) show the console's IP address (for example `192.168.50.69/input`), the same address the QR code opens.

<!-- shot: file-browser-add-source | Source settings page of a network source: Name, Protocol, Server IP / Hostname, Share Name, Username, Password, Test Connection -->
<!-- shot: file-browser-remote-input | Wait screen for typing from a phone: QR code, the console IP address, "Press B to cancel" -->
<!-- shot: file-browser-network-list | File Browser on an FTP source: title FTP:/ and a list of folders and files with real sizes -->

## Browse a ZIP archive
1. Press **A** on a `.zip` file. If an app can also open it (for example an emulator), choose [[Browse archive]].
2. Move inside the archive like in a folder. You cannot change files inside it.
3. To copy something out: select it, press **+** and choose [[Extract selection]]. The files go to the folder
   where the `.zip` file is.
4. Press **B** at the top folder of the archive to leave it.

<!-- draft
- since v0.14.784 a file larger than the console's memory opens inside a ZIP: copy it out, install a game from it, take it over MTP; earlier Kefir Hub could close
- a damaged file in a ZIP gives an error; earlier it was copied without a message, with a part missing
- a copy that fails or is stopped leaves no unfinished file on the microSD card
-->

## Unpack an archive {#unpack-a-zip-archive}
ZIP, RAR, 7z, TAR and compressed `.tar.gz`/`.tar.xz`/`.tar.bz2` archives unpack the same way. A single `.gz`, `.xz` or
`.bz2` file unpacks into one file named without that extension.

1. Select one or more archives, or put the cursor on one.
2. Press **+** and choose [[Extract]].
3. Choose where:
    - [[Extract here]]: into the current folder;
    - [[Extract to root]]: into the top folder of this storage. Kefir Hub asks to confirm;
    - [[Extract to...]]: type the folder path.

<!-- draft
- the box shows the name of each file as it is written; the bar moves by the part of the archive read
- **B**, then [[Yes]] to [[Are you sure you wish to cancel?]]: the box shows [[Cancellation requested.]] and closes when the current file is done; then [[Extraction cancelled. Delete the files already extracted?]]: [[Delete]] removes what this archive added (new files and folders in the destination; files added inside a folder that was already there stay), [[Keep]] leaves them
- a big ZIP (several GB, tens of thousands of files, e.g. a game mod pack) unpacks fine; copy the one .zip to the card (MTP or FTP) and unpack it here: much faster than copying the unpacked files
- new choice in step 3, second in the list: [[Extract to ]]<archive name>/ (one archive selected) or [[Extract to folders named after the archives]] (several): each archive goes into a new folder with its name, in the current folder
- files that are already in the destination: at the first one a list opens, [[Some files are already there]] with [[Replace all]], [[Replace older files only]] (only when the file on the card is older than the one in the archive) and [[Keep the files that are there]]; **B** = keep. The unpack does not stop: new files go on being written while the list is open, the files that are there wait. After the answer they are written as chosen (a second, shorter pass over the archive). When the archive is done before the answer, the box shows [[Waiting for your answer]]
- a microSD bundle (`.kefir-sd.tar`, from DBI Backend Qt) unpacked here keeps its install rules: nothing goes into `Nintendo/`, `emuMMC/` or `bootloader/`, and a game save that is already on the card is never replaced
- (v0.14.954) an archive that writes into a protected system folder (for example `/bootloader/res`) stops with [[The archive writes into a protected folder. To extract it anyway, turn on "Ignore read only" in Options → Advanced.]]; the files written before the stop stay
-->

## Pack files into a ZIP archive
1. Select the files and folders.
2. Press **+** and choose [[Compress to zip]].
3. Choose [[Compress]] to create the archive in the current folder, or [[Compress to...]] to type another path.

## View images
Press **A** on an image. All images in the folder open in the viewer.

| Button | What it does |
|---|---|
| **Left** / **Right** | Previous / next image |
| hold **ZL** + **Up** / **Down** | Zoom in / out |
| **L** / **R** | Rotate |
| **A** | [[Fit Image]]: reset zoom |
| **ZR** | [[Full Screen]] |
| **X** / **Y** | Select the image / invert the selection |
| **+** | [[Create Switch Theme]] (Switch 1), [[Compress to zip]], [[Delete]] |
| **B** | Close the viewer |

[[Create Switch Theme]] turns the image into a HOME Menu theme, see [Themes](themes.md).

<!-- shot: file-browser-image-viewer | Image viewer showing a screenshot, footer with Fit Image, Rotate, Prev / Next Image -->

## Edit a text file
Text files up to 4 MB on writable storage can be edited. Bigger or read-only files open for viewing only.

**Viewing:**

| Button | What it does |
|---|---|
| **L** / **R** | One page up / down |
| **ZL** / **ZR** | Ten pages up / down |
| left / right stick | Scroll |
| hold **L** + right stick | Zoom |
| **A** | [[Edit]] |
| **B** | Close |

**Editing:**

1. Press **A** to start editing. Move to a line.
2. Press **A** ([[Edit line]]) to change the line with the keyboard.
3. Press **Y** ([[Toggle]]) on a line like `enabled = true` to switch the value between true and false.
4. Press **X** ([[Actions]]) for line actions: [[Select range]], [[Copy]], [[Cut]], [[Paste below]],
   [[Paste from PC / phone]], [[Delete]], [[Insert line below]], [[Join with next line]], [[Undo]], [[Redo]].
   In `.ini` files you also get [[Comment]] and [[Uncomment]].
5. Press **+** and choose [[Save]].
6. Press **B** to stop editing. With unsaved changes, Kefir Hub asks [[Unsaved changes]]: [[Save]], [[Discard]]
   or [[Cancel]].

**+** while editing also has [[Undo]], [[Redo]] (up to 32 steps) and [[Go to line]].

### Edit on a PC or phone
1. Choose [[Edit on PC / phone]] when you open the file, or from **+** while editing.
2. Scan the QR code with a phone, or open the address on a PC on the same Wi-Fi.
3. Edit the text in the browser and save it there. It is written to the file on the console.

<!-- shot: file-browser-text-edit | Text editor in edit mode on an .ini file, one line highlighted, footer with Edit line, Toggle, Actions -->

<!-- draft v0.14.679: search in a text file (not in a file over 4 MB, which opens read-only in pages): Y [[Search]] asks for the words
on the keyboard (case does not matter for ASCII) and goes to the first line that holds them, framed; X [[Next match]]; the options (+) hold
[[Search]], [[Next match]] and [[Previous match]], also while editing (Y and X are Toggle and Actions there); the sub heading shows the words and "3 / 12"
(lines that hold them). Search wraps round the file. [[Not found]] when no line holds the words.
A line over 500 characters is not edited on the keyboard (it would cut the end): [[The keyboard can't edit this line]]; use [[Edit on PC / phone]].
A file with both CR LF and LF line breaks keeps each break as it was when saved (before, all became one kind).
New text extensions: .jsonc, .diz, .cht, .pchtxt, .ssa. -->

## Open a file in another app
Kefir Hub knows which installed apps can open which files: emulator cores, media players and others.

- **Game ROMs:** keep them in a folder named after the system, for example `/roms/snes/` or `/roms/segacd/`.
  Kefir Hub offers only cores that support that system and the file type.
- **Other files:** apps that open a file type anywhere, such as media players, are offered in every folder.

Press **A** on the file and choose the app in the list. The app starts with that file.

<!-- draft v0.14.641: a video or audio file with no player installed on Switch 1: Kefir Hub asks to open the App Store
and searches it for SwitchWave. Switch 2: no other app is needed. A on a file on the microSD card plays it in Kefir Hub.
Music (MP3, FLAC, WAV, OGG, OGA, DSF, DFF, M4A, M4B, AAC, ALAC, Opus): A pause, left/right jump 10 s, L/R previous/next
song of the folder, B back. Video (MP4, MKV, AVI, MOV, M4V, WEBM, TS, MPG, VOB, FLV, WMV): full screen, A pause,
left/right jump 10 s, B back. Video is decoded on the CPU; no subtitles, sound track choice, library or playlists. -->

<!-- draft v0.14.698: Switch 2 video player, the look and the controls of KaiVideo (MIT).
Supported files: MP4, MKV, AVI, MOV, M4V, WEBM, TS, M2TS, MPG, VOB, FLV, WMV, 3GP, OGV.
Bottom bar (any button, or a tap on the picture; hides after 4 s, always shown while paused; [[Hide]] hides it): pause/play
icon, file name, buttons [[Playback]] / [[Audio]] / [[CC]], time "position / length", progress bar with chapter ticks,
a row of button hints. Round x at the top left (or B) goes back; B first closes an open list. Tap the bar to jump.
Lists (panel over the picture): [[Audio]] = sound tracks (X); [[CC]] = subtitle tracks and [[Off]] (Y); text subtitles
only (SubRip, ASS, mov_text, WebVTT) and an .srt with the file name next to the video; no picture subtitles (PGS, DVD).
[[Playback]] (+) = chapters, [[Speed]] 0.5-2.0x (the pitch moves with it), [[Volume]] 0-200 %, [[Picture]]
([[Fit]] / [[Fill]] / [[Original]]), [[Audio delay]], [[Subtitle delay]]. In a list: up/down choose, left/right change, A picks, B closes.
Controls: A pause/play; D-pad left/right jump 5 s, repeating while held; left stick X: smooth scrub (faster with more tilt,
the target time shows on the bar, the jump happens on release); L/R minus/plus 1 minute; ZL back to the start;
D-pad up/down volume (a slider shows); right stick up/down screen brightness (a slider shows; the player gives the
setting back when it closes; if the console does not take it, the screen is darkened with a black layer); X audio list,
Y [[CC]] list, + [[Playback]] list, - hide the bar. [[Buffering...]] shows when the data runs dry.
v0.14.699: the player remembers the place of each video (/config/kefir/video_resume.txt, the last 500, keyed by the full path with its mount) and continues 3 s before it; a video watched to more than 95 % starts from the beginning. Switch 2: in the file list a thin progress strip under the name of a video that was started.
v0.14.700: A on a video in a network folder (SMB, WebDAV, FTP, NFS) or on a USB drive also plays it; the player reads ahead up to 20 s and shows [[Buffering...]] when the link is too slow. -->

<!-- draft v0.14.703-707: the video player is also on Switch 1 (same look and controls as on Switch 2, resume position, progress strip in the file list).
A on a video file on the microSD card, a network folder or a USB drive opens it in Kefir Hub; [[Play with NXMP]] stays in the + list (shown only when NXMP is installed).
Switch 1 decodes with the hardware (H.264, H.265, VP8, VP9, MPEG-1/2/4, VC-1, WMV3), the GPU draws the picture; every other codec (older WMV, MS-MPEG4, H.263, FLV, AV1) is decoded on the CPU, and a file that the hardware cannot play (a profile it lacks, repeated errors) continues in software from the same place. Music files (MP3, FLAC, ...) play in Kefir Hub on Switch 1 as well.
Launched from the Album (applet mode) the player keeps smaller buffers because an applet has little memory: a very large file may stutter there; start Kefir Hub from a game or the HOME icon for those. -->

<!-- draft v0.14.862:
- a jump in a .ts, .m2ts, .mpg or .vob video starts at a whole picture (before: the picture stood still for up to several seconds)
- Switch 2: a video filmed with an upright phone is shown upright; the colours of HD videos are right (before: slightly wrong)
-->

<!-- draft v0.14.874, Switch 2:
- the console's own video decoder now plays H.264, VP8, VP9 (up to 1920x1080, 60 fps) and AV1 (up to 3840x2160), 8-bit; the picture has its full size (before: the CPU decoded everything and the picture was cut down to 1280x720)
- HEVC (H.265), 10-bit, interlaced and larger H.264/VP9 videos are still decoded on the CPU, 1280x720 at most
- when the decoder cannot play a file, the CPU goes on from the same place by itself
-->

For video and audio files, **+** also has [[Play with NXMP]]. If NXMP is not installed, Kefir Hub offers to open the
App Store.

<!-- draft
- [[Play with NXMP]] is hidden on Switch 2, and on Switch 1 when NXMP is not on the card (no App Store offer any more)
- in the **+** list the play entry for video and audio files is now the first one, before install, edit and file operations
- Switch 2 only: [[Properties]] of a video or audio file on the SD card also shows [[Container]], [[Duration]], [[Bitrate]], one [[Video]] line per video stream (codec and profile, size, frame rate), one [[Audio]] line per audio stream (codec, sample rate, channels, language) and the number of [[Subtitles]] streams; only the first 5 MB of the file are read
-->

!!! tip
    You can add your own rules. Put an `.ini` file in `/config/kefir/assoc/`, named after the app's `.nro`
    (for example `mgba.ini` for `mgba.nro`), with `supported_extensions=` (for example `smc|sfc`) and, for emulators,
    `database=` (the system name). `path=` is needed only when the `.nro` has another name or place. The app must be
    on the memory card.

## Make a forwarder
A forwarder is a HOME Menu icon that starts an app, or an emulator with one game.

1. Put the cursor on a `.nro` file, or on a ROM that an emulator can open. Do not select anything.
2. Press **+** and choose [[Install Forwarder]].
3. For a ROM, choose the emulator. The forwarder editor opens with the game name and, if you have RetroArch
   thumbnails, the box art. [[Include platform in title]] adds the system name to the title.
4. Choose [[Create Forwarder]].

Installing must be turned on, and a forwarder is installed like a game. See
[Add an app to the HOME Menu](homebrew.md#add-an-app-to-the-home-menu-forwarder) for the warning and the options.

If no emulator is offered, Kefir Hub explains why: the folder is not named after a system, or no installed core
supports the file type.

## Other actions
These appear in **+** or **+** → [[Advanced]] when they fit the item under the cursor. The title of the menu is the name of that item.

| Action | What it does | See |
|---|---|---|
| [[Install]], [[Install all from folder]] | Install the selected games, or every game in the selected folders | [Install from the memory card](install/sd-card.md) |
| [[Restore save data]] | Restore a save backup file or folder to the console | [Saves](saves.md) |
| [[Launch payload]] | Reboot the console into a `.bin` payload through Hekate | |
| [[Mount]], [[Unmount]] | Share the current folder with a PC over MTP, FTP or a browser | [Sharing](sharing.md) |
| [[StartWebServer]] | Share the current folder through the built-in web server | [Sharing](sharing.md) |
| [[Upload to network location]] | Copy the selected files to one of your network shares | |
| [[Hash]] | Show the [[CRC32]], [[MD5]], [[SHA1]] or [[SHA256]] checksum of a file | |
| [[View as hex]] | Show the raw bytes of any file, 16 per row with their offset; read only | |
| [[View Image]] | Open the image in the viewer | |
| [[Create Switch Theme]] | Make a HOME Menu theme from the image | [Themes](themes.md) |
| [[Add to Homebrew Search Paths]] | List the apps in this folder on the [[Homebrew]] tab | [Homebrew](homebrew.md#add-a-search-folder) |
| [[Ignore read only]] | Allow changing files that are marked read-only. Default: Off | |

<!-- draft
- v0.14.991: the Hub only reads SMB and NFS network locations. An SMB folder in the File Browser now shows as read-only, like NFS. [[Upload to network location]] and a dump to a network location answer [[Kefir Hub cannot write to SMB or NFS locations. Choose an FTP or WebDAV location.]]
-->

!!! warning
    [[Launch payload]] reboots the console at once after you confirm [[Reboot]]. Save your game first.

Before launching TegraExplorer, Kefir Hub compares the memory-card payload with its bundled copy. It installs the bundled copy if the file is missing, or updates an older version. An equal or newer version on the card stays unchanged. If installation fails, Hub does not launch it. When you select a TegraExplorer `.bin`, Hub applies this version check to the selected file. Other payloads launch unchanged.

## Pick a folder for another feature
Some features ask you to choose a folder, for example a manual firmware install in the [Updater](updater.md) or
[[Choose Folder...]] in [Console Transfer](console-transfer.md). The File Browser then opens in picker mode with its
own title.

1. Go to the folder.
2. Press **A** on the top row, [[Select current folder]]. Pressing **A** on any file in the folder does the same.
   **A** on a `.zip` file picks the archive itself, for example a firmware archive.
3. Confirm with [[Select]].

In picker mode, **+** has [[Create Folder]] and [[Close picker]]. Selecting with **X** and **Y** is off.

<!-- shot: file-browser-picker | Folder picker with "Select current folder" as the first row -->

<!-- draft v0.14.938:
- The whole /Nintendo folder on the memory card is now protected, like /switch: [[Delete]] and [[Rename]] are grey for it, and so is moving it. Directly inside /Nintendo, [[Paste]] and [[Create Folder]] are grey too. /Nintendo/Album is not protected. [[Ignore read only]] in [[Advanced Options]] removes the protection. MTP, FTP and the web page do not use this protection.
-->

## Problems
<!-- draft v0.14.994: [[Delete]] or [[Rename]] under /atmosphere/contents (or of /atmosphere itself) can fail:
the console keeps those files open while the system module or mod runs. The message says so. Turn the module off and
restart, or change the folder on a PC (card reader or the hekate USB mode). A restart alone does not help. -->
**[[Paste]], [[Delete]] or [[Rename]] is grey.** The folder or file is read-only. Check the source: NFS shares, ZIP
archives and protected USB drives cannot be changed. For files marked read-only on the memory card, turn on
[[Ignore read only]] in [[Advanced Options]].

**[[Failed to connect to network storage!]]** The server cannot be reached. Check that it is on and on the same
network, then run [[Test Connection]].

**[[Failed to list network storage!]]** The server answers but the folder cannot be read. Check the username, the
password and the share name in **+** → [[Edit]].

**"No USB drive found."** Check that the drive has power and is formatted as FAT32, exFAT or NTFS. If the message
says USB storage is turned off, turn on [[Settings]] → [[Sources]] → [[USB storage]].

**[[Failed to open archive!]]** The `.zip` file is damaged or not a ZIP archive.
