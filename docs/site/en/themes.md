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
5. Every theme of the pack is saved to `/themes/sphaira/` on the memory card, in a folder named after the pack and its author, in Latin letters. When the name had to change, the folder also has the number of the pack.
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

<!-- draft
- (v0.14.784) a page that did not load (no network, the site does not answer): **A** is [[Try again]]; the page also loads again by itself when you come back to the menu
-->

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

The [[Themes]] page has the row [[Uninstall theme]]. Pressing **A** on [[Uninstall theme]] opens a confirmation prompt asking [[Remove the installed theme?]] with [[Back]] and [[Uninstall]]. Selecting [[Uninstall]] removes the theme and restarts the console at once; the console starts with its default look. If no theme is installed, it shows only [[No theme is installed.]].

This removes the theme of the HOME menu, the user page and the player select, and the font of the theme. A system interface translation stays. If one of the files cannot be removed, Kefir Hub puts the others back, names that file and does not restart.

Installing any firmware from the [Updater](updater.md) removes custom themes automatically, because themes made
for another firmware can stop the console from booting (Atmosphère error 2162-0002). Install the theme again after the update.

## Change the look of Kefir Hub

This changes Kefir Hub only, not the console's Home menu.

**Where:** [[Settings]] → [[Appearance]]

| Option | What it does | Default |
|---|---|---|
| [[Theme]] | Kefir Hub's colour theme. Built in: Onyx, Abyss, Black, Black alt-icons-SP, Default, OLED Black, White, Switch 2 Dark and Switch 2 Light. | Onyx |
| [[Animated waves]] | Animated waves in the bottom bar. Onyx does not draw them while [[Animated background (Onyx)]] is on. | On |
| [[Animated background (Onyx)]] | Slow moving map lines behind the menus. Works only with the Onyx theme. Applet mode and Switch 2 draw a simpler version. | On |
| [[Switch 2 cursor]] | Draws the selection cursor as a turning four-colour ring with a soft glow, like on Switch 2. The Switch 2 Dark and Switch 2 Light themes always use it. | Off |
| [[Kefir Hub theme options]] | [[Select Theme]] (the same list as [[Theme]]) and [[12 Hour Time]] for the clock (default: [[Off]]). | — |

A new Kefir Hub starts with Onyx. An update keeps the theme that you had; to get Onyx, choose it in [[Theme]].

**Onyx** looks and moves like Onyx Shell: dark grey, round cards and dialogs, and a turning four-colour ring around the selected item. Rows and cards are see-through, so the moving lines show behind them. When Onyx Shell is on the memory card, the accent colour comes from its file `/config/onyxshell/theme.ini`.

Two things work the same in every theme:

- Messages appear as a round pill at the bottom of the screen.
- Button hints at the bottom of the main screen and of [[Tools]] hide after 3.5 seconds. Press any button or touch the screen to show them again.

**Your own themes.** Put `.ini` theme files in `/config/kefir/themes/`; they appear in the same list. A theme can name its own pictures (such as `icon_folder = ...`). To get the ring cursor in your theme, write `cursor_style = switch2` or `cursor_style = onyx` in its `[theme]` section.

See also [Settings](settings.md).

## Problems

**"Failed to download theme".** Check the internet connection and try again.

**"[[NXthemes_Installer.nro not found, download now?]]" every time.** Kefir Hub looks for NXThemes Installer at `/switch/NXThemesInstaller.nro`, `/switch/NXThemesInstaller/NXThemesInstaller.nro` and `/switch/Switch_themes_Installer/NXThemesInstaller.nro`. Let Kefir Hub download it, or move it to one of these paths.

**The console shows error 2162-0002 after a firmware update.** A theme or translation for the old firmware is still installed. See [Updater → Problems](updater.md#problems).
