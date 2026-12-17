// host test for the WebDAV path matching (webdav_path.hpp). Run by tests/run.sh.
#include "webdav_path.hpp"
#include <cassert>
#include <cstdio>

using sphaira::webdav::NormalizeUrlPath;

int main() {
    assert(NormalizeUrlPath("/").empty());
    assert(NormalizeUrlPath("").empty());
    assert(NormalizeUrlPath("//").empty());
    assert(NormalizeUrlPath("/base/") == "/base");
    assert(NormalizeUrlPath("/base") == "/base");
    assert(NormalizeUrlPath("//base//dir///") == "/base/dir");
    assert(NormalizeUrlPath("https://example.com/base/dir/") == "/base/dir");
    assert(NormalizeUrlPath("https://example.com").empty());
    assert(NormalizeUrlPath("https://example.com/") .empty());

    // the mount https://host/base: the folder itself comes back as /base/, a child as /base/file
    const auto requested = NormalizeUrlPath("/base/");
    assert(NormalizeUrlPath("/base/") == requested);
    assert(NormalizeUrlPath("https://host/base") == requested);
    assert(NormalizeUrlPath("/base/file") != requested);
    assert(NormalizeUrlPath("/base/base/") != requested);

    // getlastmodified
    using sphaira::webdav::ParseHttpDate;
    assert(ParseHttpDate("Thu, 01 Jan 1970 00:00:00 GMT") == 0);
    assert(ParseHttpDate("Tue, 15 Nov 1994 08:12:31 GMT") == 784887151);
    assert(ParseHttpDate("tue, 15 nov 1994 08:12:31 gmt") == 784887151);
    assert(ParseHttpDate("Thu, 29 Feb 2024 12:00:00 GMT") == 1709208000);
    assert(ParseHttpDate("Sun, 31 Dec 2023 23:59:59 GMT") == 1704067199);
    assert(ParseHttpDate("garbage") == 0);
    assert(ParseHttpDate("") == 0);
    {
        const std::string body = "<D:response><D:prop><D:getlastmodified>Tue, 15 Nov 1994 08:12:31 GMT</D:getlastmodified></D:prop></D:response>";
        std::string lc = body;
        for (auto& c : lc) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        assert(sphaira::webdav::LastModified(body, lc, 0, body.size()) == 784887151);
        assert(sphaira::webdav::LastModified(body, lc, 0, 10) == 0); // outside this response
    }

    std::puts("test_webdav_path: ok");
    return 0;
}
