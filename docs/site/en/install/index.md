# Installing games

Kefir Hub installs games, game updates and DLC from package files. This page helps you pick a method and explains the settings that apply to all of them.

!!! warning
    Installing games that you did not buy can get your console banned from Nintendo's online services.

## Ban warning on sysMMC {#ban-warning}

Consoles running sysMMC display a warning before any installation begins to highlight what Nintendo can detect, which online services face potential bans, and why emuMMC offers a safer environment. The dialog provides three options: selecting [[Back]] cancels the installation; choosing [[Install]] proceeds with the process while causing the warning to appear again during future attempts; and clicking [[Don't show again]] disables the reminder entirely and starts the installation.

This warning precedes installations initiated via the File Browser (such as using Install, Install all from folder, or pressing **A** on an NSP or XCI file), the Install Forwarder within both the File Browser and Homebrew, Ownfoil, Console Transfer when receiving games, and PC Install via USB. By contrast, MTP and network stream methods—including FTP and the web server—bypass this prompt.

To re-enable the warning later, navigate to [[Tools]] → [[Settings]] → [[Games]] → [[Space, speed and queue]] → [[Ban warning on sysMMC]], or access the same option through the sidebar menu via Menu (**Y**) → Advanced → Install options. This corresponds to the `install_ban_warning` configuration key, which defaults to on.

<!-- shot: install-index-ban-warning | Ban warning dialog on sysMMC with Back, Install and Don't show again buttons -->

Following a successful installation, Kefir Hub preserves its own HOME Menu icon in its initial position when launched from that shortcut, preventing the previous behavior where every installation pushed it to the end of the list.

## Choose a method {#methods}

| Method | You need | Review before install | Page |
|---|---|---|---|
| From the microSD card or a USB drive | The files on the card or drive | Yes | [Install from the microSD card](sd-card.md) |
| From a PC over USB | A USB cable and a PC app (DBI Backend, ns-usbloader, Fluffy) | Yes | [Install from a PC over USB](usb.md) |
| From a PC over MTP | A USB cable; the PC file manager | No, it installs while the file is copied | [Install over MTP](mtp.md) |
| Over the network | Wi-Fi; FTP client, web browser or Ownfoil server | Depends on the method | [Install over the network](network.md) |
| From a game card | The card in the slot | — | [Game cards](gamecard.md) |

The microSD and USB methods open the same install queue: every package is checked first, you see how much space it needs and where it will go, then you choose what to install. MTP installs each file as soon as the PC starts copying it, so the file is never stored on the console.

## Supported files {#formats}

- **NSP** and **NSZ** (NSZ is a compressed NSP).
- **XCI** and **XCZ** (XCZ is a compressed XCI).

Compressed files are unpacked during the install, so they need more memory. In Applet Mode memory is limited and NSZ packages are unlikely to install. Start Kefir Hub in Title Mode instead: hold **R** while you launch an installed game until hbmenu opens, or use the Kefir Hub icon on the HOME Menu (see [Getting started](../getting-started.md)).

## Where games go {#location}

Each package goes either to the microSD card or to the system memory (NAND). [[Install location]] decides which:

| Value | What it does |
|---|---|
| [[microSD card only]] | Always the microSD card. |
| [[System memory only]] | Always the system memory. |
| [[System first, then SD]] | System memory until it is full, then the microSD card. |
| [[SD first, then system]] | The microSD card until it is full, then system memory. |
| [[Automatic]] | The storage that leaves free space on the two most even. If the package fits on only one, that one. Default. |

Kefir Hub keeps 500 MB free on each storage when it plans where packages go. Change this in the queue's [[Options]] with [[Reserve free space (system)]] and [[Reserve free space (microSD)]] (see [Queue options](sd-card.md#queue-options)). If the selected packages do not fit after the reserve, the queue asks [[Selected packages may not fit after the configured reserve. Continue?]].

In the install queue you can also set the target of one package: highlight it and press **L3** ([[Package target]]) to switch between [[Auto]], [[microSD]] and [[System memory]].

## Install options {#install-options}

**Where:** [[Tools]] → [[Settings]] → [[Games]]

<!-- shot: install-index-settings-install | Settings, Games category: Install location, If already installed and the folders -->

On the [[Games]] page, [[Install location]] and [[If already installed]] are at the top. [[Allow downgrade]] and [[Several updates of one game]] are in [[What to install]]. The other settings of this table are in [[Space, speed and queue]].

| Option | What it does | Default |
|---|---|---|
| [[Ban warning on sysMMC]] | Warns before every install while the console runs sysMMC, see [Ban warning on sysMMC](#ban-warning). | On |
| [[Install location]] | Where packages go, see [Where games go](#location). | [[Automatic]] |
| [[Allow downgrade]] | Installs a game update older than the one on the console without a question. When off, Kefir Hub asks. | Off |
| [[Several updates of one game]] | How the queue handles multiple updates for the same game: [[Newest]] or [[Ask]]. | [[Newest]] |
| [[If already installed]] | What to do with content that is already installed: [[Reinstall]], [[Skip]], or [[Prompt]] (ask [[Already installed. Reinstall?]] each time). | [[Skip]] |
| [[Remember queue changes]] | On: changes you make in the queue's [[Options]] are saved to Settings. Off: they apply to the current queue only. | On |
| [[Speed up install and compression]] | Runs the CPU faster while games are installed or compressed. | On |
| [[Reserve free space (system)]] | Free space to keep on system memory when an install is planned, in MB. | 500 |
| [[Reserve free space (microSD)]] | Free space to keep on the microSD card when an install is planned, in MB. | 500 |
| [[Screen during long work]] | What **−** does while a queue runs. It is in [[Settings]] → [[Appearance]]. See [Turn the screen off](sd-card.md#screen-off). | — |

With [[Several updates of one game]] set to [[Newest]], a queue with two or more updates for one game (using the version in the file name, such as `[v196608]`) installs only the highest version and skips the others with "a newer update is in the queue". With [[Ask]], each of those updates asks "The queue has N updates for this game. Install vX?"; pressing **Yes** on the first one picks that update and skips the rest for that game.

When the queue has one update for a game and it is older than the update on the console, Kefir Hub asks: a translation or a mod can need the older one. When the queue has several updates and [[Newest]] is set, the newer update on the console stays. When [[Allow downgrade]] is on, an older update installs without a question.

The queue does not pause to wait for an answer. A file that triggers a question ([[Ask]] with multiple updates, an update older than the console, or "Already installed. Reinstall?") moves straight to the end of the queue without a dialog box, the next file starts, and the log records [[Asked after the queue: ]]. When the queue finishes, [[Skipped during the queue]] opens with one row per game (and one row per file for a reinstall), showing the versions under [[On the console: ]] and [[In the queue: ]]. Press **A** for [[Change]] to pick [[Keep ]]vN / [[Skip]], [[Install ]]vN, or [[Reinstall]]; press **X** for [[Resolve]] to install the chosen actions; press **B** for [[Skip all]]. Every row defaults to keeping the console as it is.

MTP, FTP, and web uploads send each file once and cannot defer questions. Their question waits 10 seconds, then Kefir Hub skips the file and leaves the console unchanged.

[[What to install]]

| Option | What it does | Default |
|---|---|---|
| [[Install tickets only]] | Installs only the tickets (licences). Content that is missing is still written. Use it when a game is installed but its ticket is missing or damaged, see [Repair tickets](#repair-tickets). | Off |
| [[Base game]] | Installs the base game from a package. | On |
| [[Updates]] | Installs game updates from a package. | On |
| [[DLC]] | Installs DLC from a package. | On |
| [[DLC updates]] | Installs DLC updates from a package. | On |
| [[Tickets]] | Installs the tickets from a package. Keep it on: without a ticket the game may not start. | On |

[[Verification and conversion]]

| Option | What it does | Default |
|---|---|---|
| [[Verify file integrity]] | Checks during the install that the game data is not corrupted. | Off |
| [[Verify Nintendo signature]] | Checks that the data headers are signed by Nintendo. Keep it off to install converted NSP/XCI files. | Off |
| [[Ignore origin flag]] | Ignores the mark that says content came from a game card or from the eShop. Content marked as game card normally does not start when installed. | Off |
| [[Convert ticket on install]] | Turns personalised tickets into common ones. Needs the console keys. | On |
| [[Install without ticket]] | Installs the game so it does not need a ticket. Needs the console keys. | Off |
| [[Re-encrypt to master key 0]] | Re-encrypts the game keys so any firmware can read them. The game may still not work; updating the firmware is the better fix. Needs the console keys. | Off |
| [[Lower required firmware]] | Lowers the firmware version the game asks for. Does not help if the game needs keys your firmware does not have. | On |

The queue's [[Options]] menu (press **+** in the queue) has [[If already installed]], [[Install location]] and the reserve settings, so you can change them for one session. See [Queue options](sd-card.md#queue-options).

MTP, FTP and web-browser installs do not use [[If already installed]], [[Install without ticket]] or [[Re-encrypt to master key 0]]: content is always installed again, and the game is not converted.

### Repair tickets {#repair-tickets}
For installs from the microSD card, a USB drive or a PC over USB, [[If already installed]] set to [[Skip]]
skips the whole package of a game that is already installed, ticket included. [[Install tickets only]] alone
therefore does nothing for an installed game.

1. Set [[Install tickets only]] to On.
2. Set [[If already installed]] to [[Reinstall]].
3. Install the game's package again.

MTP, FTP and web-browser installs always import the tickets.

## Problems {#problems}

**"Your keys are missing or outdated".** The file `/switch/prod.keys` is missing, wrong, or older than the game needs. Nothing is installed. Kefir Hub asks "Dump the keys now?". Choose [[Yes, dump the keys]]: the console restarts, saves new keys and starts again. You do not press anything. Then install the game again. Kefir Hub asks the same question at the start when it finds that the keys do not work.

- If Kefir Hub says that it cannot dump the keys, `/bootloader/payloads/Lockpick_RCM.bin` is missing or `/config/autokeys.disable` is on the card. Update Kefir.
- If the error stays after a fresh dump, the game needs a newer firmware. See [Updater](../updater.md).

<!-- TODO(verify): which result code a too-new game gives on old firmware (MasterKey missing vs. the other key codes) -->
<!-- shot: install-keys-dump | the start-up question "Dump the keys now?" with Not now / Yes, dump the keys -->

**"The title was installed successfully, but cannot run on this console yet".** The game needs a newer firmware than the console has. Update the firmware and Kefir (see [Updater](../updater.md)). You do not need to install the game again.

**A package is skipped with "already installed".** [[If already installed]] is set to [[Skip]]. Set it to [[Reinstall]] or [[Prompt]].

**An update is skipped.** The console already has a newer one, or the queue has several updates and [[Several updates of one game]] is set to [[Newest]]. To go back to an older update, turn on [[Allow downgrade]]. If the older update is the only one in the queue, Kefir Hub asks you about it.

**"Installed without the base game".** You installed an update or DLC, but the console has no base game. Choose [[Keep]] if the base game is on a game card or if you install it next. Choose [[Delete]] to remove the update or DLC; the saves stay. In the [[Install queue]] Kefir Hub installs base games first and asks about such files at the end.

**A DLC may not work.** The DLC is for a newer version of the game. Install the game update too.

**The game asks for an update after the install.** After an install Kefir Hub removes this demand by itself. If the question comes back after an online check, use [Reset the required version](../games.md#reset-the-required-version).

**NSZ files fail in Applet Mode.** Start Kefir Hub in Title Mode.

**You need the error details later.** Install errors are written to `/config/kefir/errors.txt` on the microSD card, even when logging is off.
