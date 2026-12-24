// Rows of the file browser's source list (source_label.hpp).
//   g++ -std=c++20 -I../sphaira/include test_source_label.cpp -o t && ./t
#include "source_label.hpp"

#include <cassert>
#include <cstdio>

using namespace sphaira::source_label;

int main() {
    assert((Split("SanDisk Ultra Fit — 64.00 GB (exFAT)") == std::pair<std::string, std::string>{"SanDisk Ultra Fit", "64.00 GB (exFAT)"}));
    assert((Split("MTP: Pixel - Internal") == std::pair<std::string, std::string>{"MTP: Pixel - Internal", ""}));
    assert((Split("") == std::pair<std::string, std::string>{"", ""}));

    assert(UsedPart(25, 100) == 0.75f);
    assert(UsedPart(0, 100) == 1.f);
    assert(UsedPart(5, 0) == 0.f);      // nothing known about the size
    assert(UsedPart(200, 100) == 0.f);  // a server that reports nonsense stays inside the bar
    assert(UsedPart(-1, 100) == 1.f);

    assert(Protocol("smb", "smb://nas/share") == "SMB");
    assert(Protocol("", "nfs://nas/share") == "NFS");
    assert(Protocol("", "https://nas/") == "HTTP");
    assert(Protocol("", "ftps://nas/") == "FTP");
    assert(Protocol("webdav", "https://nas/dav") == "WEBDAV");
    assert(Protocol("", "user:secret@nas") == ""); // no scheme: never show the address itself
    assert(Protocol("", "") == "");

    std::puts("source label: ok");
}
