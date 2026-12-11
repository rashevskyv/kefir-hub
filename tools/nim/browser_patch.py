"""Find nim's browser version check in an NSO image and build the IPS patch that skips it.

Before a web applet opens, nim runs nn.nim.SafeSystemVersionTask: it asks
https://bvc-hac-lp1.cdn.nintendo.net/<major>-<minor>-<micro>. HTTP 404 means "the browser may open"; 200 means
"update the system" (2137-0510); no answer means "This function is unavailable". The patch makes that task return
success at once, so the browser opens with no network, no hosts line and no ssl patch.

Found by code, not by offset, so the same finder works for every firmware:
  1. the builder of the URL starts with the immediates of "https://" (mov x8,#0x7468 ...) and holds "bvc-hac-";
  2. its only caller is the task; the task starts at the `stp x29, x30, [sp, #-0x30]!` before that call;
  3. the first two instructions of the task become `mov w0, wzr; ret`.
"""
import struct

ADDR_BASE = 0x100  # IPS offsets count the NSO header
MOV_W0_WZR = 0x2A1F03E0
RET = 0xD65F03C0
STP_FP_LR_PRE_0X30 = 0xA9BD7BFD  # stp x29, x30, [sp, #-0x30]!

# The builder of the URL writes the text with immediates: "ht" "tp" "s:" "//" (mov x8,#0x7468; movk ...), then
# "bv" "c-" "ha" "c-" in x9. The other builder before it ("https://beach...") has the first four, not the last.
BVC_WORDS = (0x7662, 0x2D63, 0x6168, 0x2D63)


def _mov_imm16(word):
    """imm16 of a MOVZ/MOVK 64-bit register instruction, else None."""
    if (word & 0x7F800000) in (0x52800000, 0x72800000) and word >> 31:
        return (word >> 5) & 0xFFFF
    return None


def _words(image, text_size):
    return struct.unpack_from(f"<{text_size // 4}I", image, 0)


def find_builder(image, text_size):
    """Offset of the function that writes "https://bvc-hac-" with immediates, or None."""
    words = _words(image, text_size)
    for i in range(len(words) - 8):
        imms = [_mov_imm16(w) for w in words[i:i + 8]]
        if 0x7468 not in imms[:1]:
            continue
        window = [x for x in (_mov_imm16(w) for w in words[i:i + 32]) if x is not None]
        if all(v in window for v in BVC_WORDS) and 0x7074 in window:
            return i * 4
    return None


def find_callers(image, text_size, target):
    out = []
    for off in range(0, text_size, 4):
        w = struct.unpack_from("<I", image, off)[0]
        if (w & 0xFC000000) == 0x94000000:  # BL
            imm = w & 0x3FFFFFF
            if imm & (1 << 25):
                imm -= 1 << 26
            if off + imm * 4 == target:
                out.append(off)
    return out


def find_check(image, text_size):
    """Offset of the version check task, or raise with the reason."""
    builder = find_builder(image, text_size)
    if builder is None:
        raise ValueError("the URL builder of the browser check is not in this nim (code changed?)")
    callers = find_callers(image, text_size, builder)
    if len(callers) != 1:
        raise ValueError(f"expected one caller of the URL builder, found {len(callers)}")
    off = callers[0]
    while off > 0 and struct.unpack_from("<I", image, off)[0] != STP_FP_LR_PRE_0X30:
        off -= 4
        if callers[0] - off > 0x400:
            raise ValueError("no function start before the caller")
    # sanity: the task returns 0x3FC89 (2137-0510) when the server answers 200
    # mov w19, #0xfc89; movk w19, #3, lsl #16
    n = min(256, (len(image) - off) // 4)
    body = set(struct.unpack_from(f"<{n}I", image, off))
    if not {0x52800000 | (0xFC89 << 5) | 19, 0x72A00000 | (3 << 5) | 19} <= body:
        raise ValueError("the task does not hold the 2137-0510 result (code changed?)")
    return off


def ips(patches):
    """IPS bytes for [(image_offset, data)]."""
    out = bytearray(b"PATCH")
    for off, data in patches:
        out += (off + ADDR_BASE).to_bytes(3, "big") + len(data).to_bytes(2, "big") + data
    return bytes(out + b"EOF")


def make_patch(image, text_size):
    off = find_check(image, text_size)
    return ips([(off, struct.pack("<II", MOV_W0_WZR, RET))]), off
