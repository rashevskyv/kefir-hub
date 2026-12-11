#!/usr/bin/env python3
"""tools/nim/browser_patch.py finds nim's browser version check by code and builds its IPS patch.

The image here is synthetic (built from the same kind of instructions the real nim holds), so the test needs no
firmware. The real nim of 23.0.1 and 23.6.0 gives task offset 0x1411a0 (checked by hand, see docs/dev/NIM-BROWSER-PATCH.md).
"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools" / "nim"))
import browser_patch as bp  # noqa: E402

NOP = 0xD503201F


def movz(rd, imm, hw=0):
    return 0xD2800000 | (hw << 21) | (imm << 5) | rd


def movk(rd, imm, hw):
    return 0xF2800000 | (hw << 21) | (imm << 5) | rd


def text_words(text, reg_a=8, reg_b=9):
    """mov/movk immediates that write 8 + 8 characters of `text` (the compiler's small string store)."""
    out = []
    for reg, chunk in ((reg_a, text[:8]), (reg_b, text[8:16])):
        h = [chunk[i] | (chunk[i + 1] << 8) for i in range(0, 8, 2)]
        out.append(movz(reg, h[0]))
        out += [movk(reg, h[k], k) for k in (1, 2, 3)]
    return out


def bl(src, dst):
    return 0x94000000 | (((dst - src) // 4) & 0x3FFFFFF)


def image(builder_text, callers=1, with_result=True):
    """[pad][builder][pad][task with `callers` calls to the builder][pad]; returns (bytes, builder, task)."""
    words = [NOP] * 16
    builder = len(words) * 4
    words += text_words(builder_text) + [0xD65F03C0]  # ret
    words += [NOP] * 8
    task = len(words) * 4
    words += [0xA9BD7BFD, 0xA90153F3]  # stp x29, x30, [sp, #-0x30]!
    if with_result:
        words += [0x52800000 | (0xFC89 << 5) | 19, 0x72A00000 | (3 << 5) | 19]
    for _ in range(callers):
        words += [NOP, bl(len(words) * 4 + 4, builder)]
    words += [0xD65F03C0] + [NOP] * 8
    return struct.pack(f"<{len(words)}I", *words), builder, task


def fails(buf):
    try:
        bp.find_check(buf, len(buf))
    except ValueError:
        return True
    return False


def main():
    buf, builder, task = image(b"https://bvc-hac-")
    assert bp.find_builder(buf, len(buf)) == builder
    assert bp.find_check(buf, len(buf)) == task

    patch, where = bp.make_patch(buf, len(buf))
    assert where == task
    # IPS: "PATCH", offset (the NSO header is counted), size, mov w0, wzr; ret, "EOF"
    assert patch == b"PATCH" + (task + 0x100).to_bytes(3, "big") + b"\x00\x08" + bytes.fromhex("e0031f2ac0035fd6") + b"EOF"
    assert len(patch) == 21

    # the other URL builder ("https://beach...") is not the browser check
    other, _, _ = image(b"https://beach.hi")
    assert bp.find_builder(other, len(other)) is None and fails(other)
    # two callers: the code is not what we know, do not guess
    two, _, _ = image(b"https://bvc-hac-", callers=2)
    assert fails(two)
    # the task without the 2137-0510 result: not the browser check
    bare, _, _ = image(b"https://bvc-hac-", with_result=False)
    assert fails(bare)

    print("test_nim_browser_patch_contract: ok")


if __name__ == "__main__":
    main()
