"""Make the nim IPS patch that lets the system browser open (see browser_patch.py) for firmware versions.

  python tools/nim/make_browser_patch.py --keys E:/Switch/prod.keys --out D:/work/nim_browser_check 23.0.1 23.6.0
  python tools/nim/make_browser_patch.py --keys A/prod.keys B/prod.keys --out <folder> --since 17.0.0

Per version: the small *.cnmt.nca files of the version are read to find the nim program NCA (0100000000000025), that
one NCA is downloaded from the nx-firmware store (https://github.com/kefircfw/nx-firmware), decrypted with your own
prod.keys (it needs the key generation of that firmware) and the patch is written as <build id>.ips.
Put the files in atmosphere/exefs_patches/nim_browser_check/ of the Kefir package. Keys are only read, never printed.
"""
import argparse
import json
import re
import struct
import sys
import urllib.request
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from browser_patch import make_patch  # noqa: E402
from nca_read import Nca, Nso, load_keys, pfs0_files  # noqa: E402

NIM = 0x0100000000000025
INDEX = "https://raw.githubusercontent.com/kefircfw/nx-firmware/main/index.json"


def fetch(url, dest, refresh=False):
    if refresh or not dest.exists():
        dest.parent.mkdir(parents=True, exist_ok=True)
        try:
            urllib.request.urlretrieve(url, dest)
        except OSError:
            if not dest.exists():  # offline: an old copy of the index is better than none
                raise
    return dest


def nim_program_nca(version, keys, cache, index):
    manifest = json.loads(fetch(index["manifest"].format(version=version), cache / f"{version}.json").read_text())
    by_name = {n["name"]: n for n in manifest["ncas"]}
    for name, entry in sorted(by_name.items()):
        if not name.endswith(".cnmt.nca"):
            continue
        path = fetch(index["download"].format(release=entry["release"], name=name), cache / version / name)
        nca = Nca(path, keys)
        fs, data = nca.section(0)
        cnmt = next(v for k, v in pfs0_files(fs, data).items() if k.endswith(".cnmt"))
        if struct.unpack_from("<Q", cnmt, 0)[0] != NIM:
            continue
        ext, count = struct.unpack_from("<HH", cnmt, 0xE)
        for i in range(count):
            rec = cnmt[0x20 + ext + i * 0x38:0x20 + ext + (i + 1) * 0x38]
            if rec[0x36] == 1:  # Program
                cid = rec[0x20:0x30].hex() + ".nca"
                program = by_name[cid]
                return fetch(index["download"].format(release=program["release"], name=cid), cache / version / cid)
    raise SystemExit(f"{version}: nim not found in the store")


def versions_since(index, since):
    """Plain x.y.z versions of the store at or above `since`, oldest first (re-release names like 19.0.1r are skipped)."""
    def key(v):
        return tuple(int(x) for x in v.split("."))
    found = [v["version"] for v in index["versions"] if re.fullmatch(r"\d+\.\d+\.\d+", v["version"])]
    return sorted((v for v in found if key(v) >= key(since)), key=key)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("versions", nargs="*", help="firmware versions, e.g. 23.6.0")
    ap.add_argument("--since", help="every firmware of the store from this version on, e.g. 17.0.0")
    ap.add_argument("--keys", nargs="+", required=True, help="prod.keys files (merged; missing files are ignored)")
    ap.add_argument("--out", required=True, help="folder for the .ips files")
    ap.add_argument("--cache", default=None, help="download folder, kept between runs (default: <out>/.cache: delete it afterwards)")
    args = ap.parse_args()
    out = Path(args.out)
    cache = Path(args.cache) if args.cache else out / ".cache"
    keys = {}
    for path in args.keys:
        if Path(path).is_file():
            keys = {**load_keys(path), **keys}
    if not keys:
        sys.exit("no prod.keys found: " + ", ".join(args.keys))
    index = json.loads(fetch(INDEX, cache / "index.json", refresh=True).read_text())
    versions = args.versions + (versions_since(index, args.since) if args.since else [])
    out.mkdir(parents=True, exist_ok=True)
    failed = 0
    for version in versions:
        try:
            nca = Nca(nim_program_nca(version, keys, cache, index), keys)
            fs, data = nca.section(0)
            nso = Nso(pfs0_files(fs, data)["main"])
            patch, where = make_patch(bytes(nso.image), nso.segments[0][2])
        except (ValueError, KeyError, SystemExit, NotImplementedError, OSError) as e:
            print(f"{version}: FAILED: {e!r}", flush=True)
            failed += 1
            continue
        path = out / f"{nso.build_id_hex()}.ips"
        path.write_bytes(patch)
        print(f"{version}: nim build id {nso.build_id_hex()}, task at 0x{where:x} -> {path.name}", flush=True)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
