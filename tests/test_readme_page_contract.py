"""README.md holds a copy of docs/site/en/translation-format.md (the owner wants the page in the README).

    python tests/test_readme_page_contract.py --write    after the page changed
"""
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
README = ROOT / "README.md"
PAGE = ROOT / "docs" / "site" / "en" / "translation-format.md"
START, END = "<!-- translation-format:start -->", "<!-- translation-format:end -->"


def copy_of_page():
    en = json.loads((ROOT / "assets" / "romfs" / "i18n" / "en.json").read_text(encoding="utf-8"))
    text = PAGE.read_text(encoding="utf-8").split("\n", 1)[1].strip()  # the README has its own heading
    text = re.sub(r"\[\[([^\[\]\n]+)\]\]", lambda m: f"**{en[m[1]].rstrip(': ')}**", text)
    text = re.sub(r" \{#[\w-]+\}", "", text)
    return re.sub(r"^## ", "### ", text, flags=re.M)


def main():
    head, rest = README.read_text(encoding="utf-8").split(START)
    old, tail = rest.split(END)
    new = f"\n\n{copy_of_page()}\n\n"
    if "--write" in sys.argv:
        README.write_text(head + START + new + END + tail, encoding="utf-8")
    elif old != new:
        print("README.md: the copy of translation-format.md is old; run this test with --write")
        return 1
    print("README copy of translation-format.md: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
