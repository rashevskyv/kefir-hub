# Install from the microSD card

Install NSP, NSZ, XCI and XCZ files that are already on the microSD card. The same steps work for files on a USB drive or a network share opened in the File Browser.

**Where:** [[Tools]] → [[File Browser]]

On sysMMC Kefir Hub shows the ban warning before the install queue opens. See [Ban warning on sysMMC](index.md#ban-warning).

## Install one file {#one-file}

1. Open [[Tools]] → [[File Browser]] and go to the folder with the file.
2. Highlight the file and press **A**.
3. The [[Install queue]] opens and checks the file. Nothing is installed yet.
4. Check the target and size, then press **A** ([[Install selected]]).

## Install several files {#several-files}

1. In the File Browser, highlight each file and press **X** ([[Select]]). Press **Y** ([[Invert]]) to invert the selection.
2. Press **+** and select [[Install]].

[[Install]] appears only when every selected item is an NSP, NSZ, XCI or XCZ file.

<!-- shot: install-sd-card-browser-options | File Browser options menu with Install and Install all from folder, three NSP files selected -->

## Install a whole folder {#folder}

Kefir Hub can search a folder and all its subfolders for packages.

1. In the File Browser, highlight a folder. To use several folders, select them with **X**.
2. Press **+** and select [[Install all from folder]].
3. Kefir Hub shows [[Scanning...]] while it searches. Press **B** to stop.
4. The [[Install queue]] opens with every package it found.

If the folders hold no packages, you see [[No packages found.]]. [[Install all from folder]] is not offered in the list of drives or inside an archive.

<!-- draft
- the item "Install recursively" is renamed [[Install all from folder]]; the same item now also installs what is in the folder besides packages
- a folder with only packages (NSP, NSZ, XCI, XCZ) works as before: the [[Install queue]] opens with every package
- a folder that also holds a port, a mod, game data or a save is read like a release in DBI Backend Qt: a side panel opens with one tick per option, grouped by game; the usual options are ticked already
- option kinds in the panel: [[Port]] (an NRO with its files, goes to /switch/<name>/), [[Game data]], [[Mod]] (LayeredFS files, go to /atmosphere/contents/<title ID>/), [[Game cache]] and [[Save data]] (written into the game's cache or the user's save)
- a mod that comes with its own game update: that update is queued, not the newest one in the folder (a newer update breaks the mod)
- language packs: the one in the Hub language is ticked, else English
- archives (7z, zip, rar) in the folder are opened to see what they hold; they are extracted straight to the right place; on a network location archives are not opened
- [[Install]] in the panel opens the [[Install queue]]: packages first, then each ticked option as its own row
- a save that is already on the console is kept (ports and user saves); a file already in its place on the microSD is left as it is
- two ticked mods that need different updates: a message asks to change the choice
- nothing ticked and no packages: [[Nothing to install.]]
- on a network location a data archive of a port is not installed (archives are not opened there): copy the folder to the microSD first
-->

<!-- shot: install-sd-card-folder-choice | Install all from folder side panel: a game header, ticked Port and Mod options, Install at the top -->

## Review the queue {#queue}

Every package is checked before anything is installed. The queue then shows:

- At the top: [[Selected]] packages, [[Required]] space, free space on the microSD card and the system memory after the reserve, and the [[Reserve]] itself. The storage bars in the status area show how much the selected packages will use.
- For each package: [[Package size]], [[Install size]] and the [[Target]] storage. When the target is chosen automatically it reads [[Auto]] → [[microSD]] or [[Auto]] → [[System memory]].
- A package that could not be read is shown in red with [[Analysis failed]] and cannot be selected.

For files on a network share the install size is not checked in advance; the queue shows [[Calculated during install]].

<!-- shot: install-sd-card-queue-review | Install queue with four packages, one Analysis failed row, header with free space -->

| Button | Action |
|---|---|
| **A** | [[Install selected]]. If nothing is selected, installs the highlighted package. |
| **X** | [[Select]] or unselect the highlighted package. |
| **Y** | [[Invert]] the selection. |
| **L3** | [[Package target]]: switch the highlighted package between [[Auto]], [[microSD]] and [[System memory]]. |
| **+** | [[Options]], see [Queue options](#queue-options). |
| **R3** | [[Minimize]], see [Keep using the console while it installs](#minimize). |
| **−** | [[Screen off]], see [Turn the screen off](#screen-off). |
| **B** | [[Cancel session]]: close the queue without installing. |

## Watch the progress {#progress}

While the queue runs, three rows of text show the progress. Row 1 shows the [[Package]] number, [[Overall]] progress and how many packages are [[Installed]] and [[Failed]]. Row 2 shows the [[Average speed]] and the time [[Remaining]] (for this game / for the whole queue). Row 3 shows the game name on the left, and on the right how much of it is [[Written]] of its size, for example `500 MB / 15 GB`. Below are two bars (this game, the whole queue), a speed graph and a log of every step. In the header, EmuNAND and microSD show free / total space. The drive the game goes to is yellow: its free space goes down while the game is written, and a yellow part of its bar shows the space the game still needs.

<!-- shot: install-sd-card-queue-progress | Queue installing package 2 of 4, progress bar, speed graph and log -->

| Button | Action |
|---|---|
| **B** | [[Skip package]]: stop the current package and go on to the next. Asks [[Skip this package?]] first. |
| **X** | [[Cancel queue]]: stop everything. Asks [[Cancel installation queue?]] first. |
| **+** | [[Options]]. |
| **R3** | [[Minimize]]. |
| **−** | [[Screen off]]. |

If [[Skip if already installed]] is set to [[Prompt]], the queue stops at each installed title and asks [[Already installed. Reinstall?]].

## Keep using the console while it installs {#minimize}

1. Press **R3** ([[Minimize]]). The queue keeps running and a small badge with the progress stays at the top right of the screen.
2. Press **R3** again from any menu, or tap the badge, to bring the queue back ([[Expand]]).

When everything is installed, the badge shows [[Finished]] and a full bar.

<!-- shot: install-sd-card-minimized-badge | Main menu with the minimized install badge at the top right -->

## Turn the screen off {#screen-off}

During a long queue, press **−** ([[Screen off]]). What happens depends on [[Minus button]]:

- [[Lower brightness]]: the screen is dimmed.
- [[Turn off backlight]]: the screen goes dark.
- [[Screensaver]] (default): a dark screen with the clock, progress and other details.

Press any button or touch the screen to wake it. The install keeps running either way.

When the whole queue has finished, Kefir Hub turns the screen off by itself after 60 seconds without input,
in the same [[Minus button]] mode. Any button wakes it and the result screen is still there. Starting a new
install stops that countdown.

These settings are in the queue's [[Options]] → [[Screen off (Minus)]] and in [[Tools]] → [[Settings]] → [[Install]] → [[Screen off (Minus)]]:

| Option | What it does | Default |
|---|---|---|
| [[Minus button]] | What **−** does while the queue runs. | [[Screensaver]] |
| [[Inactivity timeout]] | Turn the screen off by itself after this long without input: Off, 30 s, 1, 2, 5 or 10 min. | Off |
| [[Brightness]] | Brightness for [[Lower brightness]]. | 10% |
| [[OLED mode]] | Keeps unused parts of the screensaver black. | On |
| [[Show on screensaver]] | Which details the screensaver shows: clock, status, package counter, current file, progress bar, speed, time remaining, elapsed time, battery, errors, speed graph. | All on |

<!-- shot: install-sd-card-screensaver | Screensaver during an install with clock, progress bar and battery -->

## When the queue finishes {#summary}

The [[Session summary]] shows how many packages were [[Installed]], [[Skipped]] and [[Failed]], how long it took, the average and peak speed, and how much was written to the microSD card and to the system memory.

- If something failed, the summary says [[There were errors during the session]]. Press **Y** ([[Show errors]]) to see only the errors. Press **Y** again for the [[Session log]]. When you send the same file again and it installs, its error is removed from the summary. The errors are also saved to `/config/kefir/errors.txt`.
- Press **B** ([[Back]]) to return to the queue. Press **B** ([[Cancel session]]) there to close it.

<!-- shot: install-sd-card-summary | Session summary with 3 installed, 1 failed -->

## Cancel an install {#cancel}

Press **X** ([[Cancel queue]]) and confirm. Packages that finished stay installed. The package that was being installed is removed, so nothing half-installed is left.

## Queue options {#queue-options}

Press **+** in the queue. Changes are saved to Settings when [[Save options globally]] is on; otherwise they apply to this queue only.

| Option | What it does | Default |
|---|---|---|
| [[Skip if already installed]] | [[Reinstall]], [[Skip]] or [[Prompt]] for content that is already installed. | [[Skip]] |
| [[Install location]] | Where packages go (see [Where games go](index.md#location)). | [[Automatic]] |
| [[Reserve free space (system)]] | Space in MB to keep free on the system memory. | 500 |
| [[Reserve free space (microSD)]] | Space in MB to keep free on the microSD card. | 500 |
| [[Screen off (Minus)]] | See [Turn the screen off](#screen-off). | — |
| [[Sort]] | Before the install starts: [[Queue order]], [[Name]], [[Package size]] or [[Install size]]. | [[Queue order]] |
| [[Order]] | [[Ascending]] or [[Descending]]. | [[Ascending]] |

All other install options are in Settings, see [Install options](index.md#install-options).

## Problems {#problems}

**The install item is missing from the options menu.** Not every selected item is an installable file. Unselect folders and other files, or use [[Install all from folder]] for folders.

**The queue says nothing is selected.** You see [[Select at least one package]]: every package is unselected or failed the check. Select one with **X**.

**A package is shown in red.** It reads [[Analysis failed]]: the file is damaged, incomplete or not a game package. Check the file on a PC.

**The queue warns about free space.** You see [[Selected packages may not fit after the configured reserve. Continue?]]. Unselect some packages, move some to the other storage with **L3**, or lower the reserve in [[Options]].

**The screen seems to freeze during a long install.** The install keeps going. If this bothers you, turn off [[Boost CPU during transfer]] in [[Tools]] → [[Settings]] → [[Install]].

<!-- TODO(verify): does turning off Boost CPU during transfer actually keep the UI responsive during installs? -->
