#!/bin/sh
# Everything here runs on the host -- no Switch, no devkitPro, no build dir.
# The on-device build is its own check; these cover the parts that can be run.
#
#     tests/run.sh            everything below
#     tests/run.sh --quick    host C++ tests + dead-symbol guard only
set -e
cd "$(dirname "$0")/.."

quick=0
[ "${1:-}" = "--quick" ] && quick=1

fail=0

echo "== host unit tests =="
tmpdir="$(mktemp -d)"
# A test may list extra translation units, one per line, at the top of the file:
#     // LINK: sphaira/source/foo_logic.cpp
# Only libnx-free sources may be listed (they are compiled with the host g++).
# "// FLAGS: ..." adds compiler options for that test.
# One compiler per core: all tests at once took 30 GB of memory.
# shellcheck disable=SC2016
printf '%s\n' tests/test_*.cpp | xargs -P "$(nproc)" -n 1 sh -c '
    src=$1
    out="$0/$(basename "$src" .cpp)"
    links=$(sed -n "s#^// LINK: *\([^[:space:]]*\).*#\1#p" "$src" | tr -d "\r")
    flags=$(sed -n "s#^// FLAGS: *##p" "$src" | tr -d "\r")
    g++ -std=c++20 -Wall -Wextra -Werror -I sphaira/include $flags "$src" $links -o "$out" && "$out" ||
        { echo "FAILED: $src"; exit 1; }
' "$tmpdir" || fail=1
rm -rf "$tmpdir"

echo
echo "== dead symbol guard =="
python3 tests/check_dead_symbols.py || fail=1

if [ "$quick" -eq 1 ]; then
    echo
    if [ "$fail" -ne 0 ]; then
        echo "FAILED (quick)"
        exit 1
    fi
    echo "quick: green"
    exit 0
fi

echo
echo "== libhaze patch shape check =="
./tests/test_patch_libhaze.sh || fail=1

echo
echo "== ftpsrv patch shape check =="
./tests/test_patch_ftpsrv.sh || fail=1

echo
echo "== USB drive library: free space and folder at the same time =="
sh ./tests/test_libusbhsfs.sh || fail=1

echo
echo "== rar backend on the real UnRAR sources (fixtures) =="
sh ./tests/test_rar_host.sh || fail=1

echo
echo "== video jumps without a list of key frames =="
sh ./tests/test_video_keyframe.sh || fail=1

echo
echo "== frames and covers of films and songs =="
sh ./tests/test_video_still.sh || fail=1

echo
echo "== nand restore auto script contract check =="
./tests/test_nand_restore_auto_contract.sh || fail=1

echo
echo "== python contract tests =="
py_pids=""
for py in tests/test_*_contract.py; do
    (python3 "$py") &
    py_pids="$py_pids $!"
done
for pid in $py_pids; do
    wait "$pid" || fail=1
done

echo
if [ "$fail" -ne 0 ]; then
    echo "FAILED"
    exit 1
fi
echo "all green"
