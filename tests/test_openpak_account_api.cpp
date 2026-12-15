#include "openpak_account_api.hpp"

#include <cassert>
#include <cstdio>

int main() {
    using namespace sphaira::openpak;

    assert(TokenBody("a@b.c", "pa\"ss\\1") == R"({"email":"a@b.c","password":"pa\"ss\\1"})");

    assert(JsonString(R"({"token":"abc","token_type":"Bearer"})", "token") == "abc");
    assert(JsonString(R"({"x": null, "handle" : "Rashevskyv"})", "handle") == "Rashevskyv");
    assert(JsonString(R"({"x": null})", "x").empty());
    assert(JsonString(R"({"name":"a\"b\\cЖ"})", "name") == "a\"b\\c\xD0\x96");
    // a word that is a value is not a key: kind":"email" must not hide the real "email" key
    assert(JsonString(R"({"kind":"email","email":"me@x.org"})", "email") == "me@x.org");

    assert(ParseSignIn(201, R"({"token":"T1"})").kind == SignInKind::Token);
    assert(ParseSignIn(201, R"({"token":"T1"})").token == "T1");
    assert(ParseSignIn(201, "{}").kind == SignInKind::Failed);
    assert(ParseSignIn(202, "{}").kind == SignInKind::TwoFactor);
    assert(ParseSignIn(401, "").kind == SignInKind::Rejected);
    assert(ParseSignIn(403, "").kind == SignInKind::Suspended);
    assert(ParseSignIn(500, "").kind == SignInKind::Failed);

    const auto me = ParseMe(R"({"handle":"abc123","email":"me@x.org","friend_code":"SW-1111-2222-3333","friend_codes":[{"kind":"handle","code":"abc123"}]})");
    assert(me.handle == "abc123" && me.email == "me@x.org" && me.friend_code == "SW-1111-2222-3333");
    assert(ParseMe("{}").handle.empty());

    auto v = RememberProfileLink({}, {"AA", "Mom", "h1"});
    v = RememberProfileLink(std::move(v), {"BB", "Dad;|x", "h1"});
    v = RememberProfileLink(std::move(v), {"AA", "Mom", "h2"});
    assert(v.size() == 2);
    const auto text = FormatProfileLinks(v);
    assert(text == "BB|Dad  x|h1;AA|Mom|h2");
    const auto back = ParseProfileLinks(text);
    assert(back.size() == 2 && back[1].uid_hex == "AA" && back[1].handle == "h2" && back[0].name == "Dad  x");
    assert(ParseProfileLinks("junk;;|a|b").empty());
    return 0;
}
