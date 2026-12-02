#!/usr/bin/env python3
"""Read-only inventory of the Lumia 950 XL camera package and MainOS drivers.

Only reports beneath this project's reverse-engineering directory are written.
No third-party modules are required. PE parsing is deliberately limited to
observed headers, imports, exports, debug paths and strings; it does not claim
signature validation or complete dynamic dependency resolution.
"""
from __future__ import annotations

import hashlib
import json
import re
import struct
from datetime import datetime, timezone
from pathlib import Path

PROJECT = Path(r"C:\Users\USER\Desktop\Lumia950XL-Kimi-Development")
PACKAGE = Path(r"C:\Users\USER\Desktop\Lumia\WOA.Deployer\Downloaded\HARDWARE.CAMERA.MMO_8994\Drivers\Camera")
MAINOS = Path(r"C:\Users\USER\Desktop\woa\MainOS-drivers")
RE = PROJECT / "reverse-engineering"
REPORTS = RE / "reports"
STRINGS = REPORTS / "strings"
INFS = REPORTS / "inf-decoded"

MACHINES = {0x01C0: "ARM", 0x01C2: "Thumb", 0x01C4: "ARMNT (ARM32 Thumb-2)", 0xAA64: "ARM64", 0xA641: "ARM64EC", 0x014C: "x86", 0x8664: "x64"}
SUBSYSTEMS = {1: "Native", 2: "Windows GUI", 3: "Windows CUI"}


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest().upper()


def cstring(data: bytes, offset: int) -> str:
    end = data.find(b"\0", offset)
    if end < 0:
        end = len(data)
    return data[offset:end].decode("ascii", "replace")


def parse_pe(path: Path) -> dict:
    data = path.read_bytes()
    result = {"size": len(data), "sha256": sha256(path)}
    if len(data) < 0x40 or data[:2] != b"MZ":
        return {**result, "pe": False}
    peoff = struct.unpack_from("<I", data, 0x3C)[0]
    if peoff + 24 > len(data) or data[peoff:peoff + 4] != b"PE\0\0":
        return {**result, "pe": False}
    coff = peoff + 4
    machine, nsections, timestamp, _, _, opt_size, characteristics = struct.unpack_from("<HHIIIHH", data, coff)
    opt = coff + 20
    magic = struct.unpack_from("<H", data, opt)[0]
    pe32plus = magic == 0x20B
    if magic not in (0x10B, 0x20B):
        return {**result, "pe": False, "machine": MACHINES.get(machine, f"0x{machine:04X}")}
    entry_rva = struct.unpack_from("<I", data, opt + 16)[0]
    image_base = struct.unpack_from("<Q" if pe32plus else "<I", data, opt + 24)[0]
    subsystem = struct.unpack_from("<H", data, opt + 68)[0]
    dll_characteristics = struct.unpack_from("<H", data, opt + 70)[0]
    dirbase = opt + (112 if pe32plus else 96)
    directories = [struct.unpack_from("<II", data, dirbase + i * 8) for i in range(16)]
    secbase = opt + opt_size
    sections = []
    for i in range(nsections):
        off = secbase + i * 40
        name = data[off:off + 8].rstrip(b"\0").decode("ascii", "replace")
        vsize, va, rawsize, rawptr = struct.unpack_from("<IIII", data, off + 8)
        sections.append({"name": name, "rva": va, "virtual_size": vsize, "raw_offset": rawptr, "raw_size": rawsize})

    def rvaoff(rva: int) -> int | None:
        for s in sections:
            if s["rva"] <= rva < s["rva"] + max(s["virtual_size"], s["raw_size"]):
                delta = rva - s["rva"]
                if delta < s["raw_size"]:
                    return s["raw_offset"] + delta
        if 0 <= rva < len(data):
            return rva
        return None

    imports = []
    imp_rva, imp_size = directories[1]
    if imp_rva:
        desc = rvaoff(imp_rva)
        if desc is not None:
            for i in range(256):
                at = desc + i * 20
                if at + 20 > len(data):
                    break
                ilt, _, _, name_rva, iat = struct.unpack_from("<IIIII", data, at)
                if not any((ilt, name_rva, iat)):
                    break
                noff = rvaoff(name_rva)
                dll = cstring(data, noff) if noff is not None else "<unmapped>"
                functions = []
                thunk_rva = ilt or iat
                thunk_off = rvaoff(thunk_rva)
                if thunk_off is not None:
                    step = 8 if pe32plus else 4
                    fmt = "<Q" if pe32plus else "<I"
                    ordinal_flag = 1 << (63 if pe32plus else 31)
                    for j in range(8192):
                        toff = thunk_off + j * step
                        if toff + step > len(data):
                            break
                        value = struct.unpack_from(fmt, data, toff)[0]
                        if value == 0:
                            break
                        if value & ordinal_flag:
                            functions.append({"ordinal": value & 0xFFFF})
                        else:
                            hn = rvaoff(value & 0x7FFFFFFF)
                            functions.append({"name": cstring(data, hn + 2) if hn is not None else "<unmapped>"})
                imports.append({"dll": dll, "ilt_rva": ilt, "iat_rva": iat, "functions": functions})

    exports = []
    export_info = None
    exp_rva, exp_size = directories[0]
    if exp_rva:
        eo = rvaoff(exp_rva)
        if eo is not None and eo + 40 <= len(data):
            fields = struct.unpack_from("<IIHHIIIIIII", data, eo)
            _, _, _, _, name_rva, ordinal_base, nfunc, nname, funcs_rva, names_rva, ords_rva = fields
            no = rvaoff(name_rva)
            export_info = {"dll_name": cstring(data, no) if no is not None else None, "ordinal_base": ordinal_base, "function_count": nfunc, "name_count": nname}
            fo, noffs, oo = rvaoff(funcs_rva), rvaoff(names_rva), rvaoff(ords_rva)
            if fo is not None and noffs is not None and oo is not None:
                for i in range(min(nname, 65536)):
                    nrva = struct.unpack_from("<I", data, noffs + i * 4)[0]
                    ord_index = struct.unpack_from("<H", data, oo + i * 2)[0]
                    frva = struct.unpack_from("<I", data, fo + ord_index * 4)[0]
                    nameoff = rvaoff(nrva)
                    item = {"name": cstring(data, nameoff) if nameoff is not None else "<unmapped>", "ordinal": ordinal_base + ord_index, "rva": frva}
                    if exp_rva <= frva < exp_rva + exp_size:
                        foff = rvaoff(frva)
                        item["forwarder"] = cstring(data, foff) if foff is not None else "<unmapped>"
                    exports.append(item)

    pdb = None
    debug_rva, _ = directories[6]
    if debug_rva:
        do = rvaoff(debug_rva)
        if do is not None:
            for i in range(32):
                at = do + i * 28
                if at + 28 > len(data):
                    break
                _, _, _, _, dtype, size, _, raw = struct.unpack_from("<IIHHIIII", data, at)
                if dtype == 0 and size == 0 and raw == 0:
                    break
                if dtype == 2 and raw + 24 <= len(data) and data[raw:raw + 4] == b"RSDS":
                    pdb = cstring(data, raw + 24)
                    break

    result.update({
        "pe": True,
        "machine_hex": f"0x{machine:04X}",
        "architecture": MACHINES.get(machine, f"unknown 0x{machine:04X}"),
        "format": "PE32+" if pe32plus else "PE32",
        "timestamp_hex": f"0x{timestamp:08X}",
        "timestamp_utc": datetime.fromtimestamp(timestamp, timezone.utc).isoformat() if timestamp else None,
        "characteristics_hex": f"0x{characteristics:04X}",
        "subsystem": SUBSYSTEMS.get(subsystem, str(subsystem)),
        "dll_characteristics_hex": f"0x{dll_characteristics:04X}",
        "image_base_hex": f"0x{image_base:X}",
        "entry_point_rva_hex": f"0x{entry_rva:X}",
        "entry_point_va_hex": f"0x{image_base + entry_rva:X}",
        "entry_point_file_offset_hex": f"0x{rvaoff(entry_rva):X}" if rvaoff(entry_rva) is not None else None,
        "sections": sections,
        "certificate_table": {"file_offset_hex": f"0x{directories[4][0]:X}", "size": directories[4][1]} if directories[4][0] else None,
        "pdb_path": pdb,
        "imports": imports,
        "export_info": export_info,
        "exports": exports,
    })
    return result


def decode_text(path: Path) -> str:
    data = path.read_bytes()
    if data.startswith((b"\xff\xfe", b"\xfe\xff")):
        return data.decode("utf-16")
    for encoding in ("utf-8-sig", "utf-16-le", "cp1252"):
        try:
            text = data.decode(encoding)
            if "\x00" not in text[:200]:
                return text
        except UnicodeDecodeError:
            pass
    return data.decode("cp1252", "replace")


def extract_strings(path: Path, output: Path) -> dict:
    data = path.read_bytes()
    rows = []
    for match in re.finditer(rb"[\x20-\x7e]{4,}", data):
        rows.append({"offset": match.start(), "encoding": "ascii", "text": match.group().decode("ascii")})
    # Require alternating NUL high bytes to avoid treating arbitrary ASCII runs as UTF-16.
    for match in re.finditer(rb"(?:[\x20-\x7e]\x00){4,}", data):
        rows.append({"offset": match.start(), "encoding": "utf-16le", "text": match.group().decode("utf-16le")})
    rows.sort(key=lambda x: (x["offset"], x["encoding"]))
    with output.open("w", encoding="utf-8") as f:
        for row in rows:
            f.write(f"0x{row['offset']:08X}\t{row['encoding']}\t{row['text']}\n")
    interesting = re.compile(r"(?i)camera|qccam|sensor|isp|jpeg|flash|i2c|gpio|csi|cci|vfe|avs|ksfilter|kspin|ioctl|wdf|driverentry|adddevice|dispatch|\.pdb|\.sys|\.dll|\.dcc|\.dfc|firmware|tuning|calibr|actuator|ois|eeprom|led|qcom|pureview|icaros")
    selected = [r for r in rows if interesting.search(r["text"])]
    return {"string_count": len(rows), "interesting_strings": selected, "strings_file": str(output.relative_to(PROJECT))}


def main() -> None:
    REPORTS.mkdir(parents=True, exist_ok=True)
    STRINGS.mkdir(parents=True, exist_ok=True)
    INFS.mkdir(parents=True, exist_ok=True)
    package_files = sorted(p for p in PACKAGE.rglob("*") if p.is_file())
    records = []
    for path in package_files:
        rel = path.relative_to(PACKAGE)
        record = {"path": str(rel), "extension": path.suffix.lower(), "size": path.stat().st_size, "sha256": sha256(path)}
        if path.suffix.lower() in (".sys", ".dll"):
            record["pe"] = parse_pe(path)
            safe = str(rel).replace("\\", "__").replace("/", "__")
            record["strings"] = extract_strings(path, STRINGS / f"{safe}.txt")
        elif path.suffix.lower() == ".inf":
            text = decode_text(path)
            out = INFS / f"{str(rel).replace(chr(92), '__')}.txt"
            out.write_text(text, encoding="utf-8")
            record["inf"] = {
                "decoded_copy": str(out.relative_to(PROJECT)),
                "hardware_ids": sorted(set(re.findall(r"(?i)(?:ACPI|VIDEO|ROOT|UMDF2)\\[A-Z0-9_&]+", text))),
                "services": sorted(set(re.findall(r"(?im)^\s*AddService\s*=\s*([^,\r\n]+)", text))),
                "service_binaries": sorted(set(x.strip() for x in re.findall(r"(?im)^\s*ServiceBinary\s*=\s*(.+)$", text))),
                "add_reg_lines": [line.strip() for line in text.splitlines() if line.lstrip().upper().startswith(("HKR,", "HKLM,"))],
            }
        elif path.suffix.lower() in (".dcc", ".dfc"):
            data = path.read_bytes()
            record["calibration"] = {
                "header_hex": data[:64].hex(" ").upper(),
                "embedded_ascii_name": data[8:16].decode("ascii", "replace") if len(data) >= 16 else None,
                "format_identified": False,
                "note": "Opaque calibration/tuning container; no firmware or register semantics inferred from the header.",
            }
        records.append(record)

    # Compare package binaries and calibration files with same-named MainOS copies.
    mainos_matches = []
    for path in package_files:
        if path.suffix.lower() not in (".sys", ".dll", ".dcc", ".dfc"):
            continue
        candidates = [MAINOS / path.name, MAINOS / "umdf" / path.name]
        for candidate in candidates:
            if candidate.exists():
                # MainOS is the ARM32 reference. Do not present an ARM64 package
                # image versus the ARM32 MainOS file as a same-architecture diff.
                if path.suffix.lower() in (".sys", ".dll"):
                    package_arch = parse_pe(path).get("architecture")
                    mainos_arch = parse_pe(candidate).get("architecture")
                    if package_arch != mainos_arch:
                        break
                mainos_matches.append({"package": str(path.relative_to(PACKAGE)), "mainos": str(candidate.relative_to(MAINOS)), "identical": sha256(path) == sha256(candidate), "package_sha256": sha256(path), "mainos_sha256": sha256(candidate)})
                break

    # Primary-reference-only camera-named files not represented in the package.
    packaged_names = {p.name.lower() for p in package_files}
    primary_only = []
    for path in MAINOS.rglob("*"):
        if not path.is_file():
            continue
        if re.search(r"(?i)qccam|icaros_cam|cameraauthentication|\.dcc$|\.dfc$", path.name) and path.name.lower() not in packaged_names:
            primary_only.append({"path": str(path.relative_to(MAINOS)), "size": path.stat().st_size, "sha256": sha256(path)})

    output = {
        "scope": {"package_root": str(PACKAGE), "mainos_root": str(MAINOS), "package_file_count": len(package_files)},
        "method": "Static read-only parsing with Python standard library; imports/exports are PE table observations, strings are byte-pattern observations, and no signature or runtime behavior is verified.",
        "files": records,
        "mainos_matches": mainos_matches,
        "primary_only": primary_only,
    }
    (REPORTS / "camera_binary_inventory.json").write_text(json.dumps(output, indent=2, ensure_ascii=False), encoding="utf-8")

    lines = ["# Camera binary inventory (generated)", "", "Static observations only. See `camera_binary_inventory.json` for complete sections, imports, exports and string selections.", "", "| Package path | Size | Architecture | Entry RVA | Imported DLLs | Exports | SHA-256 |", "|---|---:|---|---|---|---:|---|"]
    for r in records:
        if "pe" not in r:
            continue
        pe = r["pe"]
        imports = ", ".join(i["dll"] for i in pe.get("imports", []))
        lines.append(f"| `{r['path']}` | {r['size']} | {pe.get('architecture')} | {pe.get('entry_point_rva_hex')} | {imports} | {len(pe.get('exports', []))} | `{r['sha256']}` |")
    lines += ["", "## MainOS identity comparison", "", "| Package | MainOS | Byte-identical |", "|---|---|---|"]
    for m in mainos_matches:
        lines.append(f"| `{m['package']}` | `{m['mainos']}` | {m['identical']} |")
    (REPORTS / "CAMERA_BINARY_INVENTORY.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"Wrote {len(records)} package file records, {len(mainos_matches)} MainOS comparisons")


if __name__ == "__main__":
    main()
