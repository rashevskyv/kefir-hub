#include "openpak_account.hpp"

#include "download.hpp"
#include "log.hpp"
#include "option.hpp"

#include <algorithm>

namespace sphaira::openpak {
namespace {

constexpr const char* kApi = "https://openpak.org/api/v1";
constexpr const char* kIni = "openpak";

// one list of handles, and four keys for each: acct_<handle>_token / _email / _name / _friend
option::OptionString g_list{kIni, "accounts", ""};
option::OptionString g_profiles{kIni, "account_profiles", ""};

auto Field(const std::string& handle, const char* what) -> option::OptionString {
    return {kIni, "acct_" + handle + "_" + what, ""};
}

auto Handles() -> std::vector<std::string> {
    std::vector<std::string> out;
    const auto s = g_list.Get();
    for (size_t start = 0; start < s.size();) {
        auto end = s.find(',', start);
        if (end == std::string::npos) {
            end = s.size();
        }
        if (end > start) {
            out.emplace_back(s.substr(start, end - start));
        }
        start = end + 1;
    }
    return out;
}

void SaveHandles(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& h : v) {
        s += (s.empty() ? "" : ",") + h;
    }
    g_list.Set(s);
}

// the first version kept one account in four flat keys: move it into the list, once
void Migrate() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    option::OptionString token{kIni, "account_token", ""};
    option::OptionString handle{kIni, "account_handle", ""};
    if (token.Get().empty() || handle.Get().empty() || !g_list.Get().empty()) {
        return;
    }
    const auto h = handle.Get();
    Field(h, "token").Set(token.Get());
    Field(h, "email").Set(option::OptionString{kIni, "account_email", ""}.Get());
    Field(h, "friend").Set(option::OptionString{kIni, "account_friend_code", ""}.Get());
    SaveHandles({h});
    for (const char* k : {"account_token", "account_handle", "account_email", "account_friend_code"}) {
        option::OptionString{kIni, k, ""}.Set("");
    }
}

auto Text(const curl::ApiResult& r) -> std::string {
    return {r.data.begin(), r.data.end()};
}

auto Get(const std::string& path, const std::string& token) -> curl::ApiResult {
    return curl::Api().ToMemory(curl::Url{std::string{kApi} + path}, curl::Bearer{token});
}

// ponytail: blocking requests on the UI thread; the sign-in and the details page are modal anyway.
auto Save(const std::string& token, const AccountInfo& a) -> void {
    auto list = Handles();
    if (std::find(list.begin(), list.end(), a.handle) == list.end()) {
        list.push_back(a.handle);
        SaveHandles(list);
    }
    Field(a.handle, "token").Set(token);
    Field(a.handle, "email").Set(a.email);
    Field(a.handle, "name").Set(a.name);
    Field(a.handle, "friend").Set(a.friend_code);
}

// 200 = saved. 401 = the token is gone for this account.
auto FetchMe(const std::string& handle, const std::string& token) -> long {
    const auto r = Get("/me", token);
    if (!r.success && !r.code) {
        return 0;
    }
    if (r.code == 200) {
        const auto a = ParseMe(Text(r));
        if (a.handle.empty()) {
            return 0;
        }
        Save(token, a);
        return 200;
    }
    if (r.code == 401 && !handle.empty()) {
        Field(handle, "token").Set("");
    }
    return r.code;
}

} // namespace

auto Accounts() -> std::vector<AccountSummary> {
    Migrate();
    std::vector<AccountSummary> out;
    for (const auto& h : Handles()) {
        out.push_back({{h, Field(h, "email").Get(), Field(h, "friend").Get(), Field(h, "name").Get()}, !Field(h, "token").Get().empty()});
    }
    return out;
}

auto AccountSignIn(const std::string& email, const std::string& password, std::string& handle_out) -> SignInKind {
    Migrate();
    auto body = TokenBody(email, password);
    const auto r = curl::Api().ToMemory(curl::Url{std::string{kApi} + "/token"}, curl::Fields{body},
        curl::Header{{"Content-Type", "application/json"}});
    body.assign(body.size(), '\0'); // the password does not stay in memory longer than the request
    if (!r.success && !r.code) {
        return SignInKind::Failed;
    }
    const auto answer = ParseSignIn(r.code, Text(r));
    log_write("[openpak] sign-in answer: %ld\n", r.code); // the code only: no body, no token
    if (answer.kind != SignInKind::Token) {
        return answer.kind;
    }
    const auto me = Get("/me", answer.token);
    const auto info = me.code == 200 ? ParseMe(Text(me)) : AccountInfo{};
    if (info.handle.empty()) {
        return SignInKind::Failed;
    }
    Save(answer.token, info);
    handle_out = info.handle;
    return SignInKind::Token;
}

void AccountSignOut(const std::string& handle) {
    if (const auto token = Field(handle, "token").Get(); !token.empty()) {
        curl::Api().ToMemory(curl::Url{std::string{kApi} + "/token"}, curl::CustomRequest{"DELETE"}, curl::Bearer{token});
    }
    auto list = Handles();
    std::erase(list, handle);
    SaveHandles(list);
    for (const char* k : {"token", "email", "name", "friend"}) {
        Field(handle, k).Set("");
    }
}

auto AccountRevokeSwitchLink(const std::string& handle) -> bool {
    const auto token = Field(handle, "token").Get();
    if (token.empty()) {
        return false;
    }
    const auto me = Get("/me", token);
    if (me.code != 200) {
        return false;
    }
    const auto platforms = ParsePlatforms(Text(me));
    if (std::find(platforms.begin(), platforms.end(), "switch") == platforms.end()) {
        log_write("[openpak] revoke: no switch link on the server (%zu platforms)\n", platforms.size());
        return true;
    }
    // a local unlink does not reach the server: the same call as "Revoke link" on openpak.org/account
    const auto r = curl::Api().ToMemory(curl::Url{std::string{kApi} + "/me/links/switch"}, curl::CustomRequest{"DELETE"}, curl::Bearer{token});
    log_write("[openpak] revoke switch link: %ld\n", r.code);
    return r.code >= 200 && r.code < 300;
}

auto AccountRefresh(const std::string& handle) -> bool {
    const auto token = Field(handle, "token").Get();
    return !token.empty() && FetchMe(handle, token) == 200;
}

auto AccountFetchDetails(const std::string& handle) -> AccountDetails {
    AccountDetails d;
    const auto token = Field(handle, "token").Get();
    if (token.empty()) {
        return d;
    }
    const auto me = Get("/me", token);
    if (me.code == 401) {
        Field(handle, "token").Set("");
    }
    if (me.code != 200) {
        return d;
    }
    const auto me_text = Text(me);
    d.me = ParseMe(me_text);
    d.email_verified = JsonTrue(me_text, "email_verified");
    d.friend_codes = ParseFriendCodes(me_text);
    d.platforms = ParsePlatforms(me_text);
    d.ok = !d.me.handle.empty();
    Save(token, d.me);
    if (const auto f = Get("/me/friends", token); f.code == 200) {
        d.friends = ParseFriends(Text(f));
    }
    if (const auto s = Get("/me/saves/storage", token); s.code == 200) {
        d.storage = ParseStorage(Text(s));
        d.storage_known = true;
    }
    return d;
}

void AccountRememberProfile(const std::string& uid_hex, const std::string& name, const std::string& handle) {
    g_profiles.Set(FormatProfileLinks(RememberProfileLink(ParseProfileLinks(g_profiles.Get()), {uid_hex, name, handle})));
}

auto AccountProfiles() -> std::vector<ProfileLink> {
    return ParseProfileLinks(g_profiles.Get());
}

} // namespace sphaira::openpak
