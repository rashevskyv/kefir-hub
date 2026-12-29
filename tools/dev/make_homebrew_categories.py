#!/usr/bin/env python3
"""Build homebrew_categories.txt, the category table Kefir Hub uses to sort .nro apps into folders.

Run:    python make_homebrew_categories.py [--out FILE] [--store FILE] [--hbas FILE] [--games FILE]
Check:  python make_homebrew_categories.py --check [--out FILE]

Lines are f (NRO file name), n (app title), or d (EmuRadar package directory), followed by tab, key, tab, category.
Keys are lower-cased in ASCII only (as C tolower does); non-ASCII letters keep their case.
Priority when sources disagree: hand-written list > EmuRadar store > Homebrew App Store.
"""
import argparse
import json
import re
import sys
import urllib.request

STORE_URL = "https://raw.githubusercontent.com/rashevskyv/emuradar-store/main/repo.json"
HBAS_URL = "https://switch.cdn.fortheusers.org/repo.json"
GAMES_URL = "https://raw.githubusercontent.com/SubmitGame/awesome-decomp-games/main/data/games.json"

CATEGORIES = ("port", "recomp", "decomp", "emulator", "game", "tool", "installer")

# never sorted into a folder
EXCLUDE = {"hbmenu", "sphaira", "kefir-hub", "kefir hub", "kefir-updater", "kefir updater"}
# too many projects use these names
GENERIC = {"main", "game", "app", "application", "sdl2", "test", "launcher", "switch", "default",
           "port", "loader", "boot", "start", "run", "demo", "forwarder", "homebrew", "nx", "example", "browser",
           "sdl-hello",
           # one file name, different games: "tmnt" (arcade / Turtles in Time), "sotn" (Android / recomp)
           "tmnt", "sotn"}

# EmuRadar store packages whose category or text misleads (judged by eye)
STORE_FIX = {
    "decomp": """acgc-switch-port bejeweled-deluxe-nx bo2-requiem-nx centollos-switchwaker
        rashevskyv-switchwaker chaykaded-silent-hill-decomp-nx derildx-silent-hill-decomp-nx docklight
        downhill-revived dusklight eidos futurama_nx fzerogx-nx goldenballoon_nx halo-ce-universal
        heroes_lore_decomp heroes5-switch nfshp2_switch_port nx-diffuser oracles-nx outrun2-decomp
        paperboat-nx-modern perfect_dark pokeplatinum project-dam-nx-old recharged
        resident-code-veronica-nx-port sfa-nx simpsons-port slipstreamce sonic-r-nx-modern sotn-decomp
        spacecadetpinball-nx strikers sunset-port tmc warthog-switch
        the-legend-of-zelda-twilight-princess-alek-s-ultimate-nx-edition
        dusklight-nx opence-nx paperboat-nx paperboat-switch-port recharged_nx
        the-legend-of-zelda-the-minish-cap-alek-s-ultimate-nx-edition""",
    "recomp": "brextreme-nx cvhd-recomp mp2-nx sh3-nx shank2-nx tmnt-port tmnt-turtles-in-time-reshelled-recompiled hard-corps-uprising-recompiled",
    "port": """funkin jazz2 jet-set-radio-nx mbhaxe-switch nfsmw-nx nx-vvvvvv openaok openblack
        openblops-nx recompnx sonadvance-nx sonic3air sonic_allstars_nx sleepingdogs_nx
        the-legend-of-zelda-link-s-awakening-dx-hd-alek-s-ultimate-nx-edition war1gus-nx-modern
        wargus-nx-modern zomboid-switch pokerecomp cpymo fulldex pokemon-ds-widescreen pokemon-fulldex 3dnewland""",
    "game": "switch-shot",
    "emulator": """cemu-nx dekopon dolphin-nx duckstation raikopon tico-fceumm
        ppsspp-switch-community-build
        drasticds_nx hayatog-armsx2-nx palindromicbreadloaf-armsx2-nx nethersx2_nx""",
    "tool": """2on1-installer acnh-power-pockets amiigo betterbedrock-nx dbi green-nx localsend-nx monhex
        nextendo-status nx-mcp nx-remote-play nx2-brerun nxcloud nxdock opennow-switch patchwork-nx
        pokeswitch rune songate switch-discord-activity switch-frame-tap switch-retro-offline
        switch2-gamevault switchdeck switchmx switchromm themezer-nx ue4cfgdumper
        yamanx zelda-save-editor zerodroid amberlith eff1gy switchpluginmanager trophynx portzone-nx
        emulanders greeny ligh_is_green iz2s-platform nexus-usb-hats amiipad ankinx chatnx cddaforswitch
        h3h-backgrounds hk-checker joyoff nx-activity-log nx-js nxsimpledownloader ouncemtp kicknx
        gamepad-media-center-aggregator onyxshell playguard playlog polonx-switchu switchaircast
        switch-playtime-tracker tegraburn-nx firefonx yamu-nx nexvyn-os-nx kaihen autorunhq-autorun
        danfromtico-autorun danfromtico-wine-nx qret-autorun""",
    "installer": "nxload torrentshopnx pipensx cyberfoil",
}

# Homebrew App Store "game" entries that are ports; every other "game" entry stays "game"
HBAS_FIX = {
    "port": """2048 AlephOne Aquaria ArkanoidNX Bejeweled-NX BrogueCE Cannonball_Switch CenaNX
        Clanbomber Classof09 ClawSwitch Commander-Keen DDLC DevilutionX DinoRunNX Enigma
        Evolution_saved_me_NX FNFSwitchFunkin FNFVSliceNX FinalFantasyIV Flare-Switch-port
        FunkinRewritten GirlsAreWeirdNX HCL-switch HuntfortheShadowRider Hurrican Kartswitch
        Kens-Labyrinth Klooni1010 Lugaru McOsu-NX MegaZeux MethaneBros NaziZombiesPortable
        ONScripterNX Tsukihime Odamex OpenAoK OpenArenaNX OpenJazzNX OpenSupaplex OpenTTD Openlara
        PixelWheels Q3ArenaNX QuakespasmNX REDRIVER2 REminiscence RingRacers SDLPoP SRB2Kart
        SealedBite Serious-Engine-TFE Serious-Engine-TSE Sonic3-AIR SuperSquatSim SuperTuxMilestone1
        SwitchFishingDemo SystemShock Taisei taisei Vanilla-Conquer VoyagerNX Wolf4SDL-Switch abuse
        avp blobby bs cannonball d1x-switch d2x-switch devilution-nx dhewm3 doom64 dxxrebirth eduke32
        f2bgl fheroes2 gzdoom hode hota ioquake3nx iwbtgrt jumpnbump julius kgdoom liero manaplus
        max_nx meritous mirrormagic nx-vvvvvv nxengine nxquake nxquake2 openfodder openmw openrct2
        pal postal rawgl renpy-switch residualvm rocksndiamonds solarus sonicroboblast2 stepmania-nx
        supermariowar-nx wiiero xash3d-switch xash3d-switch-decay xash3d-switch-dmc
        xash3d-switch_Blue_Shift xash3d-switch_Opposing_Force xrick Doom NXBlood EasyRPGplayer""",
    "decomp": "CSE2 Sonic-CD halo-ce-universal",
    "game": "UMSDPong TicTacToeNX",
    "tool": "Chocolate-Doom-Launcher",
}

# apps no catalog has or has wrong: (nro file name, title, category); these win over everything
MANUAL = [
    # Atmosphere and the Kefir package
    ("daybreak", "Daybreak", "tool"), ("haze", "USB File Transfer", "tool"),
    ("reboot_to_payload", "Reboot to Payload", "tool"), ("NXThemesInstaller", "NXThemes Installer", "tool"),
    ("NX-Activity-Log", "NX Activity Log", "tool"),
    # Kefir Hub GITHUB_APPS
    ("UAModDownloader", "UAModDownloader", "tool"), ("UAPlay", "UAPlay", "tool"), ("ModCD", "ModCD", "tool"),
    ("SimpleModDownloader", "SimpleModDownloader", "tool"), ("NXLoad", "NXLoad", "installer"),
    ("TorrentShopNX", "TorrentShopNX", "installer"), ("pipensx", "pipensx", "installer"),
    ("wwhd", "Wind Waker HD", "recomp"),
    # recompilation projects kept on this computer
    ("HogsOfWar", "Hogs of War", "recomp"), ("zoe2", "Zone of the Enders: The 2nd Runner", "recomp"),
    ("clx", "Conker: Live & Reloaded", "recomp"), ("clx-deko3d", "Conker: Live & Reloaded", "recomp"),
    ("hcu", "Hard Corps: Uprising", "recomp"),
    ("NX-MCP-Launcher", "NX MCP Launcher", "tool"), ("kefirshell", "Kefir Shell", "tool"),
    ("NX-Zain-Installer", "NX Zain Installer", "tool"),
    ("DBI", "DBI", "tool"), ("tinfoil", "Tinfoil", "installer"), ("CyberFoil", "CyberFoil", "installer"),
    ("Goldleaf", "Goldleaf", "installer"), ("Awoo-Installer", "Awoo Installer", "installer"),
    ("2on1-installer", "2on1 Installer", "installer"),
    # well-known tools (release asset names checked on GitHub)
    ("HekateToolbox", "Hekate Toolbox", "tool"), ("JKSV", "JKSV", "tool"), ("Checkpoint", "Checkpoint", "tool"),
    ("ftpd", "ftpd", "tool"), ("aio-switch-updater", "All-in-One Switch Updater", "tool"),
    ("linkalho", "linkalho", "tool"), ("nxdumptool", "nxdumptool", "tool"),
    ("Fizeau", "Fizeau", "tool"), ("Breeze", "Breeze", "tool"),
    ("EdiZon", "EdiZon", "tool"), ("Moonlight-Switch", "Moonlight", "tool"), ("Amiigo", "Amiigo", "tool"),
    # emulators
    ("retroarch_switch", "RetroArch", "emulator"), ("PPSSPP_GL", "PPSSPP", "emulator"),
    ("mgba", "mGBA", "emulator"), ("dolphin", "Dolphin", "emulator"),
]


def lower(text):
    return "".join(c.lower() if c.isascii() else c for c in " ".join(text.split()))


def repo_of(url):
    found = re.search(r"github\.com/([^/]+/[^/#?\s]+)", url or "", re.I)
    return found.group(1).lower().removesuffix(".git") if found else None


def load(path, url):
    if path:
        with open(path, "rb") as file:
            return json.load(file)
    with urllib.request.urlopen(url, timeout=60) as response:
        return json.load(response)


def text_category(package):
    for category in ("recomp", "decomp"):
        if category in package["name"].lower():
            return category
    text = " ".join(str(package.get(key, "")) for key in ("title", "description", "details"))
    text = re.sub(r"https?://\S+", " ", text)
    if re.search(r"recomp(?!ress)", text, re.I):
        return "recomp"
    if re.search(r"decomp(?!ress)", text, re.I):
        return "decomp"
    return "port"


def build(store, hbas, games):
    """Return (lines, dropped) from the parsed JSON of the three sources."""
    kinds = {}
    for game in games["games"]:
        category = {"static-recomp": "recomp", "decompilation": "decomp"}.get(game.get("type"))
        if category and game.get("repo"):
            kinds.setdefault(game["repo"].lower(), set()).add(category)

    def by_repo(package):
        found = kinds.get(repo_of(package.get("url")), set())
        return next(iter(found)) if len(found) == 1 else None

    def fixes(table):
        return {name: category for category, names in table.items() for name in names.split()}

    keys = {}  # (kind, key) -> (rank, {categories})

    def add(rank, nro, title, category, directory=""):
        nro = lower(nro).removesuffix(".nro")
        title = lower(title)
        if nro in EXCLUDE or title in EXCLUDE:
            return
        for kind, key in (("f", nro), ("n", title), ("d", lower(directory))):
            if not key:
                continue
            old_rank, categories = keys.get((kind, key), (0, set()))
            if rank > old_rank:
                keys[kind, key] = (rank, {category})
            elif rank == old_rank:
                categories.add(category)

    for packages, rank in ((store["packages"], 2), (hbas["packages"], 1)):
        fix = fixes(STORE_FIX if rank == 2 else HBAS_FIX)
        for package in packages:
            binary = package.get("binary", "")
            if not binary.lower().endswith(".nro"):
                continue
            category = fix.get(package["name"])
            if not category and rank == 2:
                category = {"emu": "emulator", "port": "port"}.get(package["category"], "tool")
                if category == "port":
                    category = by_repo(package) or text_category(package)
            elif not category:
                category = {"game": "game", "emu": "emulator"}.get(package["category"], "tool")
            if rank == 1 and category == "port":
                category = by_repo(package) or category
            parts = re.split(r"[\\/]", binary)
            directory = parts[-2] if rank == 2 and len(parts) > 2 and parts[-2].lower() != "switch" else ""
            add(rank, parts[-1], package.get("title", ""), category, directory)
    for nro, title, category in MANUAL:
        add(3, nro, title, category)

    lines, dropped = [], []
    for (kind, key), (_, categories) in sorted(keys.items()):
        if key in GENERIC:
            dropped.append(f"{kind} {key}: generic or shared name")
        elif len(categories) > 1:
            dropped.append(f"{kind} {key}: {', '.join(sorted(categories))}")
        else:
            lines.append(f"{kind}\t{key}\t{categories.pop()}")
    return sorted(lines), dropped


def check(path):
    with open(path, "rb") as file:
        data = file.read()
    assert b"\r" not in data and data.endswith(b"\n"), "line endings must be LF"
    lines = data.decode("utf-8").split("\n")[:-1]
    assert lines == sorted(lines), "not sorted"
    table = {}
    for line in lines:
        kind, key, category = line.split("\t")
        assert kind in ("f", "n", "d") and key == lower(key) and category in CATEGORIES, line
        assert (kind, key) not in table, "duplicate key: " + line
        table[kind, key] = category
    for nro, category in {"dbi": "tool", "retroarch_switch": "emulator", "jksv": "tool", "daybreak": "tool",
                          "dusklight": "decomp", "wwhd": "recomp", "nxthemesinstaller": "tool",
                          "gzdoom": "port", "pipensx": "installer", "nxload": "installer",
                          "torrentshopnx": "installer", "cyberfoil": "installer", "goldleaf": "installer",
                          "tinfoil": "installer", "dolphin": "emulator"}.items():
        assert table.get(("f", nro)) == category, f"{nro}: {table.get(('f', nro))}, expected {category}"
    for key in EXCLUDE:
        assert ("f", key) not in table and ("n", key) not in table, key + " must be left out"
    print(f"OK: {len(lines)} lines")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", default="homebrew_categories.txt")
    parser.add_argument("--store")
    parser.add_argument("--hbas")
    parser.add_argument("--games")
    parser.add_argument("--check", action="store_true", help="check an existing table and exit")
    args = parser.parse_args()
    sys.stdout.reconfigure(errors="replace")
    if args.check:
        check(args.out)
        return
    lines, dropped = build(load(args.store, STORE_URL), load(args.hbas, HBAS_URL), load(args.games, GAMES_URL))
    with open(args.out, "w", encoding="utf-8", newline="\n") as file:
        file.write("".join(line + "\n" for line in lines))
    for category in CATEGORIES:
        count = {kind: sum(line.startswith(kind) and line.endswith("\t" + category) for line in lines) for kind in "fn"}
        print(f"{category}: {count['f']} file keys, {count['n']} title keys")
    print(f"total {len(lines)}; dropped {len(dropped)}:")
    print("\n".join(dropped))


if __name__ == "__main__":
    main()
