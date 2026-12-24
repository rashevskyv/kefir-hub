// Host test for sphaira/include/sd_bundle_rules.hpp

#include "sd_bundle_rules.hpp"

#include <cassert>
#include <cstdio>

int main() {
    using namespace sphaira::sd_bundle;

    assert(IsBundleName("Pikmin 4 - Russian Translation.kefir-sd.tar"));
    assert(!IsBundleName(".kefir-sd.tar"));
    assert(!IsBundleName("Game [0100B7C00933A000][v0].nsp"));
    assert(IsZipBundleName("WW HD - UA.kefir-sd.zip"));
    assert(!IsZipBundleName(".kefir-sd.zip"));
    assert(!IsBundleName("WW HD - UA.kefir-sd.zip"));        // the USB path reads tar only

    // the install drive: a tar streams, zip/7z/rar are copied first, the rest is no archive.
    assert(IsTarStream("a.TAR.GZ") && IsTarStream("a.kefir-sd.tar") && !IsTarStream("a.gz"));
    assert(IsDropArchive("a.Zip") && IsDropArchive("a.7z") && !IsDropArchive("a.nsp") && !IsDropArchive(".zip"));

    // the backend's rules (release_bundle.archive_rules): folder prefixes and exact renames.
    const auto rules = ParseRules("sdcard/switch/\tswitch/\r\nfont.pak_duckbill\tatmosphere/contents/X/romfs/p.pak\n\tbad\nnotab\n");
    assert(rules.size() == 2);
    assert(rules[0].src == "sdcard/switch/" && rules[0].dst == "switch/");

    assert(MapEntry("sdcard/switch/port/port.nro", rules) == "switch/port/port.nro");
    assert(MapEntry("./sdcard\\switch\\port\\a b.bin", rules) == "switch/port/a b.bin");
    assert(MapEntry("font.pak_duckbill", rules) == "atmosphere/contents/X/romfs/p.pak");
    assert(!MapEntry("readme.txt", rules));                 // not part of the option
    assert(!MapEntry("sdcard/switch/", rules));              // the folder itself
    assert(!MapEntry("sdcard/switch/../../evil", rules));    // never leaves the microSD
    assert(!MapEntry("sdcard/switchy/x", rules));            // a prefix is a whole folder

    assert(CleanEntry("./atmosphere/contents/a") == "atmosphere/contents/a");
    assert(CleanEntry("/abs") == "abs");                     // like the other archive paths

    assert(IsWritable("switch/port/port.nro"));
    assert(IsWritable("atmosphere/contents/0100B7C00933A000/romfs/a.bin"));
    assert(!IsWritable("Nintendo/Contents/registered/x"));
    assert(!IsWritable("emuMMC/RAW1/x"));
    assert(!IsWritable(".kefir/rules"));
    assert(!IsWritable("../x"));
    assert(!IsWritable("bootloader/hekate_ipl.ini"));
    assert(!IsWritable("BOOTLOADER/hekate_ipl.ini"));        // FAT ignores the letter case
    assert(!IsWritable("nintendo/Contents/x") && !IsWritable("EMUMMC/x"));
    assert(IsWritable("bootloaders/x"));                     // a whole folder name, not a prefix

    // a mod archive (no .kefir-sd.*) writes only into the mod folders.
    assert(PolicyFor("Mod.zip") == Policy::Plain && PolicyFor("Mod.7z") == Policy::Plain && PolicyFor("Mod.tar.gz") == Policy::Plain);
    assert(PolicyFor("A - UA.kefir-sd.tar") == Policy::Bundle && PolicyFor("A - UA.kefir-sd.zip") == Policy::Bundle);
    assert(IsPlainWritable("switch/app/app.nro"));
    assert(IsPlainWritable("Switch/app/app.nro"));
    assert(IsPlainWritable("atmosphere/contents/0100B7C00933A000/cheats/a.txt"));
    assert(IsPlainWritable("ATMOSPHERE/Contents/0100B7C00933A000/romfs/a.bin"));
    assert(IsPlainWritable("atmosphere/exefs_patches/Mod 60fps/0100B7C00933A000.ips"));
    assert(!IsPlainWritable("atmosphere/config/system_settings.ini"));
    assert(!IsPlainWritable("atmosphere/package3"));
    assert(!IsPlainWritable("atmosphere/contents"));          // the folder name alone is no file inside it
    assert(!IsPlainWritable("atmosphere/contents_x/a"));
    assert(!IsPlainWritable("switchx/a"));
    assert(IsPlainWritable("config/kefir/folder_sync.d/totk-ua.json")); // auto-update of a translation
    assert(!IsPlainWritable("config/kefir/config.ini"));
    assert(!IsPlainWritable("config/kefir/folder_sync.d/../config.ini"));
    assert(!IsPlainWritable("config/sys-clk/config.ini"));
    assert(!IsPlainWritable("payload.bin"));
    assert(!IsPlainWritable("bootloader/hekate_ipl.ini"));
    assert(!IsPlainWritable("Mod-1.0/atmosphere/contents/a")); // a wrapper folder is not stripped
    assert(!IsPlainWritable("../switch/a"));

    assert(IsCopyListTarget("/bootloader/hekate_ipl.ini"));
    assert(IsCopyListTarget("/atmosphere/exefs_patches/x/a.ips"));
    assert(IsCopyListTarget("/Switch/app.nro"));            // FAT: any letter case
    assert(IsCopyListTarget("/config/kefir/a.ini"));
    assert(IsCopyListTarget("/payload.bin"));
    assert(!IsCopyListTarget("/Nintendo/Contents/a"));
    assert(!IsCopyListTarget("/emuMMC/RAW1/a"));
    assert(!IsCopyListTarget("/switch/../Nintendo/a"));
    assert(!IsCopyListTarget("/switch\\..\\Nintendo\\a"));
    assert(!IsCopyListTarget("switch/a"));                  // not absolute
    assert(!IsCopyListTarget("/switch/"));                  // a folder, not a file
    assert(!IsCopyListTarget("/switch"));                   // the folder name alone
    assert(!IsCopyListTarget("/boot.dat"));
    assert(!IsCopyListTarget("/switchx/a"));
    assert(IsCopyListSource("/kefir/a/b.bin") && IsCopyListSource("kefir/a"));
    assert(!IsCopyListSource("/kefir/../x") && !IsCopyListSource("../x"));

    assert(IsSaveData("switch/simpsons/save/slot1.bin"));
    assert(IsSaveData("switch/dkc1/Saves/a"));
    assert(!IsSaveData("switch/port/save"));                 // a file named "save" is data
    assert(!IsSaveData("switch/port/savegame_icons/a.png"));

    std::printf("ok  sd_bundle_rules: all checks passed\n");
    return 0;
}
