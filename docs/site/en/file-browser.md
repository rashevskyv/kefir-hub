# File Browser

Browse and manage files on the memory card, on USB drives and on network shares: copy, move, rename, delete,
pack and unpack ZIP archives, view images, read and edit text files, and open files in other apps.

**Where:** [[Tools]] → [[File Browser]]

<!-- shot: file-browser-list | File Browser in List layout inside /switch, header shows the path and 2 / 15 -->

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
| hold **ZR** + **Y** | Select every item in the folder, or clear the selection when all are selected |
| **L** / **R** | Turn the pages of the list. In the split screen they do something else, see below |
| **+** | [[File Options]] |
| hold **ZR** + **+** | [[Advanced Options]] |
| **L3** | Split the screen into two panes |

The first row of every folder is `..`. Press **A** on it to go up, like **B**.

**B** at the top folder of a source does this:

- When only the memory card is available, it closes the File Browser.
- When there are more sources, it moves the cursor to the [[Sources]] list. Press **B** there to close the File Browser.

The header shows the current path and the position in the list. When items are selected, it also shows
[[Selected]] with the count and their total size. Folders show how many files and folders they contain.

When more than the memory card is available, the [[Sources]] list stands on the left. Press **Left** to go to it, and press **Right** to go back to the files.

In the split screen, **L** opens or closes [[Sources]] over the active pane. **R** ([[Same folder]]) opens the folder of the active pane in the other pane.

Some folders get a description next to their name:

- in `/atmosphere/contents/`, each title ID folder shows the game or system module name;
- files and folders of the Kefir package (card root, `atmosphere/`, `bootloader/`, `config/`, `switch/` and others)
  show what they are for. The full list is on [What is on the microSD card](card-contents.md).

In `/atmosphere/contents/`, you can pack mods. Select title folders (or stand on one, or open one) and press **+** → [[Pack into romfs.bin]]. Kefir Hub packs the `romfs` folder of each title into `romfs.bin`, one after another. The dialog and the free-space check are the same as in [Games](games.md#mods-folder).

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

## Select several items
1. Press **X** on each item. The cursor moves to the next item.
2. Press **Y** to invert the selection.
3. Hold **ZR** and press **X** to select every item in the folder. Do it again to clear the selection.

A selected row is filled and has a bright bar at its left edge, with no checkbox. Every list with **X**/**Y** selection uses this look: games, homebrew, saves, users and their backups, Wi-Fi, the DBI install queue, game components, System Tools lists, and ROM file lists. Icon grids keep the checkbox in the tile corner, and the archive extract tree keeps its checkboxes.

Actions in [[File Options]] apply to the selected items. With nothing selected, they apply to the item under the cursor.

## Copy or move files
1. Select the files and folders, or put the cursor on one.
2. Press **+** and choose [[Copy]] or [[Cut]].
3. Go to the destination folder. It can be on another source, for example a USB drive, or in the other pane.
4. Press **+** and choose [[Paste]].
5. If a file with the same name is already there, Kefir Hub asks to [[Replace]] it.

Moving one item inside the same storage is instant. Everything else is copied with a progress window.

<!-- shot: file-browser-options | File Options panel, titled with the file name, with Paste, Cut, Copy, Rename visible -->

In a single-pane view, [[Copy]], [[Cut]], and [[Paste]] stay as they are. You cannot paste a folder into itself or into the folder it is already in; Kefir Hub shows [[This is the source folder, or a folder inside it. Choose another folder.]].

In the split screen, [[File Options]] has [[Copy to the other panel]] and [[Move to the other panel]] in place of [[Copy]] and [[Cut]]. Choose one of them to send the selected items, or the item under the cursor, straight into the folder shown in the other pane without a [[Paste]] step. If a name already exists there, Kefir Hub asks to [[Replace]] it as before. [[Move to the other panel]] is grey for read-only files.

## Delete files
1. Select the items, or put the cursor on one.
2. Press **+** and choose [[Delete]].
3. Kefir Hub asks [[Delete Selected files?]] Choose [[Yes]].

A folder on the memory card is deleted file by file. The box first counts the items with [[Scanning ]], then the bar shows the share deleted and the time left. **B** stops a delete after the current file. Files already deleted stay deleted. A big folder with tens of thousands of files, such as a game mod pack, takes minutes. The console stays usable meanwhile.

!!! warning
    Deleted files do not go to a recycle bin. They are gone.

## Rename a file or folder
1. Put the cursor on the item. Do not select anything.
2. Press **+** and choose [[Rename]].
3. Type the new name and confirm.

## Create a folder or file
1. Go to the folder where you want it.
2. Press **+** and choose [[Create Folder]]. For a file, choose [[Advanced]], then [[Create File]].
3. Type the name and confirm. You can type a path such as `games/new` to create several folders at once.

[[Create File]] makes an empty file.

Create a folder named with a Title ID for mods and translations, such as under `/atmosphere/contents` or `/kaihen/contents`.

1. Go to the parent folder.
2. Press **+**, choose [[Advanced]], then choose [[Create folder with Title ID]]. This also works in picker mode.
3. On Switch 1, choose [[Installed Games]] or [[All games]]. [[All games]] adds games that have a ticket but are not installed; installed games come first, and uninstalled ones are marked [[not installed]] and may show only the Title ID. Switch 2 does not ask this question and lists installed games.
4. Choose a game. The app creates the folder (16 hex digits) in the current folder.

The list layout covers `/kaihen`, `/kaihen/contents`, and `/kaihen/layeredfs`, and shows game names under Title ID folders in `/kaihen/contents` as it does in `/atmosphere/contents`.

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
1. Press **L3**. The screen splits; the new pane opens the same source and the same folder as the first pane and gets the cursor.
2. Press **Left** or **Right** on the **D-pad**, or tap a pane, to switch between the panes.
3. The list of [[Sources]] is hidden in the split screen. Press **L** to open it over the active pane, press **A** to open the chosen source in that pane, and press **L** or **B** to close the list.
4. Press **R** ([[Same folder]]) to send the other pane to the source and folder of the active pane.
5. To transfer items, press **+** and choose [[Copy to the other panel]] or [[Move to the other panel]].
6. Press **L3** again to go back to one pane.

<!-- shot: file-browser-split | Split screen: microSD card on the left, USB drive on the right -->

## Switch sources
The File Browser can show:

- the [[microSD card]];
- USB drives (FAT32, exFAT or NTFS) connected to the console;
- storage of a phone or camera connected over USB (shown as `MTP: <name>`), read-only;
- network shares you add: SMB, NFS (read-only), WebDAV, FTP or HTTP.

When there is more than the memory card, the list [[Sources]] is on the left, and the files of the open source are on the right. With only the memory card there is no list.

Each row shows the name, the free and the total space. A network source shows its protocol until you open it. The dot on a network source shows the connection: green is connected, red means that the last connection failed, grey means that it was not tried yet.

| Button | Action |
|---|---|
| **Left** | Go to the list of sources |
| **A** | Open the source under the cursor |
| **Right** | Go back to the files |
| **+** in the list | [[Mount USB drive]], [[Add network location]]. On a network source also [[Edit]], [[Rename]], [[Test Connection]], [[Properties]] and [[Delete]] |
| **B** | Close the File Browser |

You can also press **+** → [[Sources]]. In the split screen, **L** opens the list. Only this list has the album of the console: [[Image System memory]] and [[Image microSD card]].

<!-- shot: file-browser-sources | List of sources on the left (microSD card, USB drive, a network source) with the cursor on the USB drive, files of the memory card on the right -->
<!-- shot: file-browser-split-sources | Split screen with the Sources list open over the active pane -->

### Open a USB drive
1. Connect the drive.
2. Press **+**, choose [[Sources]], then [[Mount USB drive]].

The drive opens at once, in the folder where you were last time. If MTP is running, Kefir Hub stops it: both use the same USB port.
A drive marked `[read-only]` is protected. Turn this off in [[Settings]] → [[Sources]] → [[USB storage read-only]].

### Install games from a phone
1. Connect the phone to the console with a USB-C cable.
2. On the phone, choose the USB mode **File transfer**.
3. In the [[Phone connected]] box, choose [[Open in file browser]].
4. Find the game file and install it.

<!-- shot: file-browser-phone-connected | "Phone connected" box after plugging in an Android phone -->

If the phone does not appear:

- **Kefir Hub says that the device shows no files.** Unlock the phone. Open its USB notification and choose **File transfer**.
- **Kefir Hub says that the console gives power to the device.** Leave the cable in. Press the power button to put the console to sleep, then wake it. The phone then shows its USB notification: choose **File transfer**.
- **The phone was there and disappeared.** A locked phone hides its files after a few minutes. Unlock it and choose **File transfer** again.
- **MTP to a PC is running.** Turn it off: it uses the same USB port.

<!-- shot: file-browser-phone-no-files | notification "A USB device gives power to the console but shows no files..." after plugging in a phone in charge-only mode (console only: needs a real phone) -->

### Add a network share
1. Press **+** → [[Sources]] → [[Add network location]] (or [[Settings]] → [[Sources]] → [[+ Add network location]]).
2. Choose the protocol. The new source is named after it, for example `WebDAV`, and its settings open.
3. Fill in the address:
    - WebDAV, HTTP and NFS: [[Server URL]], for example `https://example.com/dav`, `http://192.168.1.10:8080/` or `nfs://192.168.1.10/export`.
    - SMB: [[Server IP / Hostname]] and [[Share Name]].
    - FTP: [[Server IP / Hostname]] and [[Port]].
4. Fill in [[Username]] and [[Password]] if the server needs them.
5. Select [[Test Connection]]. If it fails, the message says whether the server refused the login or did not answer.
6. Press **B** to return. The new source is in the list of sources and in [[Mount]].

For each field you can choose [[Manual (Keyboard)]] or [[From Phone / PC]]. With [[From Phone / PC]] the console shows a QR code and an address, for example `192.168.50.69/input`. Open it on the phone or the PC and type the text there. This is easier for long addresses and passwords.

<!-- shot: file-browser-add-source | Source settings page of a network source: Name, Protocol, Server IP / Hostname, Share Name, Username, Password, Test Connection -->
<!-- shot: file-browser-remote-input | Wait screen for typing from a phone: QR code, the console IP address, "Press B to cancel" -->

What works on a network source:

- You can copy, move, rename and delete files. NFS is read-only.
- On FTP you can create a folder, but not an empty file.
- SMB uses port 445 only.
- A `.zip` opens as a folder. On an HTTP server this needs byte ranges: nginx and Apache have them, `python -m http.server` does not.
- To unpack an archive from a network source, copy it to the memory card first.

The same settings are in [[Settings]] → [[Sources]], see [Settings](settings.md).

<!-- shot: file-browser-network-list | File Browser on an FTP source: a list of folders and files with real sizes -->

## Browse a ZIP archive
1. Press **A** on a `.zip` file. If an app can also open it (for example an emulator), choose [[Browse archive]].
2. Move inside the archive like in a folder. You cannot change files inside it.
3. To copy something out: select it, press **+** and choose [[Extract selection]]. The files go to the folder
   where the `.zip` file is.
4. Press **B** at the top folder of the archive to leave it.

## Unpack an archive {#unpack-a-zip-archive}
ZIP, RAR, 7z, TAR and compressed `.tar.gz`/`.tar.xz`/`.tar.bz2` archives unpack the same way. A single `.gz`, `.xz` or
`.bz2` file unpacks into one file named without that extension.

1. Select one or more archives, or put the cursor on one.
2. Press **+** and choose [[Extract]].
3. Choose where:
    - [[Extract here]]: into the current folder;
    - [[Extract to ]]<archive name>/ (one archive selected) or [[Extract to folders named after the archives]] (several): each archive goes into a new folder with its name, in the current folder;
    - [[Extract to root]]: into the top folder of this storage. Kefir Hub asks to confirm;
    - [[Extract to...]]: type the folder path.

The progress box shows the name of each file as it is written. The progress bar moves according to the portion of the archive that has been read. A large ZIP (several gigabytes and tens of thousands of files, such as a game mod pack) unpacks successfully; copy the single `.zip` file to the card using MTP or FTP and unpack it directly on the device, which is much faster than copying thousands of unpacked files individually.

If you press **B**, then choose [[Yes]] to [[Are you sure you wish to cancel?]], the box displays [[Cancellation requested.]] and closes once the current file finishes writing. It then asks: [[Extraction cancelled. Delete the files already extracted?]]. Choosing [[Delete]] removes everything added by this archive, including any new files and folders created in the destination (though any files added inside a folder that already existed beforehand remain). Choosing [[Keep]] leaves the extracted files in place.

When files already exist in the destination folder, the first collision triggers a list titled [[Some files are already there]] with three options: [[Replace all]], [[Replace older files only]] (available only when the file on the card is older than the one in the archive), and [[Keep the files that are there]]. Pressing **B** defaults to keeping the existing files. The unpacking process does not pause: new files continue to be written while the list is open, while conflicting files wait for your decision. Once you answer, the waiting files are written according to your choice during a second, shorter pass over the archive. If the archive finishes processing before you provide an answer, the box displays [[Waiting for your answer]].

Unpacking a microSD bundle (`.kefir-sd.tar`, obtained from DBI Backend Qt) preserves its installation rules: nothing is written into `Nintendo/`, `emuMMC/` or `bootloader/`, and any game save already present on the card is never replaced.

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
Text files up to 4 MB on writable storage can be edited. Bigger or read-only files open for viewing only. New text extensions: `.jsonc`, `.diz`, `.cht`, `.pchtxt`, `.ssa`. Files with both CR LF and LF line breaks keep each break as it was when saved. A line over 500 characters opens [[The keyboard can't edit this line]] instead of the keyboard; use [[Edit on PC / phone]].

**Viewing:**

| Button | What it does |
|---|---|
| **L** / **R** | One page up / down |
| **ZL** / **ZR** | Ten pages up / down |
| left / right stick | Scroll |
| hold **L** + right stick | Zoom |
| **Y** | [[Search]] (not in a file over 4 MB) |
| **X** | [[Next match]] |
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

**Searching:**

1. Press **Y** ([[Search]]) or choose [[Search]] from **+** (not in a file over 4 MB). Enter the words on the keyboard. Case does not matter for ASCII.
2. The view goes to the first line that holds the words, framed. The sub heading shows the words and the line count, such as `3 / 12`. Search wraps round the file.
3. Press **X** ([[Next match]]) while viewing, or choose [[Next match]] or [[Previous match]] from **+** (also while editing). If no line holds the words, Kefir Hub shows [[Not found]].

### Edit on a PC or phone
1. Choose [[Edit on PC / phone]] when you open the file, or from **+** while editing.
2. Scan the QR code with a phone, or open the address on a PC on the same Wi-Fi.
3. Edit the text in the browser and save it there. It is written to the file on the console.

<!-- shot: file-browser-text-edit | Text editor in edit mode on an .ini file, one line highlighted, footer with Edit line, Toggle, Actions -->

## Open a file in another app
Kefir Hub knows which installed apps can open which files: emulator cores, media players and others.

- **Game ROMs:** keep them in a folder named after the system, for example `/roms/snes/` or `/roms/segacd/`.
  Kefir Hub offers only cores that support that system and the file type.
- **Other files:** apps that open a file type anywhere, such as media players, are offered in every folder.

Press **A** on the file and choose the app in the list. The app starts with that file.

Video and music need no other app. Kefir Hub plays them itself, on Switch 1 and on Switch 2:

- **Video:** press **A** on a video file on the memory card, in a network folder, on a USB drive or on a phone.
- **Music:** press **A** on a music file on the memory card.

For a media file that Kefir Hub cannot play, Switch 1 offers to open the App Store and install SwitchWave when no player is installed. Switch 2 says that it cannot play the file.

In the **+** menu, the play entry for video and music files is first. On Switch 1, [[Play with NXMP]] is there too when NXMP is on the memory card.

**Music player.** It plays MP3, FLAC, WAV, OGG, OGA, DSF, DFF, M4A, M4B, AAC, ALAC and Opus.

| Button | What it does |
|---|---|
| **A** | Pause or play |
| **D-pad** left / right | Jump 10 seconds back or forward |
| **L** / **R** | Previous or next song in the folder |
| **B** | Go back |

**Video player.** It plays MP4, MKV, AVI, MOV, M4V, WEBM, TS, M2TS, MPG, VOB, FLV, WMV, 3GP and OGV. The look and the controls come from KaiVideo (MIT).

| Button | What it does |
|---|---|
| **A** | Pause or play |
| **D-pad** left / right | Jump 5 seconds. Hold to repeat |
| **L** / **R** | Jump 1 minute back or forward |
| Left stick left / right | Move smoothly through the video. The bar shows the target time; the jump happens when you release the stick |
| **ZL** | Go back to the start |
| **D-pad** up / down | Volume |
| Right stick up / down | Screen brightness. The console gets its own brightness back when the player closes |
| **X** | [[Audio]]: choose the sound track |
| **Y** | [[CC]]: choose the subtitles, or [[Off]] |
| **+** | [[Playback]]: chapters, [[Speed]], [[Volume]], [[Picture]], [[Audio delay]], [[Subtitle delay]] |
| **−** | Hide the bar |
| **B** | Close an open list, then go back |

- The bottom bar opens when you press a button or tap the picture. It hides after 4 seconds, but stays while the video is paused. Tap the progress bar to jump.
- Subtitles work as text: tracks inside the video (SubRip, ASS, mov_text, WebVTT) and an `.srt` file with the same name next to the video. Picture subtitles (PGS, DVD) do not work.
- The player remembers where you stopped in the last 500 videos and starts 3 seconds earlier. A video watched past 95 % starts from the beginning. In the file list, a thin strip under the name shows how much you watched.
- From a network folder or a USB drive, the player reads up to 20 seconds ahead. It shows [[Buffering...]] when the link is too slow.
- On Switch 1, a file that the video hardware cannot play continues on the processor from the same place. When you start Kefir Hub from the Album, it has little memory, so a very large file can stutter. For large files, start Kefir Hub from a game or from its HOME Menu icon.

On Switch 2, [[Properties]] of a video or music file on the memory card also shows [[Container]], [[Duration]], [[Bitrate]], and one line for each [[Video]] and [[Audio]] stream, with the number of [[Subtitles]].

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

## Problems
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
