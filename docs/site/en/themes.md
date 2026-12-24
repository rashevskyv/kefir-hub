# [[Themes]]

Download system themes for the Home menu, make your own theme from a picture, and change the look of Kefir Hub itself.

**Where:** [[Tools]] → [[Themes]]

<!-- shot: themes-list | Themes menu: Themezer, Mario BG Dark, Switch 2 Theme by alexwak, one starred favorite -->

The [[Themes]] menu has:

- [[Themezer]] — browse and download theme packs from themezer.net.
- Two ready-made packs: **Mario BG Dark** and **Switch 2 Theme by alexwak**.
- Your favorite Themezer packs, if you starred any.

## How system themes are installed

Kefir Hub downloads theme files (`.nxtheme`). The NXThemes Installer app applies them to the console.

- If NXThemes Installer is not on the memory card, Kefir Hub asks "[[NXthemes_Installer.nro not found, download now?]]".
  Choose [[Download]]; it is saved to `/switch/Switch_themes_Installer/NXThemesInstaller.nro`.
- After a theme is downloaded, Kefir Hub asks "[[Theme downloaded, install now?]]". Choose [[Install]] to open
  NXThemes Installer with the downloaded files, then finish the install there.

## Install a ready-made pack

1. Open [[Tools]] → [[Themes]].
2. Select **Mario BG Dark** or **Switch 2 Theme by alexwak** and press **A**.
3. Confirm "[[Download theme?]]" with [[Download]].
4. The pack is downloaded and unpacked to `/themes/` on the memory card.
5. Choose [[Install]] when asked, and apply the theme in NXThemes Installer.

## Download a theme from Themezer

1. Open [[Tools]] → [[Themes]] → [[Themezer]].
2. Browse the packs. Each tile shows a preview, the name and the author.
3. Press **Y** ([[Screenshot]]) to see the screenshots of the selected pack.
4. Press **A** ([[Download]]) and confirm "[[Download theme?]]".
5. Every theme of the pack is saved to `/themes/sphaira/` on the memory card, in a folder named after the pack and its author.
6. Choose [[Install]] when asked, and apply the theme in NXThemes Installer.

<!-- shot: themes-themezer-grid | Themezer grid with preview tiles, page counter in the subheading -->

| Button | Action |
|---|---|
| **A** | [[Download]] the selected pack |
| **Y** | [[Screenshot]] |
| **R** / **L** | [[Next Page]] / [[Previous Page]] |
| **ZR** / **ZL** | Jump 10 pages forward / back |
| **L3** | [[Star]] / [[Unstar]] — add the pack to favorites or remove it |
| **+** | [[Options]] |
| **B** | [[Back]] |

### Themezer options

Press **+** ([[Themezer Options]]).

| Option | What it does |
|---|---|
| [[Search]] | Search by name or keyword. |
| [[Page]] | Jump to a page number. |
| [[Tags]] | Filter by tags, for example `anime, dark`. Separate tags with spaces or commas. |
| [[Target]] | Show only themes for one screen: [[All]], [[Home Menu]], [[Lock Screen]], [[All Apps]], [[Settings]], [[Player Select]], [[User Page]], [[News]]. |
| [[Sort]] | [[Rising]], [[Trending]], [[Created]], [[Updated]], [[Downloads]] or [[Saves]]. |
| [[Order]] | [[Descending]] or [[Ascending]]. |
| [[Launch NXthemes_Installer.nro]] | Open NXThemes Installer. Shown only when it is installed. |

### Favorites

Press **L3** ([[Star]]) on a Themezer pack. It then appears in the [[Themes]] menu, so you can download it again without searching.
To remove it, select it in the [[Themes]] menu and press **L3** ([[Unstar]]).

## Make a theme from a picture

Create a Home menu theme from any image on the memory card.

1. Open the [File Browser](file-browser.md) and select an image.
2. Press **+** and choose [[Advanced]] → [[Create Switch Theme]]. (In the image viewer, [[Create Switch Theme]] is directly in the **+** menu.)
3. Frame the picture. The theme image is 1280×720.
    - **D-pad** or a stick moves the image; hold **ZL** and press up/down to zoom.
    - **A** ([[Fit Image]]) resets the view.
    - **ZR** ([[Full Screen]]) shows the full-screen preview.
4. Press **L** ([[Target]]) to choose which screen the theme is for. The default is the Home menu.
5. Press **X** ([[Theme Name]]) and **Y** ([[Author]]) to set the name and author.
6. Press **+** ([[Generate Theme]]). The theme is saved to `/themes/` as `<name>_<date>.nxtheme`.
7. If NXThemes Installer is installed, the [[Theme Created Successfully!]] screen opens:
    - hold **A** for 3 seconds to install the theme;
    - hold **Y** for 3 seconds to install it and reboot;
    - press **B** to go back to the editor.

<!-- shot: themes-creator | Theme creator: image framed on screen, top line with Theme / Author / Target -->

## Remove a theme

<!-- draft
- since v0.14.545 the [[Themes]] page has its own row [[Uninstall theme]]: A asks [[Remove the installed theme?]] ([[Back]] / [[Uninstall]]), then [[The theme is removed. Restart the console to apply it.]] ([[Later]] / [[Restart]]); NXThemes Installer is no longer needed for this
- it removes the theme layouts of the HOME menu, the user page and the player select; a system interface translation stays
- with no theme installed it only says [[No theme is installed.]]
- the first sentence of this section ("Kefir Hub has no button to remove...") is out of date: rewrite the section
-->

Kefir Hub has no button to remove an installed system theme. Use NXThemes Installer for that.
In NXThemes Installer open "Uninstall theme" in the left column:

- "Remove the current theme" brings back the default theme;
- "Uninstall everything" removes all installed theme parts.

Installing any firmware from the [Updater](updater.md) removes custom themes automatically, because themes made
for another firmware can stop the console from booting (Atmosphère error 2162-0002). Install the theme again after the update.

## Change the look of Kefir Hub

This changes Kefir Hub only, not the console's Home menu.

**Where:** [[Settings]] → [[Appearance]]

| Option | What it does | Default |
|---|---|---|
| [[Theme]] | Kefir Hub's colour theme. Built in: Abyss, Black, Black alt-icons-SP, Default, OLED Black, White. | Default |
| [[Animated waves]] | Animated waves in the bottom bar. | On |
| [[Animated background (Onyx)]] | The moving topographic lines behind the menus. Only with the theme "Onyx". | On |
| [[Kefir Hub theme options]] | [[Select Theme]] (the same list as [[Theme]]) and [[12 Hour Time]] for the clock (default: [[Off]]). | — |

Custom Kefir Hub themes (`.ini` files) placed in `/config/kefir/themes/` appear in the same list.
See also [Settings](settings.md).

<!-- draft
- new option [[Switch 2 cursor]] in [[Settings]] → [[Appearance]], default off: it draws the selection cursor as a turning four colour ring with a soft glow, like on Switch 2; it follows the corner rounding of each card
- built-in themes "Switch 2 Dark" and "Switch 2 Light" are added to the [[Theme]] list; they use the Switch 2 cursor and the Switch 2 system palette, no matter how [[Switch 2 cursor]] is set
- a custom theme can ask for the same cursor with the line `cursor_style = switch2` in its `[theme]` section
- since v0.14.746 there is a built-in theme "Onyx" in the [[Theme]] list: the look of the HOME menu replacement Onyx Shell (dark grey, round cards and dialogs, a turning four colour focus ring as on Switch 2, since v0.14.749); it takes the accent colour from `/config/onyxshell/theme.ini` when Onyx Shell is on the card; since v0.14.765 it is the default theme (a console that still had "Default" moves to it once)
- [[Animated background (Onyx)]], default on, works only with that theme: slow topographic lines behind the menus instead of the waves; a simpler drawing of them in applet mode and on Switch 2
- a custom theme gets the same shapes and lines with `cursor_style = onyx` in its `[theme]` section
- since v0.14.783 the theme also has the font of Onyx Shell (Onest) and its distances from the screen edges and between the rows
- small texts (descriptions, badges, the header) are larger than in the other themes, to read them on the small screen of a Switch Lite
- rows and cards on a page are see-through: the moving lines show behind them; dialogs and side panels stay opaque
- a setting that is on or off shows a switch instead of the words
- animations: rows fade out at the edge of a list, the scroll bar shows only while the list moves, pictures fade in, the selected tile rises over a shadow, a closed dialog or panel fades out, a page comes in again when the one above it closes
- the key hints at the bottom of the main screen and of Tools go away after 3.5 seconds without input; any button or a touch brings them back
- messages are a round pill at the bottom of the screen
- new icons for folders and files in the file lists, in every theme except "Black alt-icons-SP"; in Onyx a folder has a light tone of the accent colour
- new icons on the tiles of Tools and Game Tools, in every theme; all these icons and the marks of the App Store are shapes, not pictures, so they stay sharp on a TV
- a theme of your own can still name its pictures (`icon_folder = ...`); the names `romfs:/theme/icon_*.png` of the built-in themes give the new shapes
- all other themes look as before in everything else
- since v0.14.747 all themes have animations: the ring pops when the cursor lands, a pressed item dips, lists scroll, pages, dialogs and side panels slide in
-->

## Problems

**"Failed to download theme".** Check the internet connection and try again.

**"[[NXthemes_Installer.nro not found, download now?]]" every time.** Kefir Hub looks for NXThemes Installer at `/switch/NXThemesInstaller.nro`, `/switch/NXThemesInstaller/NXThemesInstaller.nro` and `/switch/Switch_themes_Installer/NXThemesInstaller.nro`. Let Kefir Hub download it, or move it to one of these paths.

**The console shows error 2162-0002 after a firmware update.** A theme or translation for the old firmware is still installed. See [Updater → Problems](updater.md#problems).
