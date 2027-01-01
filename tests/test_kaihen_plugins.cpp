#include "kaihen_plugins.hpp"

#include <cstdio>
#include <string>

using namespace sphaira;

static int g_checks;
static int g_failed;

#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failed; std::printf("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)

int main() {
    using kaihen_plugins::IsPluginName;
    CHECK(IsPluginName("sys-clk"));
    CHECK(IsPluginName(std::string(63, 'a')));
    CHECK(!IsPluginName(std::string(64, 'a'))); // no room for the end of the name
    CHECK(!IsPluginName(""));
    CHECK(!IsPluginName("._sys-clk"));
    CHECK(!IsPluginName(".DS_Store"));
    CHECK(!IsPluginName("__macosx"));
    CHECK(!IsPluginName("LayeredFS"));

    using kaihen_plugins::ButtonIndex;
    CHECK(ButtonIndex("R") == 0);
    CHECK(ButtonIndex("zl") == 3);
    CHECK(ButtonIndex("DDOWN") == 9);
    CHECK(ButtonIndex("RS") == 15);
    CHECK(ButtonIndex("") == 0); // kaiHEN's default
    CHECK(ButtonIndex("HOME") == 0);

    if (g_failed) {
        return 1;
    }
    std::printf("test_kaihen_plugins: %d checks passed\n", g_checks);
    return 0;
}
