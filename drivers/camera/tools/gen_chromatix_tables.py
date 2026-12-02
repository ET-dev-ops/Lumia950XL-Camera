"""Generate build/generated/lumia_chromatix_tables.h from the original W10M rear sensor driver.

The tuning data is NOT written by hand. It is copied byte-for-byte from the three static
.data tables that the Windows 10 Mobile rear sensor driver returns for its chromatix
commands (reverse-engineering/reports/CHROMATIX_TUNING_DATA.md):

  ARM32 cmd 6/9  -> DAT_004524f8, 0xE854 bytes (main chromatix)   -> ARM64 AVS cmd 0x09 / 0x06
  ARM32 cmd 8    -> DAT_0043f038, 0xAC6C bytes (VFE common)        -> ARM64 AVS cmd 0x08
  ARM32 cmd 0x72 -> DAT_00449ca8, 0x884C bytes (CPP)               -> ARM64 AVS cmd 0x4D

Every input is verified before anything is written: the source file SHA-256, the PE section
mapping, that each table is fully backed by raw file bytes, that no base relocation falls
inside a table (plain data, no pointers), the chromatix version 0x0304 header, and each
table's SHA-256 as recorded in the report.

The generated header holds proprietary module tuning data. It is written under build/ and
must not be redistributed.

Usage: gen_chromatix_tables.py SENSOR_SYS OUTPUT_HEADER
"""
import hashlib
import struct
import sys
from pathlib import Path

SOURCE_SHA256 = "14230B5B876DC486E7424912C0D7B3ECE6F59EDF67B5E84F8C51C5F99E786A99"
CHROMATIX_VERSION = 0x0304
TABLES = [
    # (C name, size macro, VA, size, SHA-256, role)
    ("g_LumiaChromatixMain", "LUMIA_CHROMATIX_MAIN_SIZE", 0x004524F8, 0xE854,
     "3872F6FA69432FCBAA0A551A3A3E67ACDE17FFDBB0B2208C03ED2D2987148D1A", "main chromatix (AVS 0x09/0x06)"),
    ("g_LumiaChromatixVfeCommon", "LUMIA_CHROMATIX_VFE_COMMON_SIZE", 0x0043F038, 0xAC6C,
     "2BF5A9492AC44B53C0CD9A7A05DB5CB34B33E03F06C40A68816F2D8B915ACDA2", "VFE common (AVS 0x08)"),
    ("g_LumiaChromatixCpp", "LUMIA_CHROMATIX_CPP_SIZE", 0x00449CA8, 0x884C,
     "C1A677823E8CBDCCB9590272239A989F1558807C87111135D6AF93C2F338A722", "CPP (AVS 0x4D, W10M 0x72)"),
]


def sections(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0" or struct.unpack_from("<H", data, pe + 4)[0] != 0x01C4:
        raise SystemExit("source is not an ARM32 (Thumb-2) PE image")
    count = struct.unpack_from("<H", data, pe + 6)[0]
    optsize = struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    if struct.unpack_from("<H", data, opt)[0] != 0x10B:
        raise SystemExit("source is not PE32")
    base = struct.unpack_from("<I", data, opt + 28)[0]
    reloc_rva, reloc_size = struct.unpack_from("<II", data, opt + 96 + 5 * 8)
    secs = []
    for index in range(count):
        s = opt + optsize + 40 * index
        name = data[s:s + 8].rstrip(b"\0").decode("ascii")
        vsize, va, rawsize, rawptr = struct.unpack_from("<IIII", data, s + 8)
        secs.append((name, va, vsize, rawptr, rawsize))
    return base, secs, reloc_rva, reloc_size


def rva_to_offset(secs, rva, length):
    for name, va, vsize, rawptr, rawsize in secs:
        if va <= rva and rva + length <= va + vsize:
            if rva + length > va + rawsize:
                raise SystemExit(f"RVA {rva:#x}+{length:#x} not fully backed by file data in {name}")
            return name, rawptr + (rva - va)
    raise SystemExit(f"RVA {rva:#x}+{length:#x} not inside one section")


def relocations(data, base, secs, reloc_rva, reloc_size):
    _, offset = rva_to_offset(secs, reloc_rva, reloc_size)
    end = offset + reloc_size
    targets = []
    while offset < end:
        page, block = struct.unpack_from("<II", data, offset)
        if block < 8:
            break
        for index in range((block - 8) // 2):
            entry = struct.unpack_from("<H", data, offset + 8 + 2 * index)[0]
            if entry >> 12:
                targets.append(base + page + (entry & 0xFFF))
        offset += block
    return targets


def main(source_path, out_path):
    data = Path(source_path).read_bytes()
    digest = hashlib.sha256(data).hexdigest().upper()
    if digest != SOURCE_SHA256:
        raise SystemExit(f"source SHA-256 {digest} is not the analysed W10M rear sensor {SOURCE_SHA256}")
    base, secs, reloc_rva, reloc_size = sections(data)
    relocs = relocations(data, base, secs, reloc_rva, reloc_size)
    if not relocs:
        raise SystemExit("no base relocations parsed; refusing to certify tables as pointer-free")

    parts = []
    for name, macro, va, size, table_sha, role in TABLES:
        section, offset = rva_to_offset(secs, va - base, size)
        if section != ".data":
            raise SystemExit(f"{name}: expected .data, found {section}")
        table = data[offset:offset + size]
        inside = [hex(r) for r in relocs if va <= r < va + size]
        if inside:
            raise SystemExit(f"{name}: relocations inside the table {inside[:4]}")
        version = struct.unpack_from("<H", table, 0)[0]
        if version != CHROMATIX_VERSION:
            raise SystemExit(f"{name}: chromatix version {version:#06x} != {CHROMATIX_VERSION:#06x}")
        got = hashlib.sha256(table).hexdigest().upper()
        if got != table_sha:
            raise SystemExit(f"{name}: SHA-256 {got} != {table_sha}")
        rows = [", ".join(f"0x{b:02X}" for b in table[i:i + 16]) for i in range(0, size, 16)]
        parts.append(
            f"/* {role}: W10M VA 0x{va:08X} ({section}), 0x{size:X} bytes, SHA-256 {table_sha} */\n"
            f"#define {macro} 0x{size:X}u\n"
            f"static const UCHAR {name}[0x{size:X}] = {{\n    " + ",\n    ".join(rows) + "\n};\n")

    header = (
        "/* GENERATED by drivers/camera/tools/gen_chromatix_tables.py -- DO NOT EDIT, DO NOT DISTRIBUTE.\n"
        f" * Source: {Path(source_path).name} (Windows 10 Mobile rear sensor, ARM32)\n"
        f" * Source SHA-256: {SOURCE_SHA256}\n"
        " * Byte-exact copies of the static chromatix tables the original driver returns\n"
        " * (reverse-engineering/reports/CHROMATIX_TUNING_DATA.md). Verified: file hash, .data\n"
        " * placement, raw-file backing, no relocations inside, version 0x0304, per-table hash.\n"
        " */\n"
        "#pragma once\n\n"
        f"#define LUMIA_CHROMATIX_VERSION 0x{CHROMATIX_VERSION:04X}u\n\n" + "\n".join(parts))
    out = Path(out_path)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(header, encoding="ascii")
    print(f"Wrote {out} ({len(TABLES)} chromatix tables, {sum(t[3] for t in TABLES)} bytes, source verified)")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: gen_chromatix_tables.py SENSOR_SYS OUTPUT_HEADER")
    main(sys.argv[1], sys.argv[2])
