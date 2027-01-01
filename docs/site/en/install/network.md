# Install over the network

Install games, updates and DLC without a cable: from a browser on a PC or phone, from an FTP program, from your
own Ownfoil server, or from a network share. The console and the other device must be on the same network.

| Method | You need | Shows percent and time left | Section |
|---|---|---|---|
| Browser | Any browser on a PC or phone | Yes | [Install from a browser](#browser) |
| FTP | An FTP program on a PC (for example FileZilla or WinSCP) | No | [Install over FTP](#ftp) |
| Ownfoil | An Ownfoil server on your PC or NAS | Yes | [Install from an Ownfoil server](#ownfoil) |
| Network share | An SMB, NFS, WebDAV, FTP or HTTP server | Yes | [Install from a network share](#network-share) |

## Before you start {#before}

Ownfoil installs show the ban warning on sysMMC before the install starts. Browser and FTP installs show no warning. See [Ban warning on sysMMC](index.md#ban-warning).

<!-- TODO(verify): whether installs from a network share show the ban warning on sysMMC. -->
- Connect the console to Wi-Fi or a LAN adapter. The top of the screen shows the network name and the console's
  IP address, for example `MyWiFi · 192.168.1.5`. Without a connection it shows [[No Internet]].
- Use the same network on both devices. A guest Wi-Fi usually keeps devices apart, so the PC cannot reach the
  console.
- Start Kefir Hub in Title Mode if you can. In Applet Mode memory is limited and NSZ files are unlikely to install
  (see [Supported files](index.md#formats)).
- Where each game goes (microSD card or system memory) is set by [[Install location]]. See
  [Where games go](index.md#location).

## Install from a browser {#browser}

Kefir Hub runs a small web server. You open its page in a browser and upload game files to it.

**Where:** [[Tools]] → **+** → [[Install & Share]] → [[Web Server]]

<!-- shot: network-install-share-panel | Tools screen with the Install & Share panel open on the right, Web Server highlighted -->

1. Open [[Tools]] and press **+**. The [[Install & Share]] panel opens.
2. Select [[Web Server]].
   In Applet Mode the panel [[Web Server — Applet Mode]] opens first. Choose [[Start anyway]], or select
   [[Install Title Mode forwarder]] to add a Kefir Hub icon to the HOME Menu and start Kefir Hub from it next time.
   [[How to enter Title Mode]] shows the other way to start in Title Mode.
3. The [[Web Sharing Server]] window opens with a QR code and an address, for example `http://kefir.local` or
   `http://192.168.1.5:8080`.
4. Scan the QR code with a phone, or type the address into a browser on a PC.
5. The page **Kefir Hub Files** opens. Go into the folder where other files should go. For game files the folder
   does not matter.
6. Click **Add to Upload** and choose the files.
7. Click **Queue**. The queue panel lists the files. Game files (`.nsp`, `.nsz`, `.xci`, `.xcz`) have
   **Install directly** ticked.
8. Click **Start transfers**.
9. The console shows the install screen [[Web install]] with the package count, the percent done and the time left.
   When a game is installed you see [[Web install success!]], and the server window shows [[Installation completed]].
10. When you are done, press **B** on the server window to stop the server.

<!-- shot: network-web-server-qr | Web Sharing Server window with the QR code, the address and "Press B to Stop Server" -->
<!-- shot: network-web-queue | Browser: Kefir Hub Files page with the Queue panel open, two NSP files with "Install directly" ticked -->

What happens to each file:

| File | What Kefir Hub does |
|---|---|
| `.nsp`, `.nsz`, `.xci`, `.xcz` with **Install directly** ticked | Installs it while it uploads. The file is not stored on the microSD card. |
| `.nsp`, `.nsz`, `.xci`, `.xcz` with **Install directly** unticked | Saves it into the folder that is open in the browser. |
| `.nro` (homebrew) | Saves it to `/switch/<name>/<name>.nro`, replacing an older copy. It appears on the [[Homebrew]] tab. |
| Any other file | Saves it into the folder that is open in the browser. If a file with that name exists, the new one gets a number: `name (1).ext`. |

<!-- draft v0.14.971
- sending a `.nro` that is already on the card: the new file is first written next to the old one as `<name>.nro.hubtmp`; when the whole file is on the card, it takes the place of the old one. If the upload is cut (Wi-Fi lost, cancelled, page closed, server stopped, Kefir Hub closed), the old app stays as it was: send the file again
- `<name>.nro.hubtmp` is deleted after a cut upload; after a lost connection or a closed page this can take two minutes, or until the server stops
- the microSD card needs free space for the old and the new file at the same time; if there is not enough, the page shows an error and the old app stays
- if the console loses power during an upload, `<name>.nro.hubtmp` can stay on the card; the next upload of the same file replaces it. `<name>.nro.hubbak` is the old app: if the app itself is missing after a power loss, give `<name>.nro.hubbak` its name back or send the `.nro` again
-->

!!! tip
    Press **R3** to shrink the server window to a badge in the corner and keep using Kefir Hub. Press **R3** again
    to bring it back. In Applet Mode keep the window open: the server has less memory there.

The server stops by itself when the console loses its network ([[Web server stopped: the console went offline]])
or gets a new IP address ([[Web server stopped: the console's IP address changed]]). Start it again; the address
may have changed.

The web page also lets you download, delete and view files. See [Share files with a PC](../sharing.md#web).

## Install over FTP {#ftp}

Copy game files to the console with an FTP program. Each file is installed while it is copied and is not stored
on the microSD card.

**Where:** [[Tools]] → [[Settings]] → [[PC access]] → [[FTP]]

1. Turn [[FTP]] on. The FTP server now runs in the background while Kefir Hub is open, and starts again with
   Kefir Hub until you turn it off.
2. Note the console's IP address at the top of the screen.
3. In the FTP program, connect to that address on port `5000`. With the default settings any user name and
   password are accepted. To change this, see [FTP settings](../sharing.md#ftp-settings).
4. Open the folder `install` on the server.
5. Copy `.nsp`, `.nsz`, `.xci` or `.xcz` files into it. You can copy several at once; they are installed one after
   another.
6. The console shows the install screen [[FTP Install]]. After each file you see [[FTP install success!]].

<!-- shot: network-ftp-client | FTP program connected to the console, the server's top level with the install folder -->
<!-- shot: network-ftp-progress | FTP Install screen: Mode FTP, Installed, Written, Average speed, no percent -->

A `.nro` file copied into `install` is not installed as a game: it is saved to `/switch/<name>/<name>.nro` and
appears on the [[Homebrew]] tab.

!!! warning
    A game file copied to the top level of the server is installed too, not saved.
    <!-- TODO(verify): code (ftp_root_write_router) also routes a game file dropped into the top of the microSD card folder (sdmc:/) to the installer. Confirm on hardware; if so, say "the top level of the server or of the microSD card". -->
    To keep a game file on the microSD card, copy it into a subfolder.

### What the progress shows {#ftp-progress}

An FTP program does not tell the console how big a file is. So the [[FTP Install]] screen shows no percent and no
time left. It shows:

- Row 1: [[Mode]] `FTP`, how many files are [[Installed]] and [[Failed]].
- Row 2: [[Average speed]].
- Row 3: the game name, and how much of it is [[Written]]; the size after the slash shows `--`.

Shrunk to a badge with **R3**, it shows `--` instead of a percent. When the FTP program has nothing more to send,
the screen changes to [[Session summary]] (see [When the queue finishes](sd-card.md#summary)).

To cancel on the console, press **X** ([[Cancel installation]]) and confirm [[Cancel installation?]].
**B** does nothing during the install. Files still waiting in the FTP program's queue keep coming, so stop the
queue in the FTP program too.

To cancel in the FTP program, stop the upload. The console shows
[[Install cancelled: the source stopped sending data]].

## Install from an Ownfoil server {#ownfoil}

Ownfoil is a game library server that you run on your own PC or NAS. Kefir Hub shows its catalog and installs
from it.

**Where:** [[Tools]] → **+** → [[Install & Share]] → [[Ownfoil]], or [[Tools]] → [[Software]] → [[Ownfoil]]

<!-- shot: network-ownfoil-servers | Ownfoil server list: one saved server with its local address, one found server tagged New, Discover local servers button -->

### Add a server {#ownfoil-add}

Find it on the network:

1. Highlight [[Discover local servers]] and press **A**. The button shows [[Searching the network...]] for a moment.
2. Servers that are found but not saved yet are tagged [[New]]. Select one.
3. Kefir Hub says whether the shop needs a login: [[This shop is public. Set up a login anyway?]] or
   [[This shop is private. Set up a login now?]]. [[Yes]] opens the server form, [[No]] saves the server without a
   login and connects.

Or add it by hand: press **+** ([[Options]]) and select [[Add server]]. Fill in the [[Ownfoil Server]] form and select
[[Save]].

| Field | What to enter |
|---|---|
| [[Name]] | Any name. It is replaced by the name the server reports after the first connection. |
| [[Local address]] | The address in your home network, for example `192.168.1.10:8465`. |
| [[Remote address]] | The address from the internet, for example `shop.example.com`. A name without `http://` is opened with `https://`. |
| [[User]], [[Pass]] | Optional login for the shop. |

You need a name and at least one address. Kefir Hub tries the local address first, then the remote one.

To change or remove a saved server, highlight it, press **+** and select [[Edit server]] or [[Delete server]].

### Install a game {#ownfoil-install}

1. Select a server and press **A**. Press **B** to stop connecting.
2. The catalog opens on [[New games]]. Press **Y** ([[Show]]) to choose what to list:

    | Entry | What it lists |
    |---|---|
    | [[New games]] | Games on the server that are not on this console. |
    | [[Updates]] | Updates for games on this console. |
    | [[DLC]] | DLC for games on this console. |
    | [[All games]] | The whole catalog. |
    | [[Search]] | Asks for a name or title ID and lists the matches. |

3. Press **ZL** / **ZR** to change pages, **−** to change the view.
4. Select a game. Its page shows details and screenshots; **Y** ([[Full screen]]) opens the screenshots.
5. Press **A** ([[Install]]). A panel opens:
    - [[Install options]]: the install settings (see [Install options](index.md#install-options)).
    - [[Version]]: which version to install.
    - [[Add-on content]]: tick the DLC to install with it.
    - The last entry starts the job. It reads [[Install]], [[Update]] or [[Downgrade]], depending on the version
      you chose. It is grey when there is nothing to install.
6. A progress window shows the download and install.

<!-- shot: network-ownfoil-catalog | Ownfoil catalog in Icon view, New games selected, page counter visible -->
<!-- shot: network-ownfoil-install-panel | Install panel of a game: Install options, Version, Add-on content, Install -->

Catalog cards in every view and category show [[Installed]] when the console holds that base game or add-on. Update cards have no tag. While a game or add-on is in the install queue, its card shows [[Installing]] while it installs and [[Waiting]] while it waits for its turn. The tag disappears when the job ends, and [[Installed]] appears if the console holds it. Installing the same files again while they wait or install in the queue is refused with [[Already in the install queue]].

### Catalog options {#ownfoil-options}

Press **+** ([[Options]]) in the catalog.

| Option | What it does | Default |
|---|---|---|
| [[Install queue]] | Shows the installs that run and wait. | |
| [[Servers list]] | Back to the server list. | |
| [[Layout]] | [[Icon]], [[Banner]] or [[Detail]]. **−** cycles them too. | [[Icon]] |
| [[Sort]] | Name, date added or release date. | Name |
| [[Order]] | [[Ascending]] or [[Descending]]. | [[Ascending]] |
| [[Per page]] | How many titles one page shows. | 24 |
| [[Clear cache]] | Deletes the cached game artwork from the microSD card. | |

## Install from a network share {#network-share}

Kefir Hub can open folders on an SMB, NFS, WebDAV, FTP or HTTP server and install from them like from the microSD
card.

1. Open [[Tools]] → [[Settings]] → [[Sources]] → [[+ Add network location]] and set up the server.
   See [Settings](../settings.md#sources).
2. Select the location. It opens in the [File Browser](../file-browser.md).
3. Select the game files, press **+** and choose [[Install]] (or [[Install all from folder]] for a whole folder).
4. The install queue opens. Continue as in [Review the queue](sd-card.md#queue).

<!-- draft v0.14.953
- From an HTTP or WebDAV server in the home network the Hub takes one game file through several connections at once: the install is 2-3 times faster than before over the same router. Condition: the Hub runs as an application (not from the Album); from the Album it uses one connection.
- Direct network: when the server offers its own Wi-Fi network (GET /.hub/direct), the Hub joins it by itself for files of 512 MB and more, installs over it and goes back to the home Wi-Fi about 15 s after the last file. Measured with one game of 2.6 GB on a file-based emuMMC: 16 MB/s over the direct network, 10.6 MB/s over the router (5 GHz both). Nothing is typed, nothing is saved in the console's network list. When the join fails the install goes on over the router. NOTE for the finisher: no released PC program offers this network yet (DBI Backend Qt is planned). Leave this point out of the prose until it does.
-->

## Problems {#problems}

**[[Web Server]] is grey.** The console is not connected. Press it anyway: Kefir Hub says
[[The console has no internet connection.]] and offers to connect.

**The browser cannot open `kefir.local`.** Some phones and PCs do not find `.local` names. Type the IP address
shown at the top of the console screen instead, with the port if the address had one (`http://192.168.1.5:8080`).

**The page does not open at all.** Check that both devices use the same network and that it is not a guest Wi-Fi.
If Kefir Hub showed [[Web listener started, but its local self-test failed; check the log or use Title Mode]], start
Kefir Hub in Title Mode and try again.

**The queue shows "Error: Another transfer is already in progress".** Only one upload or install runs at a time.
Wait for the other one to finish.

**[[Install failed: another installation is in progress.]]** Another install (USB, MTP, FTP or browser) is running.
Wait for it to finish.

**[[Install cancelled: the source stopped sending data]]** The browser or FTP program stopped sending, for example
because the PC went to sleep or the connection dropped. Start the copy again.

**The FTP program cannot connect.** Check that [[FTP]] is on and that you use port `5000` (or the port set in
[FTP settings](../sharing.md#ftp-settings)). If the login is refused, see [FTP settings](../sharing.md#ftp-settings).

**A game file copied over FTP did not install.** It was copied into a subfolder, so it was saved as a file. Copy it
into `install`.

**NSZ files fail.** Start Kefir Hub in Title Mode (see [Supported files](index.md#formats)).

**Ownfoil shows [[Network access required]].** The console is not connected to a network.

**Ownfoil says [[This account has no shop access]].** The user in the server form has no access to the shop.
Change [[User]] and [[Pass]] with [[Edit server]].

**[[Discover local servers]] finds nothing.** Add the server by hand with its IP address and port.
