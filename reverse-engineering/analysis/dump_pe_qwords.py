"""Dump little-endian 64-bit words at virtual addresses in a PE32+ image."""
import struct
import sys
from pathlib import Path

path = Path(sys.argv[1])
data = path.read_bytes()
pe_offset = struct.unpack_from("<I", data, 0x3C)[0]
coff = pe_offset + 4
section_count = struct.unpack_from("<H", data, coff + 2)[0]
optional_size = struct.unpack_from("<H", data, coff + 16)[0]
optional = coff + 20
magic = struct.unpack_from("<H", data, optional)[0]
if magic == 0x20B:
    image_base = struct.unpack_from("<Q", data, optional + 24)[0]
elif magic == 0x10B:
    image_base = struct.unpack_from("<I", data, optional + 28)[0]
else:
    raise ValueError(f"Unsupported PE optional-header magic 0x{magic:x}")
sections = []
for index in range(section_count):
    offset = optional + optional_size + index * 40
    name = data[offset:offset + 8].split(b"\0", 1)[0].decode("ascii", errors="replace")
    virtual_size, rva, raw_size, raw_offset = struct.unpack_from("<IIII", data, offset + 8)
    sections.append((name, rva, virtual_size, raw_offset, raw_size))

def read_va(address, size):
    rva = address - image_base
    for name, section_rva, virtual_size, raw_offset, raw_size in sections:
        if section_rva <= rva and rva + size <= section_rva + max(virtual_size, raw_size):
            delta = rva - section_rva
            if delta + size > raw_size:
                raise ValueError("Requested bytes are not backed by file data")
            return data[raw_offset + delta:raw_offset + delta + size]
    raise ValueError(f"VA 0x{address:x} is outside sections")

for argument in sys.argv[2:]:
    address = int(argument, 0)
    if address < image_base:
        address += image_base
    values = struct.unpack("<" + "Q" * 16, read_va(address, 128))
    print(f"{path.name} image base 0x{image_base:x}; qwords at 0x{address:x}")
    for index in range(0, 16, 4):
        print(f"0x{address + index * 8:x}: " + " ".join(f"0x{value:016x}" for value in values[index:index + 4]))
