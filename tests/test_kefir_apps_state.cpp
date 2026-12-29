#include "ui/menus/kefir/kefir_apps_state.hpp"
#include <cassert>
#include <iostream>

int main() {
    using namespace sphaira::ui::menu::kefir;

    // "Skip this update": the skipped version only; a newer one is offered again
    {
        auto text = AddSkip("", "/switch/ftpd/ftpd.nro", "1.2");
        text = AddSkip(text, "/switch/content", "abc1234");
        assert(IsSkipped(text, "/switch/ftpd/ftpd.nro", "1.2"));
        assert(!IsSkipped(text, "/switch/ftpd/ftpd.nro", "1.3"));
        assert(IsSkipped(text, "/switch/content", "abc1234"));
        assert(!IsSkipped(text, "/switch/ftpd", "1.2") && !IsSkipped("", "x", "1"));
        assert(IsSkipped("a\t1\r\nb\t2", "b", "2") && IsSkipped("a\t1\r\nb\t2", "a", "1"));
    }

    // the updater of each app: the Hub and DBI keep their own, case does not matter on the card
    const std::string hub = "/switch/kefir-hub/kefir-hub.nro";
    assert(SourceOf("/switch/kefir-hub/kefir-hub.nro", hub) == AppSource::Hub);
    assert(SourceOf("/switch/Kefir-Hub/KEFIR-HUB.nro", hub) == AppSource::Hub);
    assert(SourceOf("/switch/DBI/DBI.nro", hub) == AppSource::Dbi);
    assert(SourceOf("/switch/dbi/dbi.nro", hub) == AppSource::Dbi);
    assert(SourceOf("/switch/DBI/DBI_old.nro", hub) == AppSource::Store);
    assert(SourceOf("/switch/ftpd/ftpd.nro", hub) == AppSource::Store);
    assert(SourceOf("/hbmenu.nro", "/hbmenu.nro") == AppSource::Hub);

    // the apps of the Software menu update from their own GitHub release, found by the nro path
    assert(SourceOf("/switch/UAPlay.nro", hub) == AppSource::Github);
    assert(SourceOf("/switch/modcd/MODCD.nro", hub) == AppSource::Github);
    assert(SourceOf("/switch/NXLoad/NXLoad.nro", hub) == AppSource::Github);
    assert(GithubDownloadUrl(*FindGithubApp("/switch/nxload/nxload.nro")) == "https://github.com/Small182/NXLoad/releases/latest/download/NXLoad.nro");
    assert(SourceOf("/switch/UAPlay/UAPlay.nro", hub) == AppSource::Store);
    for (const auto& app : GITHUB_APPS) {
        assert(FindGithubApp(app.nro_path) == &app);
        assert(app.nro_path.ends_with(".nro") && (IsLauncher(app) || app.nro_path.ends_with(app.asset)));
    }
    // a launcher comes as a zip named after the release version
    const auto* cachalote = FindGithubApp("/switch/cachalote/cachalote.nro");
    assert(cachalote && IsLauncher(*cachalote) && !cachalote->in_menu && !cachalote->tile);
    assert(AssetName(*cachalote, ReleaseVersion("v0.1.2")) == "cachalote-0.1.2-switch.zip");
    assert(AssetName(*FindGithubApp("/switch/toronja.nro"), "0.9.37") == "toronja-switch-1.zip");
    const auto* uaplay = FindGithubApp("/switch/UAPlay.nro");
    assert(uaplay && uaplay->ukrainian_only);
    assert(GithubDownloadUrl(*uaplay) == "https://github.com/Small182/UAPlay-nx/releases/latest/download/UAPlay.nro");
    assert(GithubReleaseApiUrl(*uaplay) == "https://api.github.com/repos/Small182/UAPlay-nx/releases/latest");
    assert(GithubTempPath(*uaplay) == "/switch/UAPlay_new.nro");
    assert(GithubTempPath(*FindGithubApp("/switch/ModCD/ModCD.nro")) == "/switch/ModCD/ModCD_new.nro");

    // apps outside the App Store: found by path. pipensx releases on github.com/i3sey (its GitLab group stopped at 1.7.1,
    // while the App Store catalog followed GitHub: the two menus showed different "newest" versions)
    const auto* pipensx = FindGithubApp("/switch/pipensx/pipensx.nro");
    assert(pipensx && !pipensx->gitlab && pipensx->in_menu && pipensx->tile);
    assert(GithubReleaseApiUrl(*pipensx) == "https://api.github.com/repos/i3sey/pipensx/releases/latest");
    assert(GithubDownloadUrl(*pipensx) == "https://github.com/i3sey/pipensx/releases/latest/download/pipensx.nro");
    assert(SourceOf("/switch/NxThemesInstaller/NxThemesInstaller.nro", hub) == AppSource::Github);
    assert(ReleaseVersion("nxt-3.0.2") == "3.0.2");
    const auto* shop = FindGithubApp("/switch/torrentshopnx/torrentshopnx.nro");
    assert(shop && shop->in_menu && shop->tile);
    assert(GithubDownloadUrl(*shop) == "https://github.com/Langegen/TorrentShopNX/releases/latest/download/TorrentShopNX.nro");

    // Wind Waker HD: its release has no nro, so the row tells about the new version and nothing downloads it
    const auto* wwhd = FindGithubApp("/switch/wwhd/wwhd.nro");
    assert(wwhd && !wwhd->in_menu && IsTellOnly("/switch/WWHD/wwhd.nro"));
    assert(!IsTellOnly("/switch/pipensx/pipensx.nro") && !IsTellOnly("/switch/ftpd/ftpd.nro"));
    // Kefir Shell: the version of our fork's release, and the shell installs it itself. The original keeps the store's row
    const auto* shell = FindGithubApp("/switch/kefirshell/kefirshell.nro");
    assert(shell && shell->updates_itself && !shell->built_on_pc && !shell->in_menu && !shell->tile);
    assert(IsTellOnly(shell->nro_path) && GithubReleaseApiUrl(*shell) == "https://api.github.com/repos/rashevskyv/onyxshell/releases/latest");
    assert(SourceOf("/switch/onyxshell/onyxshell.nro", hub) == AppSource::Store);
    assert(SourceOf("/switch/wwhd/wwhd.nro", hub) == AppSource::Github);
    assert(GithubReleaseApiUrl(*wwhd) == "https://api.github.com/repos/centollOS/SwitchWakerHD/releases/latest");
    assert(AppStateOf("1.2.2", ReleaseVersion("v1.3.0")) == AppState::Update);
    assert(AppStateOf("1.3.0", ReleaseVersion("v1.3.0")) == AppState::Latest);

    // release tags as versions: the tags of the four repos today
    assert(ReleaseVersion("UAPlay_0.5.1") == "0.5.1");
    assert(ReleaseVersion("v1.6.0") == "1.6.0");
    assert(ReleaseVersion("2.3.0") == "2.3.0");
    assert(ReleaseVersion("latest").empty());
    assert(AppStateOf("0.5.0", ReleaseVersion("UAPlay_0.5.1")) == AppState::Update);
    assert(AppStateOf("0.5.1", ReleaseVersion("UAPlay_0.5.1")) == AppState::Latest);

    // the row: DBI 912 (Russian build) offers 921, 921 is the newest, a lower tag is never a downgrade offer
    assert(AppStateOf("912", "921") == AppState::Update);
    assert(AppStateOf("921", "921") == AppState::Latest);
    assert(AppStateOf("930", "921") == AppState::Latest);
    assert(AppStateOf("0.14.355", "0.14.356") == AppState::Update);
    assert(AppStateOf("0.14.356", "v0.14.356") == AppState::Latest);
    assert(AppStateOf("0.14.356", "") == AppState::NoInfo); // the release did not answer

    // RetroArch nightly: the buildbot's Last-Modified is the version
    const std::string built = "Mon, 26 Oct 2026 00:11:21 GMT";
    assert(HttpDateDay(built) == "2026-10-26");
    assert(HttpDateDay("Fri, 03 Jan 2025 10:00:00 GMT") == "2025-01-03");
    assert(HttpDateDay("garbage").empty());
    assert(HttpDateDay("").empty());
    assert(NightlyState(built, built) == AppState::Latest);
    assert(NightlyState("", built) == AppState::Update); // installed before the Hub kept a record
    assert(NightlyState("Sun, 25 Oct 2026 00:11:21 GMT", built) == AppState::Update);
    assert(NightlyState(built, "") == AppState::NoInfo); // the buildbot did not answer

    // the DBI language record
    assert(DbiLanguageAsset("translation_ua.bin") == "translation_ua.bin");
    assert(DbiLanguageAsset("translation_ptbr.bin\r\n") == "translation_ptbr.bin");
    assert(DbiLanguageAsset("").empty());
    assert(DbiLanguageAsset("ua").empty());
    assert(DbiLanguageAsset("translation_../x.bin").empty());
    assert(DbiLanguageAsset("translation_ua.bin.zip").empty());

    std::cout << "test_kefir_apps_state: ok\n";
    return 0;
}
