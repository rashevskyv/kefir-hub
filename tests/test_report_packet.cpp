#include "report/report_packet.hpp"
#include <cassert>
#include <iostream>

using namespace sphaira::report;

static bool Has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

// text that must pass through the scrubber unchanged
static void Intact(const std::string& s) {
    const auto out = Scrub(s);
    if (out != s) {
        std::cerr << "changed: [" << s << "] -> [" << out << "]\n";
    }
    assert(out == s);
}

int main() {
    // ---- harmless text stays ----
    Intact("[ERROR] Failed to launch | Code: 0x2002FFFF Module: 2 (Fs) Description: 2");
    Intact("Kefir Hub 0.14.733 firmware 21.0.0 Atmosphere 1.8.0|E Kefir 802");
    Intact("[FTP] mounted sdmc: -> /switch/kefir-hub/kefir-hub.nro");
    Intact("[roms] no cover from https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_Game_Boy/master/Named_Boxarts/Tetris.png (404)");
    Intact("[CURL] updated host: https://api.github.com/repos/rashevskyv/kefir-hub/releases/latest");
    Intact("[FTP] port 5000 unavailable: bind failed, errno 98, BSD result 0x1");
    Intact("[ERROR] ... | Code: 0x%X Module: %s Description: %u");
    Intact("[00:01:02 12.345] -> thread core 2 prio 0x3B: 0x0");
    Intact("version 0.14.733.1 build 1.2.3.4.5");

    // ---- URLs ----
    // a non-public host: nothing after the scheme stays (user info, host, port, path, query)
    assert(Scrub("[CURL] diropen url: https://bob:s3cr3t@dav.example.org:8443/remote.php/dav/files/bob/?token=abc&x=1")
        == "[CURL] diropen url: https://***");
    assert(Scrub("[CURL] encoded url: smb://admin:hunter2@192.168.1.50/games/x.nsp [vs]: smb://192.168.1.50/games/x.nsp")
        == "[CURL] encoded url: smb://*** [vs]: smb://***");
    assert(Scrub("[CURL] NLST failed for listing FTP: ftp://pi:raspberry@192.168.0.51:5000/roms/")
        == "[CURL] NLST failed for listing FTP: ftp://***");
    assert(Scrub("[web] exit reason 3, last url: http://kefir.local/login?session=zzz#top")
        == "[web] exit reason 3, last url: http://***");
    // a password with / ? # in it cannot end the user info early
    assert(Scrub("ftp://me:p@ss@example.net/x") == "ftp://***");
    assert(Scrub("ftp://me:pa/ss?w#rd@example.net/x") == "ftp://***");
    assert(Scrub("https://dav.example.org/remote.php/dav/files/bob/x") == "https://***");
    assert(Scrub("http://[::1]:8080/a") == "http://***");
    assert(Scrub("https://evilgithub.com/a") == "https://***");
    assert(Scrub("https://github.com.evil.net/a") == "https://***");
    // a public host keeps host and path; user info and query still go
    assert(Scrub("https://api.github.com/repos/a/b?access_token=xyz") == "https://api.github.com/repos/a/b?***");
    assert(Scrub("https://x.switch.customfw.xyz/a") == "https://x.switch.customfw.xyz/a");
    assert(Scrub("https://bob:pw@github.com:443/a/b?q=1#top") == "https://***@github.com:443/a/b?***#***");
    assert(Scrub("https://github.com/a/b#readme") == "https://github.com/a/b#***");

    // ---- secrets ----
    assert(Scrub("password=hunter2&mode=1") == "password=***"); // unquoted: to the next whitespace
    assert(Scrub("token: a,b,c next") == "token: *** next");   // a comma is part of the value
    assert(Scrub("Password: hunter2 next") == "Password: ***");
    assert(Scrub("password: my secret phrase\nline 2") == "password: ***\nline 2"); // the rest of the line
    assert(Scrub("secret = a b c") == "secret = ***");
    assert(Scrub("key: a b c") == "key: *** b c");
    assert(Scrub("{\"token\":\"abc def\",\"ok\":1}") == "{\"token\":***,\"ok\":1}");
    assert(Scrub("Authorization: Bearer abc123\nnext line") == "Authorization: ***\nnext line");
    assert(Scrub("master_key = 0123456789abcdef") == "master_key = ***");
    assert(Scrub("secret:abc") == "secret:***");
    assert(Scrub("\t[USBHSFS] /dev vid:0781 pid:5583 name: usb0 serial: 0123ABCD man: SanDisk")
        == "\t[USBHSFS] /dev vid:0781 pid:5583 name: usb0 serial: *** man: SanDisk");
    assert(Scrub("the password was wrong") == "the password was wrong"); // no = or : after the word
    assert(Scrub("key:") == "key:");                                    // nothing to hide
    // a keyword starts at a word boundary or after _ or -
    Intact("bypass: x");
    Intact("hotkey: ZL");
    Intact("monkey=1");
    assert(Scrub("api_key: x") == "api_key: ***");
    assert(Scrub("apikey=abc") == "apikey=***");
    assert(Scrub("x-api-key: abc") == "x-api-key: ***");
    // a quoted value: closing quote, \" inside, or the end of the line
    assert(Scrub("password: \"abc\" next") == "password: *** next");
    assert(Scrub("password: \"ab\\\"c d\" next") == "password: *** next");
    assert(Scrub("password: \"abc def\nnext line") == "password: ***\nnext line");
    assert(Scrub("{\"token\":\"abc\\\"") == "{\"token\":***");

    // ---- account data (real log formats; UidHex is %08x-%04x-%04x-%04x-%04x%08x) ----
    const std::string U1 = "0123abcd-4567-89ab-cdef-0123456789ab"; // what UidHex prints
    const std::string U2 = "fedcba98-7654-3210-fedc-ba9876543210";
    assert(Scrub("[USER] created Rashevsky Viktor\n") == "[USER] created ***\n");
    assert(Scrub("[USER] refuse DeleteUser: last remaining profile " + U1 + "\n") == "[USER] refuse DeleteUser: last remaining profile ***\n");
    assert(Scrub("[USER] DeleteRegistrationInfoLocally 0x80000 uid " + U1 + " (continue)\n") == "[USER] DeleteRegistrationInfoLocally 0x80000 uid *** (continue)\n");
    assert(Scrub("[USER] DeleteRegistrationInfoLocally ok uid " + U1 + "\n") == "[USER] DeleteRegistrationInfoLocally ok uid ***\n");
    assert(Scrub("[USER] GetBaasAccountAdministrator 0x1 uid " + U1 + " (continue)\n") == "[USER] GetBaasAccountAdministrator 0x1 uid *** (continue)\n");
    assert(Scrub("[USER] DeleteUser 0x1 uid " + U1 + "\n") == "[USER] DeleteUser 0x1 uid ***\n");
    assert(Scrub("[USER] deleted " + U1 + "\n") == "[USER] deleted ***\n");
    assert(Scrub("[USER] staged TE link baas=" + U1 + ".dat nas_files=2\n") == "[USER] staged TE link baas=***.dat nas_files=2\n");
    assert(Scrub("[USER] Replace onto live uid " + U1 + " (pack uid " + U2 + " nas 1a2b3c4d5e6f7a8b); name/avatar only, no TE link\n")
        == "[USER] Replace onto live uid *** (pack uid *** nas ***); name/avatar only, no TE link\n");
    assert(Scrub("[USER] Create new uid for pack " + U2 + " nas 1a2b3c4d5e6f7a8b\n") == "[USER] Create new uid for pack *** nas ***\n");
    assert(Scrub("[USER] Replace: pack uid " + U2 + " is already on this console\n") == "[USER] Replace: pack uid *** is already on this console\n");
    assert(Scrub("[USER] play events collect 0x0 for " + U1 + "\n") == "[USER] play events collect 0x0 for ***\n");
    // 0x + 32 hex (app.cpp, save_menu.cpp) and the raw form after "uid"
    assert(Scrub("[ACC] found uid: 0x0123456789ABCDEF0123456789ABCDEF\n") == "[ACC] found uid: ***\n");
    assert(Scrub("[ACC] base  uid: 0x0123456789ABCDEF0123456789ABCDEF\n") == "[ACC] base  uid: ***\n");
    assert(Scrub("[SAVE] account uid is not found: 0x0123456789ABCDEF0123456789ABCDEF\n") == "[SAVE] account uid is not found: ***\n");
    assert(Scrub("pack uid=0123456789ABCDEF0123456789ABCDEF.") == "pack uid=***.");
    // debug data stays: rights id, NCA id, md5
    Intact("[NCA] 0123456789abcdef0123456789abcdef.nca installed");
    Intact("rights id 0123456789abcdef0123456789abcdef md5 d41d8cd98f00b204e9800998ecf8427e");
    Intact("[USER] Create new uid for pack");

    // ---- backup file names carry the nickname: <stamp>_<nickname>_<status>.kefir-user.zip ----
    assert(Scrub("[USER] backup archive written to /switch/kefir-hub/users/20261219_120000_Viktor_R_linked.kefir-user.zip (link=ok status=linked play_events=1)\n")
        == "[USER] backup archive written to /switch/kefir-hub/users/***.kefir-user.zip (link=ok status=linked play_events=1)\n");
    // a renamed file: spaces and non-ASCII letters in the name, a folder with spaces
    assert(Scrub("open /switch/my backups/20261219_120000_\xD0\x92\xD1\x96\xD0\xBA\xD1\x82\xD0\xBE\xD1\x80 \xD0\xA0_linked.kefir-user.zip now")
        == "open /switch/my backups/***.kefir-user.zip now");
    assert(Scrub("a\\b\\Some Name.kefir-user.zip\nnext line") == "a\\b\\***.kefir-user.zip\nnext line");
    assert(Scrub("saved Some_Name.kefir-user.zip") == "saved ***.kefir-user.zip"); // no folder: the name starts after the last space
    assert(Scrub("/x/a.kefir-user.zip /y/b.kefir-user.zip") == "/x/***.kefir-user.zip /y/***.kefir-user.zip");
    Intact("/switch/kefir-hub/users");
    {
        std::string many;
        while (many.size() < 128 * 1024) {
            many += ".kefir-user";
        }
        assert(Scrub(many).size() < many.size() + 1);
    }
    assert(Scrub("personalised ticket\ndevice_id: 0x1234ABCD vs 0x5678\nlicense_type: 1\n") == "personalised ticket\ndevice_id***\nlicense_type: 1\n");
    Intact("master_key_revision: 12");

    // ---- addresses, e-mail, serial ----
    assert(Scrub("connect to 192.168.50.97:5000 failed") == "connect to ***:5000 failed");
    assert(Scrub("a 10.0.0.1, b 255.255.255.255.") == "a ***, b ***.");
    assert(Scrub("not an address 256.1.1.1 or 1.2.3") == "not an address 256.1.1.1 or 1.2.3");
    assert(Scrub("mail bob.smith+x@mail.example.org, ok") == "mail ***, ok");
    assert(Scrub("scp pi@192.168.0.51 now") == "scp *** now");
    assert(Scrub("227 Entering Passive Mode (192,168,50,97,19,137).") == "227 Entering Passive Mode ***.");
    assert(Scrub("(1,2,3,4,5,6,7)") == "(1,2,3,4,5,6,7)");
    assert(Scrub("a@b is not mail") == "a@b is not mail");
    assert(Scrub("serial XAW10012345678 ok") == "serial *** ok");
    assert(Scrub("model XAW1 and XAW10012345678X") == "model XAW1 and XAW10012345678X");

    // ---- no quadratic scans: 128 KiB of hostile text finishes at once ----
    {
        std::string at_chain;
        while (at_chain.size() < 128 * 1024) {
            at_chain += "a@";
        }
        assert(Scrub(at_chain) == at_chain);
        std::string dots(128 * 1024, 'a');
        dots += "@";
        dots += std::string(64 * 1024, 'b');
        assert(Scrub(dots) == dots);
        const std::string keys = "key:\"" + std::string(128 * 1024, 'x'); // a quote that never closes
        assert(Scrub(keys) == "key:***");
    }

    // ---- SiteOf / Fingerprint / TailLines ----
    assert(SiteOf(std::source_location{}).empty());
    const auto here = SiteOf(std::source_location::current());
    assert(Has(here, "test_report_packet.cpp:") && !Has(here, "/") && !Has(here, "\\"));
    assert(Fingerprint("0x2002FFFF", "error_box.cpp:12") == Fingerprint("0x2002FFFF", "error_box.cpp:99"));
    assert(Fingerprint("0x2002FFFF", "error_box.cpp:12") != Fingerprint("0x2002FFFF", "other.cpp:12"));
    assert(Fingerprint("0x1", "") == "0x1|");
    assert(TailLines("abc\ndef\nghi\n", 100) == "abc\ndef\nghi\n");
    assert(TailLines("abc\ndef\nghi\n", 6) == "ghi\n");       // the cut first line is dropped
    assert(TailLines("abc\ndef\nghi\n", 8) == "def\nghi\n");   // the cut falls on a line start
    assert(TailLines("abcdefghij", 3).empty());

    // ---- DropCleanShutdowns ----
    const std::string bye = "[t] [SHUTDOWN] end userAppExit (301 ms), exit mode 0\n";
    const std::string steps = "[t] [SHUTDOWN] begin mtp\n[t] [SHUTDOWN] end mtp (12 ms)\n";
    const std::string slow = "[t] [SHUTDOWN] end web (1500 ms)\n";
    const std::string held = "[t] [SHUTDOWN] tmem 0x1 (0x2) still held by the server: not freed\n";
    // a clean end: its last line, the slow step and the lines that are not steps stay
    assert(DropCleanShutdowns("[t] a\n" + steps + slow + held + bye + "[t] b") == "[t] a\n" + slow + held + bye + "[t] b");
    // the session stopped inside its shutdown: every step stays
    const auto stopped = steps + "[t] [START] v1\n";
    assert(DropCleanShutdowns(stopped + steps + bye) == stopped + bye);
    assert(DropCleanShutdowns(steps) == steps);
    assert(DropCleanShutdowns("").empty());

    // ---- BuildPacket ----
    Meta m;
    m.hub = "0.14.733";
    m.hub_hash = "0.14.733-abcdef0";
    m.code = "0x2002FFFF";
    m.code_name = "SphairaError_NroBadMagic; DROP";
    m.site = "error_box.cpp:473";
    m.message = "Failed\r\nto load https://bob:pw@192.168.1.5/x " + std::string(700, 'a');
    m.fw = "21.0.0";
    m.mode = "app";
    m.emummc = "1";
    m.lang = "uk";
    const auto body = BuildPacket(m, "[01:00:00 1.000] -> err one\n", "line 1\nip 10.1.2.3 pass=abc\n");
    assert(body.rfind("KHR1\nkind: error\nhub: 0.14.733\nhub_hash: 0.14.733-abcdef0\ncode: 0x2002FFFF\n"
        "code_name: SphairaError_NroBadMagicDROP\n", 0) == 0);
    assert(Has(body, "\nsite: error_box.cpp:473\nmessage: Failed  to load https://*** aaa"));
    assert(Has(body, "\nfw: 21.0.0\nmode: app\nemummc: 1\nlang: uk\n\n==== errors.txt ===="));
    assert(Has(body, "\n\n==== errors.txt ====\n[01:00:00 1.000] -> err one\n==== log.txt ====\nline 1\nip *** pass=***\n"));
    assert(!Has(body, "bob") && !Has(body, "10.1.2.3") && !Has(body, "abc\n"));
    // a message value is cut to 600 bytes
    const auto msg_at = body.find("message: ");
    assert(body.find('\n', msg_at) - msg_at - 9 == 600);
    // no model/note/kefir/ams lines when empty; no log section when the text is empty
    assert(!Has(body, "model:") && !Has(body, "note:") && !Has(body, "kefir:") && !Has(body, "ams:"));
    assert(!Has(BuildPacket(m, "x\n", ""), "log.txt"));
    assert(BuildPacket(m, "", "").back() == '\n' && !Has(BuildPacket(m, "", ""), "===="));

    // a multi-byte character is not split by a cap
    Meta u = m;
    u.message = std::string(599, 'a') + "\xD1\x96"; // 599 bytes + a 2-byte letter: the cap falls inside it
    assert(Has(BuildPacket(u, "", ""), "message: " + std::string(599, 'a') + "\n"));

    // a manual report carries a note, scrubbed
    Meta n = m;
    n.kind = "manual";
    n.note = "it broke, mail me: a.b@c.org";
    assert(Has(BuildPacket(n, "", ""), "kind: manual\n") && Has(BuildPacket(n, "", ""), "note: it broke, mail me: ***\n"));

    // the body stays under 128 KiB: the oldest part of the log goes
    std::string big;
    for (int i = 0; i < 30000; i++) {
        big += "line " + std::to_string(i) + " padding padding padding padding\n";
    }
    assert(big.size() > MAX_BODY);
    const auto capped = BuildPacket(m, "errors tail\n", big);
    assert(capped.size() <= MAX_BODY);
    assert(Has(capped, "line 29999 padding") && !Has(capped, "line 0 padding"));
    assert(Has(capped, "==== errors.txt ====\nerrors tail\n==== log.txt ====\nline "));
    // the cut starts on a line start
    assert(Has(capped, "==== log.txt ====\nline "));
    const auto huge_errors = BuildPacket(m, big, big);
    assert(huge_errors.size() <= MAX_BODY);

    // ---- ParseReply ----
    const auto ok = ParseReply("id: KH-7F3Q2\nstatus: new\n");
    assert(ok && ok->id == "KH-7F3Q2" && ok->status == "new" && ok->fixed_in.empty());
    const auto fixed = ParseReply("id: KH-00ZZ9\r\nstatus: fixed\r\nfixed_in: 0.14.740\r\n");
    assert(fixed && fixed->status == "fixed" && fixed->fixed_in == "0.14.740");
    assert(ParseReply("id: KH-7F3Q2\nstatus: known"));
    assert(!ParseReply(""));
    assert(!ParseReply("id: KH-7F3Q2\n"));                                     // no status
    assert(!ParseReply("status: new\n"));                                      // no id
    assert(!ParseReply("id: KH-7F3Q2\nstatus: maybe\n"));                      // unknown status
    assert(!ParseReply("id: KH-7F3Q2\nstatus: fixed\n"));                      // fixed without a version
    assert(!ParseReply("id: KH-7F3Q2\nstatus: new\nfixed_in: 0.14.740\n"));    // a version without fixed
    assert(!ParseReply("id: KH-7F3Q2\nstatus: fixed\nfixed_in: soon\n"));      // bad version
    assert(!ParseReply("id: KH-7F3IO\nstatus: new\n"));                        // I and O are not in the alphabet
    assert(!ParseReply("id: kh-7f3q2\nstatus: new\n"));                        // lower case
    assert(!ParseReply("id: KH-7F3Q22\nstatus: new\n"));                       // too long
    assert(!ParseReply("id: KH-7F3Q2\nid: KH-7F3Q3\nstatus: new\n"));          // repeated key
    assert(ParseReply("id: KH-7F3Q2\nstatus: new\nextra: 1\n"));               // an unknown key is ignored
    assert(!ParseReply("id: KH-7F3Q2\nstatus: new\nstatus: known\n"));          // a known key twice
    assert(!ParseReply("id: KH-7F3Q2\nstatus new\n"));                         // no ": "
    assert(!ParseReply("<html>502 Bad Gateway</html>"));
    assert(!ParseReply(std::string(2000, 'a')));

    std::cout << "report packet: ok\n";
    return 0;
}
