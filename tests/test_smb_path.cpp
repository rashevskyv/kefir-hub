#include "utils/smb_path.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

void Check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        std::exit(1);
    }
}

void CheckUrl(const char* url, const char* server, const char* share) {
    std::string s, h;
    sphaira::smb::SplitUrl(url, s, h);
    Check(s == server && h == share, url);
}

void CheckPath(const char* path, const char* expected) {
    Check(sphaira::smb::RelativePath(path) == expected, path);
}

} // namespace

int main() {
    // the saved form: no user or password inside the url.
    CheckUrl("smb://192.168.1.2/Games", "192.168.1.2", "Games");
    CheckUrl("smb://nas/Games/", "nas", "Games");
    CheckUrl("smb://nas", "nas", "");
    CheckUrl("smb://nas/", "nas", "");
    CheckUrl("ftp://nas/Games", "", "");

    // what newlib hands the device: libsmb2 refuses a slash at the start.
    CheckPath("smb2:/", "");
    CheckPath("smb2:", "");
    CheckPath("smb2:/a.nsp", "a.nsp");
    CheckPath("smb2://a.nsp", "a.nsp");
    CheckPath("smb2:/dir/sub/", "dir/sub");

    std::puts("test_smb_path: OK");
}
