#include "openpak_account.hpp"

#include "download.hpp"
#include "log.hpp"
#include "option.hpp"

namespace sphaira::openpak {
namespace {

constexpr const char* kApi = "https://openpak.org/api/v1";

option::OptionString g_token{"openpak", "account_token", ""};
option::OptionString g_handle{"openpak", "account_handle", ""};
option::OptionString g_email{"openpak", "account_email", ""};
option::OptionString g_friend{"openpak", "account_friend_code", ""};
option::OptionString g_profiles{"openpak", "account_profiles", ""};

auto Text(const curl::ApiResult& r) -> std::string {
    return {r.data.begin(), r.data.end()};
}

void Forget() {
    g_token.Set("");
    g_handle.Set("");
    g_email.Set("");
    g_friend.Set("");
}

// ponytail: blocking request on the UI thread; the sign-in box is modal anyway.
auto FetchMe(const std::string& token) -> long {
    const auto r = curl::Api().ToMemory(curl::Url{std::string{kApi} + "/me"}, curl::Bearer{token});
    if (!r.success) {
        return 0;
    }
    if (r.code == 200) {
        const auto a = ParseMe(Text(r));
        if (a.handle.empty()) {
            return 0;
        }
        g_token.Set(token);
        g_handle.Set(a.handle);
        g_email.Set(a.email);
        g_friend.Set(a.friend_code);
    }
    return r.code;
}

} // namespace

auto AccountSignedIn() -> bool {
    return !g_token.Get().empty() && !g_handle.Get().empty();
}

auto AccountInfoSaved() -> AccountInfo {
    return {g_handle.Get(), g_email.Get(), g_friend.Get()};
}

auto AccountSignIn(const std::string& email, const std::string& password) -> SignInKind {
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
    return FetchMe(answer.token) == 200 ? SignInKind::Token : SignInKind::Failed;
}

void AccountSignOut() {
    if (const auto token = g_token.Get(); !token.empty()) {
        curl::Api().ToMemory(curl::Url{std::string{kApi} + "/token"}, curl::CustomRequest{"DELETE"}, curl::Bearer{token});
    }
    Forget();
}

auto AccountRefresh() -> bool {
    const auto token = g_token.Get();
    if (token.empty()) {
        return false;
    }
    const auto code = FetchMe(token);
    if (code == 401) {
        Forget();
    }
    return code == 200;
}

void AccountRememberProfile(const std::string& uid_hex, const std::string& name) {
    if (!AccountSignedIn()) {
        return;
    }
    g_profiles.Set(FormatProfileLinks(RememberProfileLink(ParseProfileLinks(g_profiles.Get()), {uid_hex, name, g_handle.Get()})));
}

auto AccountProfiles() -> std::vector<ProfileLink> {
    return ParseProfileLinks(g_profiles.Get());
}

} // namespace sphaira::openpak
