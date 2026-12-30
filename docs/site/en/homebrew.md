# Homebrew

The [[Homebrew]] tab lists the homebrew apps (`.nro` files) on your memory card. Launch them, sort them,
mark favorites, delete them, or add one to the HOME Menu as its own icon.

**Where:** the first tab on the main screen. From [[Tools]], press **L** or **−**.

<!-- shot: homebrew-grid | Homebrew tab in the default Grid layout, one app selected, path shown in the header -->

## Which apps are listed
- every `.nro` in `/switch/` and in its subfolders one level down (for example `/switch/ftpd/ftpd.nro`);
- every `.nro` in your own search folders, up to two levels down (see [Add a search folder](#add-a-search-folder)).

Files and folders whose name starts with a dot are skipped. The list updates by itself when you add or remove
an app in the [File Browser](file-browser.md).

- A subfolder of `/switch/` with several `.nro` files shows all of them, also when one of them is named after the folder (before, only `<folder>/<folder>.nro` was listed and the rest were hidden).
- Each card shows the app's file name (for example `vktest.nro`) on the second line, in place of the author, so builds of one app with the same title can be told apart.

## Download tiles
<!-- draft
- NXLoad, TorrentShopNX and pipensx are no longer part of the Kefir package; when the card does not have one of them, [[Homebrew]] shows its grey icon as a download tile (Switch 1 only)
- the tile says what the app is: [[Game catalog and download manager.]], [[Games, ROMs and ports from torrents.]], [[Games from RuTracker torrents.]], then [[Press to download.]]; in the [[Icon]] layout this text is in the header, in place of the path
- **A** ([[Download]]), or a second tap, downloads the app from its GitHub release in the background; the icon fills with colour from the bottom to the top, with the percent and the megabytes
- when the download is complete the app starts by itself; if you left the [[Homebrew]] tab or a window is open over it, it does not start: a message shows [[ready to start]]
- **A** during the download ([[Cancel]]) asks [[Cancel the download?]] first; only one app downloads at a time
- without internet **A** opens the Wi-Fi list
- **+** on a tile: [[THIS HOMEBREW]] with [[Download]] and [[Remove]]; [[Remove]] hides the tile for good
- an app that you delete after the download gets its grey tile again
- a copy of the app in another folder under /switch counts as installed: no tile
- TorrentShopNX and pipensx are also in [[Tools]] → [[Software]]
-->
<!-- shot: homebrew-download-tiles | Homebrew tab, Grid layout: grey download tiles with their captions, pipensx at 45 % of its download -->

## Launch an app
1. Select the app. The header shows its path and its position in the list.
2. Press **A** ([[Launch]]). Kefir Hub closes and the app starts.

What opens when the app exits depends on how you started Kefir Hub:

- **From its HOME Menu icon,** or when Kefir Hub is your Homebrew Menu (`/hbmenu.nro`): Kefir Hub opens again in the same folder, with the cursor on that app.
- **In any other case:** the Homebrew Menu opens.

Some apps, such as DBI, exit straight to the HOME Menu. If you close a running app from the HOME Menu, Kefir Hub closes too. If you start a game from Kefir Hub, the game replaces it.

If there is a second copy of Kefir Hub among the apps while Kefir Hub is your Homebrew Menu, **A** on it asks [[Keep]], [[Launch]] or [[Delete]].

**32-bit apps.** On Switch 1, Kefir Hub can start 32-bit homebrew. The list marks it `[[32-bit]]`. Open Kefir Hub from its HOME Menu icon, or hold **R** while you start a game. From the Album, Kefir Hub refuses to start a 32-bit app and says why.

- After a 32-bit app that you started from the HOME Menu icon of Kefir Hub, the Homebrew Menu opens.
- After a 32-bit app that you started over a game with **R**, the console goes to the HOME Menu.
- A 32-bit app does not start over a game that has an ExeFS mod. Kefir Hub shows [[This title has an ExeFS mod. Hold R while starting a different game, or open Kefir Hub from its HOME Menu icon.]]

On Switch 2, Kefir Hub shows [[Switch 2 cannot run 32-bit homebrew.]]

## Sort and change the layout
1. Press **+** ([[Options]]).
2. Change [[Sort]], [[Order]], [[Layout]] or [[Show Hidden]]. The list updates at once.

<!-- shot: homebrew-options | Homebrew options panel: THIS HOMEBREW section first, then FOLDERS, FORWARDER and VIEW -->

| Option | What it does | Default |
|---|---|---|
| [[Sort]] | [[Updated]]: last launched or last changed first. [[Alphabetical]]: by name. [[Size]]: by file size. The `(Star)` variants put starred apps first | [[Alphabetical (Star)]] |
| [[Order]] | [[Descending]] or [[Ascending]]. Applies to [[Updated]] and [[Size]]; [[Alphabetical]] is always A to Z | [[Descending]] |
| [[Layout]] | [[List]]: one row per app with version and file size. [[Icon]]: six icons per row, the name shows for the selected one. [[Grid]]: three tiles per row with icon, name, author and version | [[Grid]] |
| [[Show Hidden]] | Also list apps that are marked as hidden | Off |

## Mark favorites
Starred apps show a ★ before the name and stay at the top of the list.
Stars work only while [[Sort]] is one of the `(Star)` variants.

- Press **L3** on an app to [[Star]] or [[Unstar]] it.
- Or press **+** and choose [[Star]] or [[Unstar]]. This also works for several selected apps.

## Select several apps
1. Press **X** ([[Select]]) on each app. A mark appears on it and the cursor moves to the next app.
2. Press **Y** ([[Invert]]) to select everything that is not selected, and the other way round.
3. Press **+**. The panel shows [[SELECTED HOMEBREW]] with the count, and the actions apply to all of them.

Press **X** again on an app to unselect it.

Pressing **B** with apps selected clears the selection; the marks go and Kefir Hub stays open. Pressing **B** with nothing selected exits as before.

- **+** opens the options with the actions for the app first: [[THIS HOMEBREW]], or [[SELECTED HOMEBREW]] when some apps are selected. The sort and view options come after them.

## Delete an app

- [[Delete]] on one app also looks at its own folder: when the app lives in `/switch/<folder>/` and no other `.nro` is inside, the question shows the folder and its size, with [[Only the app]] and [[App and folder]]; the folder of the running Kefir Hub is never offered.
- A HOME icon (forwarder) made by Kefir Hub that starts this app is deleted together with it, and the question says so ([[The HOME icon that starts it is deleted too.]])
- With several apps selected the old question stays: only the `.nro` files go.
1. Select the app, or several apps.
2. Press **+** and choose [[Delete]].
3. Confirm with [[Delete]].

Kefir Hub deletes the `.nro` file. The app's folder and its other files (settings, saves of the app) stay on the card;
remove them in the [File Browser](file-browser.md) if you want.

!!! warning
    Deleting cannot be undone.

## Change an app's name and icon
This rewrites the name and icon stored inside the `.nro` file, so every launcher shows the new ones.

1. Select one app (no other apps selected).
2. Press **+** and choose [[Edit name and icon]].
3. Change [[App Title]]. Press **A** on the icon, or tap it, to choose a new one:
   [[Local File]] (an image on the memory card) or [[SteamGridDB]] (search online).
4. Choose [[Save Changes]].

<!-- draft v0.14.914: [[Local File]] also takes the icon of another `.nro`, a frame of a video and the cover of a song, not only a picture. The same for the icon of a folder. How to pick a frame: [Change the icon of a folder](file-browser.md#folder-icon). -->
- [[SteamGridDB]] offers every static PNG/JPEG picture of the game: icons first, then covers of any size, heroes and logos; a non-square picture is cropped to its centre square (not stretched).
- In the list of found games **Y** ([[Search]]) opens the keyboard with the current text ([[Search SteamGridDB]]) and searches again.
- When no game matches, Kefir Hub says [[No game by this name on SteamGridDB]] and opens the keyboard at once; a game without pictures says [[No pictures for this game on SteamGridDB]].
- A picked picture opens in the crop editor (zoom, move; **A** [[Apply]]), so only a part of it can become the icon.
- Up to 10 pictures load at once; with more, 5 load first and [[Load more]] adds 5 each time (when 1-3 would be left they load with the batch before).
- Found games and downloaded pictures stay until Kefir Hub restarts: going back in does not download again.

<!-- shot: homebrew-edit-name-icon | Edit name and icon screen with title field and icon preview -->

## Folders

Folders in Homebrew are virtual. They group apps in this list only. No file on the SD card moves, because many apps look for their files at a fixed place under `/switch`.

Folders show first on the top level with the number of apps in them. There are no folders inside folders. One app can be in several folders. The top level ([[Homebrew]]) counts as a folder too, so an app can stay on the top level and be in a folder at the same time.

<!-- draft
- An open folder takes the whole screen, on a sheet of frosted glass over the top level: icons of the same size and in the same places as on the top level, in the layout of the Homebrew menu ([[List]], [[Icon]], [[Grid]]).
- The title is the name of the folder, and the line above it shows `Homebrew ›`: that is where **B** goes.
- Only **B** leaves a folder: [[Tools]] is not beside it, so the **R** hint and the page strip are off there, and a sideways drag does nothing. **R** turns the pages of a long list.
-->

Press **A** ([[Open]]) to enter a folder. Press **B** to go back to the top level.

Folder actions sit in their own [[FOLDERS]] section of the options, before [[Delete app]]. Each action has its own icon: a folder with two sheets for [[Copy to folder]], a folder with an arrow for [[Move to folder]], a folder with a minus for [[Remove from this folder]], and a folder with a plus for [[New folder]].

1. To make a folder on the top level, press **+** and select [[New folder]] in the [[FOLDERS]] section (or under THIS FOLDER on a folder row), then type the name.
2. On an app, or on apps selected with **X** and **Y**, press **+** to open the options:
    * Select [[Copy to folder]] so the app stays where it is and shows in the chosen folder too.
    * Select [[Move to folder]] so the app leaves the folder on screen.
    * The folder list also includes [[Homebrew]] (the top level) and [[New folder]].
3. Inside a folder, pressing **+** on an app also gives [[Remove from this folder]]. If an app is left in no folder, it goes back to the top level.
4. Pressing **+** on a folder row gives the THIS FOLDER section with [[Open]], [[Edit name and icon]], [[Remove icon]] (shown only when the folder has an icon), [[New folder]], and [[Delete]].
5. Select [[Edit name and icon]] to open the same editor used for an app, without the forwarder options. Without a custom picture, the row shows small icons of the apps in the folder: one app nearly fills the picture, 2 to 4 apps appear in a 2x2 grid, and 5 or more apps appear in a 3x3 grid using the first 9 apps. An empty folder shows a folder shape.
6. Select [[Delete]] on a folder to delete it after confirmation. This removes only the folder; its apps stay in [[Homebrew]].

Folders are stored in `/config/kefir/homebrew_folders.txt`, and folder pictures are stored in `/config/kefir/homebrew_folders/`.
<!-- shot: homebrew-folders | Homebrew tab, top level: folder rows "Demo Tools" (icons of its two apps) and "Emulators" (its own icon) before the apps -->
<!-- shot: homebrew-folder-options | Homebrew options panel on a folder row: THIS FOLDER section with Open, Edit name and icon, Remove icon, New folder, Delete -->
<!-- shot: homebrew-copy-to-folder | Copy to folder list for an app: Demo Tools, Emulators, New folder -->

<!-- draft
- the icons in a folder are ready at once when it opens
- the same folders, order and stars show in Kefir Shell when its option "Sync folders and order with Kefir Hub" is on (Kefir Shell settings; on by default when Kefir Hub is on the card); a change made there shows here within 5 seconds
- in a folder **+** opens the normal options without moving or reopening the folder
- [[Remove from this folder]] removes only membership, leaving the NRO and other memberships; [[Delete app]] deletes the actual NRO after confirmation
-->
<!-- shot: homebrew-folder-open | An open folder on frosted glass over the top level: apps in the grid, the title is the folder, only B leads back -->

## Sort by category
<!-- draft
- NXLoad, TorrentShopNX, pipensx, Tinfoil, Goldleaf and CyberFoil belong in [[Installers]]; DBI belongs in [[Tools]]. [[Sort by category]] reclassifies previously auto-sorted apps.
- Kefir Hub knows the category of many apps (by file name, EmuRadar package directory, then app name): ports, recompilations, decompilations, emulators, games, tools, [[Installers]]; an app it does not know stays where it is; folders are virtual, no file moves
- first start of the [[Homebrew]] tab with this version: a small panel [[One moment, putting things in order]] while apps and download tiles go into folders; a folder is made for two or more apps of a category (one is enough when the folder exists); starred apps, hidden apps, the Kefir Updater tile and apps that you placed yourself stay
- then a question: [[Keep the folders]] (also **B**) or [[Put everything back]]; after the next restart of the console it asks once more (after "put back": [[Sort your apps into folders by category?]] [[Leave it as it is]] / [[Sort into folders]]), then never again
- [[Put everything back]] removes only what the automatic sort did: your own folders and moves stay; it also turns off the switch below ([[Keep the folders]] leaves the switch as it is, [[Sort into folders]] turns it on)
- every move by the sort is shown: the icons fly in an arc into the folder row, one after the other, and the other rows slide to their new places; the folder bumps, and its picture and app count change when an icon lands; when the folder row is off screen, the icon flies to that edge of the list; [[Put everything back]] plays it backwards; the first sort is slower and higher, the others are quick; any button or touch ends the flight at once (not under the panel of the first sort)
- [[Sort new apps automatically]] (**+**, VIEW; on by default): a new app is visible for a moment on the top level, then goes into the folder of its category, together with apps of that category that wait; an update of an app is not a new app
- [[Sort by category]] (**+**, VIEW; top level): also reclassifies apps previously placed automatically if their category changed; sorts every app on the top level, also the ones you took out of a folder, not starred ones; with apps marked by **X** it sorts exactly these apps, also starred or in the folder on screen; a message shows how many moved and how many have no known category; no undo
- an app that you take out of a folder ([[Remove from this folder]], [[Move to folder]] → [[Homebrew]], folder [[Delete]]) is not sorted back automatically
- a renamed category folder still gets the apps of its category; a folder with the category's name is used when it exists
-->
<!-- shot: homebrew-sort-panel | Homebrew tab after the first tidy: small panel with a progress bar over the folder rows -->
<!-- shot: homebrew-sort-question | Question after the first tidy: Keep the folders / Put everything back -->
<!-- shot: homebrew-sort-again | The same question after the restart of the console, without the last sentence -->
<!-- shot: homebrew-sort-back | Question after the restart when the apps were put back: Leave it as it is / Sort into folders -->

## Send an app to another console
Press **+** and choose [[Send to another console]]. The Hub packs the app's whole folder (for example `/switch/<app>`) into one `.zip` and offers it on Wi-Fi. A `.nro` that lies directly in `/switch` is sent alone. On the other console, open [[Console Transfer]] → [[Receive files]]. See [Move files and folders](console-transfer.md#move-files-and-folders). The sending console shows a bar for each file while it goes.

## Add an app to the HOME Menu (forwarder)
A forwarder is a HOME Menu icon that starts the homebrew directly, without the Homebrew Menu.
It starts the app in title mode, with full memory. Forwarders work on Switch 1 only.

!!! warning
    A forwarder is installed like a game. Installing anything other than official content can get the console
    banned when it goes online.

1. Select one app (no other apps selected).
2. Press **+** and choose [[Install Forwarder]] under [[FORWARDER]].
3. On sysMMC, Kefir Hub shows the ban warning first. Choose [[Install]] to go on. See [Ban warning on sysMMC](install/index.md#ban-warning).
4. If [[Ask every time]] is off, the forwarder is created at once with the default options.
   If it is on, the forwarder editor opens: change the title, author, version or icon, then choose [[Create Forwarder]].
5. Go back to the HOME Menu. The new icon is there.

| Option | What it does | Default |
|---|---|---|
| [[Ask every time]] | Open the forwarder editor for each forwarder instead of using the defaults | Off |
| [[Forwarder options]] | The defaults for new forwarders. Also in [[Settings]] → [[Homebrew]] → [[Forwarders]] | see below |
| [[Profile Selection]] | Ask which user profile to use when the forwarder starts | Off |
| [[Address Space]] | Memory layout given to the app, see below | [[Automatic]], which means 39-bit |
| [[CPU Cores]] | 3 or 4 CPU cores for the app. The fourth core is shared with the system and can cause lag | 3 cores |
| [[Screenshots]] | Allow screenshots while the app runs | On |
| [[Video Capture]] | Allow video capture while the app runs. Needs [[Screenshots]] | On |
| [[svcDebug]] | Debug permission for the app | [[Automatic]] |

**Address space.** Change it only if the app needs it:

- 39-bit is right for almost every app.
- 36-bit is for some old apps.
- 32-bit and 32-bit (no alias) are for apps that need a fixed low address, such as Wine-NX or Box64. A 32-bit app offers only these two.
- [[42-bit]] is the widest one. It needs firmware 23.0.0 or newer. If the HOME Menu icon does not open, delete it and make it again with 39-bit.

**3DS and PS Vita emulators.** Since v0.14.778, a 32-bit app that asks for the memory layout of a Nintendo 3DS, a PS Vita or one big heap gets it by itself. A new forwarder for such an emulator has [[CPU Cores]] set to 4. This works with the Atmosphère from Kefir; another Atmosphère ignores the request. If you made the forwarder with an older Kefir Hub, make it again.

After the install, Kefir Hub reads the new icon back from the system. If it cannot, it shows an error with a code.

You can also make a forwarder for any `.nro` or for a game ROM from the [File Browser](file-browser.md#make-a-forwarder).

## Add a search folder
Kefir Hub can list apps from folders other than `/switch/`.

1. Go to [[Tools]] → [[Settings]] → [[Homebrew]] → [[Program folders]].
2. Choose [[Add folder]] and pick the folder on the memory card.

Or, in the [File Browser](file-browser.md), put the cursor on the folder (without selecting anything), press **+**,
choose [[Advanced]] and then [[Add to Homebrew Search Paths]].

To remove a search folder, select it in [[Program folders]], or use [[Delete Homebrew Search Paths]] in the
File Browser.

## More in the options panel
The [[Homebrew]] options panel also has the [[Install & Share]] entries ([[Web Server]], [[Mount MTP]],
[[PC Install (USB)]], [[Ownfoil]]) and the [[Settings]] entries ([[Install Title Mode forwarder]], [[Settings]]).
See [Installing games](install/index.md) and [Sharing](sharing.md).

## Problems
**An app is not in the list.** Check that the file ends in `.nro` and sits in `/switch/` or one folder below it.
Deeper folders need a [search folder](#add-a-search-folder). A name that starts with a dot is skipped.

**An app has no icon.** Kefir Hub shows only icons of 256 × 256 pixels. Other sizes show the default picture.

**"Kefir Updater" is in the list.** Kefir Updater was replaced by the [[Updater]] in [[Tools]]. The tile with [[Run to update Kefir]] stays for users of the old Kefir Updater. Press **A** on it to see the path to [[Tools]] → [[Updater]] and open it; the tile then leaves the list permanently. Open [[Options]] (**+**) on the tile and select [[Remove]] to remove it immediately; it does not come back.

**An app is hidden and I cannot unhide it.** Turn on [[Show Hidden]]. Kefir Hub has no command to hide or unhide an
app. Apps are marked hidden in `/config/kefir/playlog.ini`: a `hidden` line under the app's path.
Delete that line to unhide the app.
