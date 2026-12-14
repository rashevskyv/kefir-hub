# Getting started

How to move around Kefir Hub: buttons, the screen layout, option panels, dialogs, touch and text entry.

<!-- shot: getting-started-layout | Homebrew tab with header, list and footer hints, nothing open -->

## The screen
**Header, left side:** the Kefir Hub version, the name of the current screen, the position in the list
(for example `3 / 40`) and one line about the selected item.

**Header, right side:**

- the Kefir version, the firmware version and the Atmosphère version (`AMS`);
- the Wi-Fi network name and the console's IP address, or [[No Internet]];
- two storage bars, `NAND` (or `EmuNAND` when you run emuMMC) and `microSD`, with the free space;
- the clock and the battery level (green while charging);
- the `MTP` and `FTP` badges. A green dot means that server is running. A `USB 3.0` badge appears when USB 3.0 is on;
- [[Updating]] with a percentage while Kefir Hub downloads its own update in the background.

**Footer:** the buttons you can press on this screen and what they do. The hints change with the screen.

<!-- draft
Header on Switch 2: there is no Atmosphere. It shows kaiHEN and its build date
(version from /kaihen/system.json on the microSD card) instead of AMS.
-->

<!-- shot: getting-started-header | Close-up of the right side of the header: version, IP, storage bars, clock, battery, MTP/FTP badges -->

## Buttons
| Button | What it does |
|---|---|
| **D-pad** / left stick | Move the cursor |
| **A** | Open, launch or confirm |
| **B** | Back. On the [[Homebrew]] tab: exit Kefir Hub |
| **+** | Options panel for the current screen |
| **−** | Return to the [[Homebrew]] tab from anywhere. On the [[Homebrew]] tab: exit Kefir Hub |
| **X** | Select the item (for actions on several items) |
| **Y** | Invert the selection |
| hold **R2** + **Y** | Select all items, or clear the selection when all are selected |
| **L** / **R** | Switch tabs on the main screen. In other lists: one page up / down |
| **ZL** / **ZR** | Jump to the first / last item of a list |
| **R3** | Minimize or expand a running background task |

<!-- draft
- **L** on the [[Homebrew]] tab does what [[L button on the main screen]] in [[Settings]] → [[General]] sets; [[Off]] (default) = one page up (link: settings.md#l-button)
-->

A screen can give a button another job. The footer always shows what each button does right now.
In the [File Browser](file-browser.md), for example, **−** goes back one screen.

## Switch tabs
The main screen has two tabs: [[Homebrew]] and [[Tools]].

1. Press **R** to open [[Tools]].
2. Press **L** or **B** to return to [[Homebrew]].

Screens you open from [[Tools]] stack on top of each other. **B** closes the current one. **−** closes all of
them at once and takes you back to [[Homebrew]].

## Options panels
**+** opens a panel on the right side with the actions and settings for the current screen.

1. Move to an entry. A short description appears at the bottom of the panel.
2. Press **A** to run the action, switch the setting, or open a sub-panel.
3. Press **B** or **+** to close the panel.

An entry that cannot be used right now is grey. Its description says why, for example
[[Destination folder is read-only]].

<!-- shot: getting-started-sidebar | Homebrew options panel open on the right, one entry selected with its description visible -->

## Dialogs
A dialog asks a question with two or three buttons.

- Move between the buttons with the **D-pad** and press **A**.
- **B** picks the first button, usually [[Back]], [[No]] or [[Cancel]].
- **+** picks the last button, usually the one that does the action.
- **−** picks the middle button when there are three.

Some dangerous actions ask you to hold **A** until a bar fills up.

## Touch
- Tap an item to select it. Tap it again to open it.
- Swipe up or down to scroll.
- Tap a hint in the footer to press that button.
<!-- draft
- since 0.14.406: while some items are selected, a tap on any item flips its mark (like **X**) and the cursor stays on it; it does not open the item; with nothing selected a tap works as before
- since 0.14.406: every list with **X** / **Y** marks shows **ZR+Y** [[Select all / none]] in the footer next to **Y** [[Invert]]
- since 0.14.406: on tiles and in check lists the mark is a square outline in the theme highlight colour; a selected item has a smaller filled square inside it (it was a tick)
- (v0.14.618) in a list where something is selected, **A** does the same as **X** (selects or unselects the row under the cursor) and the footer says [[Select]] next to **A**
- (v0.14.618) applies to games, saves, homebrew, the file browser, users, Wi-Fi, backup lists, mods, ROM lists, the image viewer; rows that cannot be selected (folders in homebrew, "..") keep their usual **A**
- (v0.14.618) actions on the selection are in **+**; with nothing selected **A** works as before; screens where **A** confirms the selection (restore from a list, install queue, archive extraction, cheat download, tick pop-ups, profile backup) are unchanged
-->

<!-- draft (Fire 1.1.2 port): Joy-Con mouse (Switch 2 only)
- put a Joy-Con 2 on a table with its side down: it is a mouse; a cursor shows where it points
- ZL (left Joy-Con) or ZR (right Joy-Con) taps at the cursor; hold and move to scroll
- the cursor hides 2 s after the Joy-Con stops moving; ZL/ZR then work as normal buttons again
- the touch screen still works; a finger wins over the mouse
-->

## Type text
When Kefir Hub needs text (a file name, a folder name, an address), the console keyboard opens.
Type the text and confirm it.

Some fields ask first how you want to enter the text:

- [[Manual (Keyboard)]] opens the console keyboard.
- [[From Phone / PC]] shows a QR code and an address. Open it on a phone or PC on the same Wi-Fi and type the text
  there. This is faster for long addresses and keys.

The text editor in the File Browser can also open the whole file in a browser, see
[Edit a text file](file-browser.md#edit-a-text-file).

## Change the language
On the first start Kefir Hub shows a first-start page and asks for the language; a language other than the page's own restarts it once. To change it later:

1. Go to [[Tools]] → [[Settings]] → [[General]] → [[Language]].
2. Choose the language.
3. Kefir Hub asks [[Restart Kefir Hub?]]. Choose [[Restart]] to apply the language everywhere.

!!! tip
    To fix a translation yourself, put a file named after the language code, for example `uk.json`,
    in `/config/kefir/i18n/`. Its strings replace the built-in ones.

## Long tasks and background tasks
Copying, deleting, downloading and installing show a progress window with a [[Stop]] button.
Press **B** to stop. Kefir Hub asks [[Are you sure you wish to cancel?]] first.

Some tasks can run in the background while you keep using Kefir Hub: the install queue, MTP and web
transfers, and the download of a Kefir Hub update.

<!-- draft (v0.14.640): the manual save backup is also a background task (**R3**), add it to the list above
-->

1. Press **R3**. The task shrinks to a badge in the top right corner with its progress.
2. Press **R3** again, or tap the badge, to bring the window back.

!!! warning
    Pressing HOME pauses the transfer. The console suspends Kefir Hub while you are in the HOME Menu.

<!-- shot: getting-started-badge | Minimized transfer badge in the top right corner over the Tools tab -->

### Turn the screen off during an install
While an install queue runs, press **−** to turn the screen off or dim it, or to show a screensaver with the
progress. Any button turns the screen back on. What **−** does, and whether the screen turns off by itself, is set
in [[Settings]] → [[Install]] → [[Screen off (Minus)]]. See [Installing games](install/index.md).

## First-run hints
Each hint shows once. Close a hint with **A** or **B**.

<!-- draft
- The first time the main screen opens: the hint frames the **R** button in the footer and says that **R** opens [[Tools]].
- The first time you open [[Tools]]: the hint lists its pages: [[Game Tools]], [[Updater]] (it replaces the old Kefir Updater), [[Themes]], [[Software]], [[Tools]] and [[Kefir Settings]].
- The first time you open [[Kefir Settings]]: the hint lists the items that were in the old Ultrahand overlay: [[Overclock status]], [[40MB Memory]], [[USB 3.0]], [[Redirect Emunand saves to SD]], [[8GB DRAM status]], [[OpenPak]] and [[Translate Interface]]. It also says that DBI and the [[Homebrew App Store]] are in [[Software]].
- To show the hints again: [[Settings]] > [[General]] > [[Show first-run hints again]]. The main-screen hint returns when you go back to the main screen.
-->

## Problems
**A button does nothing.** Look at the footer: the button may have no job on this screen, or another one.

**The text keyboard does not open, or the console crashes when it opens.** The console keyboard is part of the
system. See [Troubleshooting](troubleshooting.md).
