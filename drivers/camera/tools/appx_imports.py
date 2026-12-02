r"""List what an app bundle's ARM64 package needs from the OS, without installing it.

Reads an .msixbundle/.appxbundle (or a single .msix/.appx), picks the package for --arch (default arm64),
and prints:
  - the package identity, TargetDeviceFamily (MinVersion / MaxVersionTested) and PackageDependency entries;
  - every PE file's normal and delay imports.
With --list FILE it writes the imports that are NOT satisfied by a DLL inside the package itself as
"dll|function" lines ("dll|#ordinal" for ordinal imports). Copy that list to the phone and check it with
drivers/camera/tests/Check-ImportList.ps1 to find exports missing on the phone's Windows build.

Nothing is extracted to disk. Run with python -I.
"""
import argparse
import io
import pathlib
import re
import struct
import sys
import xml.etree.ElementTree as ET
import zipfile


def rva_to_off(sections, rva):
    for va, vsize, raw, rsize in sections:
        if va <= rva < va + max(vsize, rsize):
            return rva - va + raw
    return None


def cstr(data, off):
    end = data.index(b"\0", off)
    return data[off:end].decode("ascii", "replace")


def pe_imports(data):
    """Return (machine, [(dll, func, kind)]) for normal ('imp') and delay ('delay') imports of a PE32/PE32+ image."""
    if data[:2] != b"MZ":
        return None, []
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        return None, []
    machine, nsec = struct.unpack_from("<HH", data, pe + 4)
    opt_size = struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    pe64 = magic == 0x20B
    dd = opt + (112 if pe64 else 96)
    ndd = struct.unpack_from("<I", data, dd - 4)[0]
    dirs = [struct.unpack_from("<II", data, dd + 8 * i) for i in range(min(ndd, 16))]
    sections = []
    for i in range(nsec):
        s = opt + opt_size + 40 * i
        vsize, va, rsize, raw = struct.unpack_from("<IIII", data, s + 8)
        sections.append((va, vsize, raw, rsize))
    tsize, tfmt, ordflag = (8, "<Q", 1 << 63) if pe64 else (4, "<I", 1 << 31)
    out = []

    def thunks(dll, rva, kind):
        off = rva_to_off(sections, rva)
        while off is not None and off + tsize <= len(data):
            v = struct.unpack_from(tfmt, data, off)[0]
            if v == 0:
                break
            if v & ordflag:
                out.append((dll, f"#{v & 0xFFFF}", kind))
            else:
                hn = rva_to_off(sections, v & 0x7FFFFFFF)
                out.append((dll, cstr(data, hn + 2) if hn is not None else "?", kind))
            off += tsize

    if len(dirs) > 1 and dirs[1][0]:
        off = rva_to_off(sections, dirs[1][0])
        while off is not None:
            oft, _, _, name, ft = struct.unpack_from("<IIIII", data, off)
            if name == 0:
                break
            dll = cstr(data, rva_to_off(sections, name))
            thunks(dll, oft or ft, "imp")
            off += 20
    if len(dirs) > 13 and dirs[13][0]:
        off = rva_to_off(sections, dirs[13][0])
        while off is not None:
            attrs, name, _, iat, int_rva = struct.unpack_from("<IIIII", data, off)
            if name == 0:
                break
            dll = cstr(data, rva_to_off(sections, name))
            thunks(dll, int_rva or iat, "delay")
            off += 32
    return machine, out


def strip_ns(tag):
    return tag.split("}", 1)[-1]


def pick_package(path, arch):
    z = zipfile.ZipFile(path)
    names = z.namelist()
    if "AppxMetadata/AppxBundleManifest.xml" in names:
        root = ET.fromstring(z.read("AppxMetadata/AppxBundleManifest.xml"))
        for el in root.iter():
            if strip_ns(el.tag) == "Identity":
                print(f"bundle: {el.get('Name')} {el.get('Version')}")
        for el in root.iter():
            if strip_ns(el.tag) == "Package" and el.get("Type") == "application" and (el.get("Architecture") or "").lower() == arch:
                print(f"bundle entry: {el.get('FileName')} ({el.get('Size')} bytes, version {el.get('Version')})")
                return zipfile.ZipFile(io.BytesIO(z.read(el.get("FileName"))))
        sys.exit(f"no {arch} application package in bundle")
    return z


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("package")
    ap.add_argument("--arch", default="arm64")
    ap.add_argument("--list", metavar="FILE", help="write unresolved-in-package imports as dll|function lines")
    a = ap.parse_args()
    pkg = pick_package(a.package, a.arch.lower())
    man = ET.fromstring(pkg.read("AppxManifest.xml"))
    for el in man.iter():
        t = strip_ns(el.tag)
        if t == "Identity":
            print(f"package: {el.get('Name')} {el.get('Version')} {el.get('ProcessorArchitecture')}")
        elif t == "TargetDeviceFamily":
            print(f"target: {el.get('Name')} min={el.get('MinVersion')} maxTested={el.get('MaxVersionTested')}")
        elif t == "PackageDependency":
            print(f"dependency: {el.get('Name')} min={el.get('MinVersion')}")
    files = [n for n in pkg.namelist() if re.search(r"\.(dll|exe)$", n, re.I)]
    local = {pathlib.PurePosixPath(n).name.lower() for n in files}
    needed = set()
    for n in sorted(files):
        machine, imps = pe_imports(pkg.read(n))
        if machine is None:
            continue
        ext = [i for i in imps if i[0].lower() not in local]
        print(f"== {n}  machine=0x{machine:04X}  imports={len(imps)}  outside-package={len(ext)}")
        for dll, func, kind in ext:
            needed.add((dll, func))
    dlls = sorted({d.lower() for d, _ in needed})
    print(f"outside-package DLLs ({len(dlls)}): {', '.join(dlls)}")
    if a.list:
        pathlib.Path(a.list).write_text("".join(f"{d}|{f}\n" for d, f in sorted(needed, key=lambda x: (x[0].lower(), x[1]))), encoding="ascii")
        print(f"wrote {len(needed)} imports to {a.list}")


if __name__ == "__main__":
    main()
