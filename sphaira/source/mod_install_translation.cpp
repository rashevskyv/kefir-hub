// Installing a translation: a mod with a passport (mod_translation.hpp). The passport gives its name, so the user is
// asked one question: what it is, whether it fits the installed game, and what it replaces.
#include "mod_install_job.hpp"

#include "mod_store.hpp"
#include "archive_extract.hpp"
#include "app.hpp"
#include "defines.hpp"
#include "forced_language.hpp"
#include "i18n.hpp"
#include "title_info.hpp"
#include "ui/option_box.hpp"

#include <algorithm>
#include <cstring>
#include <memory>

namespace sphaira::mods {
namespace {

void Read(const fs::FsPath& path, Passport& out) {
    fs::FsNativeSd fs;
    fs::File file;
    s64 size{};
    std::vector<u8> data;
    if (R_SUCCEEDED(fs.OpenFile(path, FsOpenMode_Read, &file)) && R_SUCCEEDED(file.GetSize(&size)) &&
        size <= static_cast<s64>(MAX_TRANSLATION_FILE)) {
        file.Close();
        if (R_SUCCEEDED(fs.read_entire_file(path, data))) {
            out = ReadPassport({reinterpret_cast<const char*>(data.data()), data.size()});
        }
    }
}

} // namespace

Result ReadPassports(ui::ProgressBox* pbox, Job& job) {
    std::map<std::string, Passport*> files;
    for (auto& v : job.variants) {
        if (const auto* e = PassportEntry(v)) {
            files.emplace(e->path, &v.passport);
        }
    }
    if (files.empty()) {
        R_SUCCEED();
    }
    if (!job.archive) {
        const auto parent = release::detail::Parent(job.source.s);
        for (const auto& [path, out] : files) {
            Read(fs::FsPath{parent + "/" + path}, *out);
        }
        R_SUCCEED();
    }

    // ponytail: a solid archive (7z, tar.gz) is unpacked twice for this; the catalog has only zips
    fs::FsNativeSd fs;
    const auto temp = [&files](const auto& it) {
        return "/config/kefir/tmp/passport" + std::to_string(std::distance(files.begin(), it)) + ".json";
    };
    const auto rc = archive::ExtractMapped(pbox, &fs, job.source, [&](std::string_view entry) -> std::optional<std::string> {
        const auto it = files.find(std::string{entry});
        return it == files.end() ? std::nullopt : std::optional{temp(it)};
    });
    for (auto it = files.begin(); it != files.end(); it++) {
        const fs::FsPath path{temp(it)};
        if (R_SUCCEEDED(rc)) {
            Read(path, *it->second);
        }
        fs.DeleteFile(path);
    }
    return pbox->ShouldExitResult();
}

auto FindTranslation(u64 game, const Passport& passport) -> std::optional<Mod> {
    for (auto& m : Load(game)) {
        if (SameTranslation(m.passport, passport)) {
            return std::move(m);
        }
    }
    return std::nullopt;
}

auto FindTranslation(u64 game, const Copies& copies) -> std::optional<Mod> {
    for (auto& m : Load(game)) {
        if (Has(copies, m.passport.id)) {
            return std::move(m);
        }
    }
    return std::nullopt;
}

Result SetPlace(Job& job, const std::optional<Mod>& old, const Passport& passport) {
    job.update = false;
    job.replace = old.has_value();
    job.keep_off = old && old->state == State::Off;
    job.name = old ? old->name : "";
    if (!job.name.empty()) {
        R_SUCCEED();
    }
    const auto& name = old && !old->passport.name.empty() ? old->passport.name : passport.name;
    job.name = UniqueName(TakenNames(job.game), name.empty() ? "Translation" : name);
    return old ? Rename(job.game, "", job.name) : Result{0};
}

auto InstalledVersion(u64 game) -> std::string {
    if (R_FAILED(title::Init())) {
        return {};
    }
    ON_SCOPE_EXIT(title::Exit());
    // as Game Details reads it, so both show the same version
    auto control = std::make_unique<NsApplicationControlData>();
    u64 size{};
    if (R_FAILED(nsGetApplicationControlData(NsApplicationControlSource_Storage, game, control.get(), sizeof(*control), &size)) &&
        R_FAILED(title::LoadNacp(game, control->nacp))) {
        return {};
    }
    const auto& version = control->nacp.display_version;
    std::string out{version, strnlen(version, sizeof(version))};
    // with the number of the installed update (0: the game alone): a catalog may name its archive by it
    title::MetaEntries entries;
    if (R_SUCCEEDED(title::GetMetaEntries(game, entries, title::ContentFlag_Application | title::ContentFlag_Patch))) {
        std::optional<u32> number;
        for (const auto& e : entries) {
            if (e.storageID != NcmStorageId_None) {
                number = std::max(number.value_or(0), e.meta_type == NcmContentMetaType_Patch ? e.version : 0);
            }
        }
        if (number) {
            out += " (v" + std::to_string(*number) + ")";
        }
    }
    return out;
}

auto DescribeVersion(const std::string& made_for, const std::string& installed) -> VersionText {
    VersionText out;
    if (made_for.empty() || made_for == "*") {
        return out;
    }
    out.text = "Made for game version"_i18n + " " + made_for + "\n";
    if (!installed.empty()) {
        out.text += "Installed game version"_i18n + " " + installed + "\n";
    }
    const auto warn = [&out](const std::string& text) {
        out.text += text + "\n";
        out.warning = true;
    };
    switch (CompareGame(installed, made_for)) {
        case GameVersion::Older: warn("Your game is older than this translation needs. The translation may not work."_i18n + " " + "Update the game to the required version."_i18n); break;
        case GameVersion::Newer: warn("Your game is newer than this translation. The translation may not work."_i18n); break;
        case GameVersion::Differs: warn("Your game has another version. The translation may not work."_i18n); break;
        case GameVersion::Same: case GameVersion::Unknown: break;
    }
    return out;
}

namespace {

auto NameAndVersion(const Passport& p) -> std::string {
    return p.version.empty() ? p.name : p.name + " " + p.version;
}

} // namespace

auto TranslationTitle(u64 game, const Passport& passport) -> std::string {
    auto out = NameAndVersion(passport) + "\n";
    if (R_SUCCEEDED(title::Init())) {
        if (const auto* data = title::Get(game); data && data->lang.name[0]) {
            out += std::string{data->lang.name} + "\n";
        }
        title::Exit();
    }
    return out;
}

auto TurnsOff(u64 game, const Passport& passport, const std::optional<Mod>& old) -> std::vector<std::string> {
    std::vector<std::string> out;
    if (passport.lang.empty() || (old && old->state == State::Off)) { // it stays off
        return out;
    }
    for (const auto& m : Load(game)) { // SwitchOn
        if (!m.passport.lang.empty() && m.state == State::On && !SameTranslation(m.passport, passport) && (!old || m.name != old->name)) {
            out.push_back(NameAndVersion(m.passport));
        }
    }
    return out;
}

auto ForcesLanguage(u64 game, const Passport& passport, const std::optional<Mod>& old) -> std::string {
#ifndef __SWITCH2__ // kaiHEN cannot force a language
    if (const auto i = forced_language::IndexOf(passport.language); i >= 0 && !(old && old->state == State::Off) &&
        forced_language::IndexOf(forced_language::Get(game)) != i) {
        return i18n::get(forced_language::LANGS[i].name);
    }
#endif
    return {};
}

auto DescribeInstall(u64 game, const Passport& passport, const std::optional<Mod>& old, const std::string& installed,
    bool changes_program) -> VersionText {
    auto out = DescribeVersion(passport.game_version, installed);
    if (out.warning && changes_program) {
        out.text += "It changes the program of the game: with another game version the game may not start."_i18n + "\n";
    }
    if (old) {
        out.text += "Replaces the installed translation"_i18n + ": " + NameAndVersion(old->passport) + "\n";
    }
    for (const auto& name : TurnsOff(game, passport, old)) {
        out.text += "Will be turned off"_i18n + ": " + name + "\n";
    }
    if (const auto language = ForcesLanguage(game, passport, old); !language.empty()) {
        out.text += "Force language"_i18n + ": " + language + "\n";
    }
    return out;
}

void AskTranslation(JobPtr job) {
    const auto& passport = job->variant.passport;
    const auto old = FindTranslation(job->game, passport);
    const auto about = DescribeInstall(job->game, passport, old, InstalledVersion(job->game), ChangesProgram(job->variant));
    auto message = "Install this translation?"_i18n + "\n\n" + TranslationTitle(job->game, passport) + about.text;
    message.pop_back();

    App::Push<ui::OptionBox>(message, "Back"_i18n, "Install"_i18n, about.warning ? 0 : 1, [job, old](auto op) {
        if (!op || !*op) {
            return;
        }
        if (const auto rc = SetPlace(*job, old, job->variant.passport); R_FAILED(rc)) {
            App::PushErrorBox(rc, "Install failed!"_i18n);
            return;
        }
        Install(job);
    });
}

} // namespace sphaira::mods
