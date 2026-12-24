// Host test for sphaira/include/log_redact.hpp -- no login reaches the log.
//
//     g++ -std=c++20 -I sphaira/include tests/test_log_redact.cpp -o /tmp/t && /tmp/t

#include "log_redact.hpp"

#include <cstdio>
#include <string>

static int g_checks = 0;
static int g_failed = 0;

static void Check(const char* in, const char* want) {
    char buf[512];
    std::snprintf(buf, sizeof(buf), "%s", in);
    sphaira::RedactLogins(buf);
    ++g_checks;
    if (std::string{buf} != want) {
        ++g_failed;
        std::printf("FAIL  %s\n  got  %s\n  want %s\n", in, buf, want);
    }
}

int main() {
    Check("open http://me:secret@host:80/a@b.nsp\n", "open http://***@host:80/a@b.nsp\n");
    Check("ftp://me:p@ss@host/", "ftp://***@host/");
    Check("smb://me@host", "smb://**@host");
    Check("a://x@h b://long:login@h2/", "a://*@h b://***@h2/");
    Check("http://host/file@2x.png?user=a@b", "http://host/file@2x.png?user=a@b");
    Check("http://host", "http://host");
    Check("no address, mail a@b", "no address, mail a@b");
    Check("GET http://h/s?api_key=12345678&page=1", "GET http://h/s?api_key=***&page=1");
    Check("x?access_token=abcdef\n", "x?access_token=***\n");
    Check("token=&password=", "token=&password=");
    Check("", "");
    Check("://", "://");
    if (g_failed) {
        return 1;
    }
    std::printf("OK (%d checks)\n", g_checks);
    return 0;
}
