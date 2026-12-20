#include "openpak_account_api.hpp"
#include "openpak_accounts.hpp"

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
    const std::string me2 = R"({"display_name":"Ann","handle":"ann123","friend_codes":[{"kind":"handle","label":"OpenPak","code":"ann123"},{"kind":"switch","label":"Switch","code":"SW-1}2-3"}],"linked_platforms":[{"namespace":"switch","link_id":"x"},{"namespace":"3ds"}],"email":"a@b.c"})";
    assert(ParseMe(me2).name == "Ann");
    const auto codes = ParseFriendCodes(me2);
    assert(codes.size() == 2 && codes[1].label == "Switch" && codes[1].value == "SW-1}2-3");
    const auto plats = ParsePlatforms(me2);
    assert(plats.size() == 2 && plats[0] == "switch" && plats[1] == "3ds");
    assert(ParsePlatforms("{}").empty() && ParsePlatforms(R"({"linked_platforms":[]})").empty());

    const auto fr = ParseFriends(R"({"friends":[{"display_name":"Bob","online":true,"title_name":"Mario"},{"display_name":"Cy","online":false}]})");
    assert(fr.size() == 2 && fr[0].online && fr[0].title == "Mario" && !fr[1].online);

    const auto st = ParseStorage(R"({"connected":true,"kind":"dropbox","usage":{"allowance_used":1200,"allowance":25000000}})");
    assert(st.connected && st.kind == "dropbox" && st.used == 1200 && st.allowance == 25000000);
    assert(!ParseStorage("{}").connected);

    std::string email, pass;
    assert(SplitCredentials(" a@b.c \n pa ss ", email, pass) && email == "a@b.c" && pass == " pa ss ");
    assert(!SplitCredentials("a@b.c", email, pass) && !SplitCredentials("\nx", email, pass) && !SplitCredentials("a@b.c\n", email, pass));

    // the link record: the Hub shows profile ids with dashes, and must read back what it wrote (a console config)
    const std::string uid = "c7248a82-713d-1000-9bbd-d75f01b8eb40";
    const auto record = ParseRecord(uid);
    assert(record.size() == 1 && IsRecorded(record, uid));
    assert(MarkFor(true, true, IsRecorded(record, uid)) == AccountMark::OpenPak);
    assert(ParseRecord(FormatRecord(Remember({}, uid))) == record && Forget(record, uid).empty());
    assert(ParseRecord("junk,,123").empty() && NormId("zz").empty());
    // the link that waits for the restart after the unlink
    const auto pend = ParsePending(FormatPending(uid, "ab|cd", "Pro|file"));
    assert(pend.uid == NormId(uid) && pend.handle == "ab cd" && pend.name == "Pro|file");
    assert(ParsePending("").uid.empty() && ParsePending("junk|x|y").uid.empty() && ParsePending("nobars").uid.empty() && FormatPending("zz", "h", "n").empty());
    assert(ParsePending(FormatPending(uid, "", "")).uid == NormId(uid) && ParsePending(FormatPending(uid, "", "")).handle.empty());
    assert(RowRank(AccountMark::OpenPak) < RowRank(AccountMark::NotLinked) && RowRank(AccountMark::NotLinked) < RowRank(AccountMark::OtherLink));
    return 0;
}
