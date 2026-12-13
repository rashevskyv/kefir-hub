#!/usr/bin/env python3
"""tools/openpak/sync.py: the checks that stand in for a human review stop a surprising release."""
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "openpak"))
import sync  # noqa: E402

SSL = "exefs_patches/disable_ca_verification/0A6CD7F6CF67BEB4DC9FFFC999EB37A80A788793.ips"
CA = (sync.ROMFS / "sd" / sync.CA_PATHS[0]).read_bytes()


def refused(fn, *args):
    try:
        fn(*args)
    except sync.Refused:
        return True
    return False


def tree(patches, ca=CA):
    root = Path(tempfile.mkdtemp())
    for rel, data in patches.items():
        p = root / "romfs" / "patches" / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    (root / "romfs" / "ca.pem").write_bytes(ca)
    return root


def main():
    good = {SSL: b"PATCH", "nro_patches/openpak_x/0123456789ABCDEF.ips": b"PATCH"}
    files = sync.collect(tree(good))
    assert "atmosphere/exefs_patches/openpak_disable_ca_verification/" + SSL.rsplit("/", 1)[1] in files
    assert "atmosphere/nro_patches/openpak_x/0123456789ABCDEF.ips" in files  # no double prefix
    assert set(sync.CA_PATHS) <= set(files)

    # a file outside the patch folders, a changed CA, no ssl folder or a huge file: stop
    for extra in ("kip_patches/x/0123456789ABCDEF.ips", "exefs_patches/x/readme.txt", "exefs_patches/x.nsp"):
        assert refused(sync.collect, tree(dict(good, **{extra: b"x"}))), extra
    assert refused(sync.collect, tree(good, ca=b"another certificate"))
    assert refused(sync.collect, tree({k: v for k, v in good.items() if k != SSL}))
    assert refused(sync.collect, tree(dict(good, **{SSL: b"x" * (sync.MAX_FILE + 1)})))

    assert sync.robot_version("0.14.395") == "0.14.395.1"
    assert sync.robot_version("0.14.395.1") == "0.14.395.2"
    assert refused(sync.robot_version, "0.14")
    print("test_openpak_sync_contract: ok")


if __name__ == "__main__":
    main()
