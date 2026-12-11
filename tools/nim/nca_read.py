"""Minimal NCA / PFS0 / NSO reader for the nim browser patch (tools/nim/make_browser_patch.py).

Reads system NCAs of a firmware with the user's own prod.keys. Keys are never printed or written anywhere.
"""
import struct
from pathlib import Path

import lz4.block
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes

MEDIA = 0x200


def load_keys(path):
    keys = {}
    for line in Path(path).read_text().splitlines():
        if "=" in line and not line.startswith(("#", ";")):
            name, value = line.split("=", 1)
            keys[name.strip()] = bytes.fromhex(value.strip())
    return keys


def _ecb_decrypt(key, data):
    d = Cipher(algorithms.AES(key), modes.ECB()).decryptor()
    return d.update(data) + d.finalize()


def _ctr_decrypt(key, counter, data):
    d = Cipher(algorithms.AES(key), modes.CTR(counter)).decryptor()
    return d.update(data) + d.finalize()


def _xts_decrypt_header(header_key, raw):
    out = bytearray()
    for sector in range(len(raw) // MEDIA):
        tweak = sector.to_bytes(16, "big")
        d = Cipher(algorithms.AES(header_key), modes.XTS(tweak)).decryptor()
        out += d.update(raw[sector * MEDIA:(sector + 1) * MEDIA]) + d.finalize()
    return bytes(out)


class Nca:
    def __init__(self, path, keys):
        self.path = Path(path)
        self.keys = keys
        raw = self.path.read_bytes()[:0xC00]
        self.hdr = _xts_decrypt_header(keys["header_key"], raw)
        if self.hdr[0x200:0x204] != b"NCA3":
            raise ValueError(f"{path}: not an NCA3 (wrong header_key?)")
        self.content_type = self.hdr[0x205]
        self.key_area_index = self.hdr[0x207]
        self.key_gen = max(self.hdr[0x206], self.hdr[0x220])
        self.title_id = struct.unpack_from("<Q", self.hdr, 0x210)[0]
        self.rights_id = self.hdr[0x230:0x240]
        self.ctr_key = None

    def key_index_needed(self):
        return self.key_gen - 1 if self.key_gen > 0 else 0

    def _ctr_key(self):
        if self.ctr_key is None:
            kind = ("application", "ocean", "system")[self.key_area_index]
            name = f"key_area_key_{kind}_{self.key_index_needed():02x}"
            if name not in self.keys:
                raise KeyError(name)
            area = _ecb_decrypt(self.keys[name], self.hdr[0x300:0x340])
            self.ctr_key = area[0x20:0x30]
        return self.ctr_key

    def section(self, index):
        """Decrypted bytes of section `index` (whole section)."""
        start, end = struct.unpack_from("<II", self.hdr, 0x240 + index * 0x10)
        if end <= start:
            return None
        fs = self.hdr[0x400 + index * 0x200:0x400 + (index + 1) * 0x200]
        enc = fs[4]
        data = self.path.read_bytes()[start * MEDIA:end * MEDIA]
        if enc == 1:
            return fs, data
        if enc == 3:
            ctr_hi = bytes(reversed(fs[0x140:0x148]))
            counter = ctr_hi + ((start * MEDIA) >> 4).to_bytes(8, "big")
            return fs, _ctr_decrypt(self._ctr_key(), counter, data)
        raise NotImplementedError(f"section encryption {enc}")


def pfs0_files(fs, data):
    """Files of the PFS0 inside a section (hash type 2: hierarchical sha256)."""
    hash_type = fs[3]
    if hash_type == 2:
        regions = struct.unpack_from("<QQQQQQQQQQQQ", fs, 0x8 + 0x20 + 8)
        base = regions[2]  # layer 1 offset
    elif hash_type == 3:
        base = struct.unpack_from("<Q", fs, 0x8 + 0x4 + 0x4 + 0x4 * 0 + 0x4 + 0x8 + 0x8 * 0)[0]
        raise NotImplementedError("integrity layout")
    else:
        base = 0
    if data[base:base + 4] != b"PFS0":
        raise ValueError("PFS0 not found at the section hash layer")
    count, strsize = struct.unpack_from("<II", data, base + 4)
    entries = [struct.unpack_from("<QQII", data, base + 0x10 + i * 0x18) for i in range(count)]
    strtab = data[base + 0x10 + count * 0x18:base + 0x10 + count * 0x18 + strsize]
    body = base + 0x10 + count * 0x18 + strsize
    files = {}
    for off, size, name_off, _ in entries:
        name = strtab[name_off:strtab.index(b"\0", name_off)].decode()
        files[name] = data[body + off:body + off + size]
    return files


class Nso:
    def __init__(self, raw):
        if raw[:4] != b"NSO0":
            raise ValueError("not an NSO")
        flags = struct.unpack_from("<I", raw, 0xC)[0]
        segs = [struct.unpack_from("<III", raw, 0x10 + i * 0x10) for i in range(3)]  # file off, mem off, size
        csizes = struct.unpack_from("<III", raw, 0x60)
        self.build_id = raw[0x40:0x60]
        self.image = bytearray()
        self.segments = []
        for i, ((foff, moff, size), csize) in enumerate(zip(segs, csizes)):
            blob = raw[foff:foff + csize]
            if flags & (1 << i):
                blob = lz4.block.decompress(blob, uncompressed_size=size)
            if len(self.image) < moff:
                self.image += bytes(moff - len(self.image))
            self.image += blob
            self.segments.append((("text", "ro", "data")[i], moff, size))

    def build_id_hex(self):
        return self.build_id.hex().upper()[:40]
