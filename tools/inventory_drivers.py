#!/usr/bin/env python3
"""Static, read-only driver inventory and correlation for the Lumia 950 XL project.

The script reads the original MainOS driver extraction and the WOA Deployer
Downloaded tree. It writes reports only to the selected output directory. PE
headers, imports, exports, and Windows version resources are parsed directly;
INF statements and package paths are kept distinct from filename hypotheses.
No disassembly, installation, signing verification, or runtime testing is done.
"""

from __future__ import annotations

import argparse
import csv
import ctypes
from ctypes import wintypes
import datetime as dt
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import sys
from collections import Counter, defaultdict
from typing import Iterable


MACHINES = {
    0x0000: "Unknown",
    0x014C: "x86",
    0x01C0: "ARM",
    0x01C2: "Thumb",
    0x01C4: "ARM",
    0xAA64: "ARM64",
    0x8664: "x64",
    0x0200: "IA64",
}
SUBSYSTEMS = {
    0: "Unknown",
    1: "Native",
    2: "Windows GUI",
    3: "Windows CUI",
    5: "OS/2 CUI",
    7: "POSIX CUI",
    9: "Windows CE GUI",
    10: "EFI application",
    11: "EFI boot service driver",
    12: "EFI runtime driver",
    13: "EFI ROM",
    14: "Xbox",
    16: "Windows boot application",
}
DRIVER_EXTENSIONS = {
    ".sys", ".dll", ".exe", ".efi", ".pe32", ".te", ".winmd", ".wdf",
    ".bin", ".img", ".mbn", ".tlv", ".dcc", ".dfc", ".dat", ".acdb",
    ".ffs", ".fv", ".fd", ".raw", ".stripped", ".elf",
}
CATEGORY_ORDER = [
    "Camera", "Sensors", "Input/HID/Touch", "Display/Graphics", "Audio",
    "Wi-Fi", "Bluetooth", "Cellular/Modem", "NFC", "USB", "Storage",
    "Power/Battery/PMIC", "Security/Trusted Execution", "SoC/Bus/Platform",
    "Network", "Filesystem", "System/Kernel", "UEFI/Firmware",
    "Deployment/Package", "Documentation/Metadata", "Media/Resources",
    "Other/Unknown",
]
FIELDS = [
    "source", "filename", "extension", "bytes", "sha256", "architecture",
    "pe_machine", "pe_details", "driver_type", "driver_category",
    "relative_location", "hardware_association", "verified_description",
    "description_basis", "dependencies", "woa_equivalent", "compatibility",
    "re_status", "hardware_ids", "inf_associations", "imports", "exports",
    "version_original_filename", "version_file_description",
    "version_product_name", "version_file_version", "version_company_name",
]


def clean(value: object) -> str:
    if value is None:
        return ""
    return str(value).replace("\x00", "").strip()


def one_line(value: object) -> str:
    return re.sub(r"\s+", " ", clean(value))


def md(value: object) -> str:
    return one_line(value).replace("|", "\\|") or "—"


def relpath(path: Path, root: Path) -> str:
    return path.relative_to(root).as_posix()


def read_text(path: Path) -> str:
    data = path.read_bytes()
    if data.startswith((b"\xff\xfe", b"\xfe\xff")):
        return data.decode("utf-16", errors="replace")
    if data.startswith(b"\xef\xbb\xbf"):
        return data.decode("utf-8-sig", errors="replace")
    if len(data) > 2 and data[1:2] == b"\x00":
        return data.decode("utf-16-le", errors="replace")
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        return data.decode("cp1252", errors="replace")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def cstring(data: bytes, offset: int, limit: int = 4096) -> str:
    if offset < 0 or offset >= len(data):
        return ""
    end = data.find(b"\x00", offset, min(len(data), offset + limit))
    if end < 0:
        end = min(len(data), offset + limit)
    return data[offset:end].decode("ascii", errors="replace")


def version_info(path: Path) -> dict[str, str]:
    """Read standard version strings through the Windows Version API."""
    result = {key: "" for key in (
        "FileDescription", "ProductName", "OriginalFilename", "FileVersion",
        "ProductVersion", "CompanyName",
    )}
    if os.name != "nt":
        return result
    try:
        version = ctypes.WinDLL("version", use_last_error=True)
        get_size = version.GetFileVersionInfoSizeW
        get_size.argtypes = [wintypes.LPCWSTR, ctypes.POINTER(wintypes.DWORD)]
        get_size.restype = wintypes.DWORD
        get_info = version.GetFileVersionInfoW
        get_info.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, wintypes.LPVOID]
        get_info.restype = wintypes.BOOL
        query = version.VerQueryValueW
        query.argtypes = [wintypes.LPCVOID, wintypes.LPCWSTR,
                          ctypes.POINTER(wintypes.LPVOID), ctypes.POINTER(wintypes.UINT)]
        query.restype = wintypes.BOOL
        name = str(path)
        size = get_size(name, None)
        if not size:
            return result
        buffer = ctypes.create_string_buffer(size)
        if not get_info(name, 0, size, buffer):
            return result

        def get_value(subkey: str) -> str:
            pointer = wintypes.LPVOID()
            length = wintypes.UINT()
            if not query(buffer, subkey, ctypes.byref(pointer), ctypes.byref(length)):
                return ""
            if not pointer.value or not length.value:
                return ""
            return clean(ctypes.wstring_at(pointer.value, length.value - 1))

        translations = ["040904b0", "040904B0", "000004b0"]
        raw_translation = get_value("\\VarFileInfo\\Translation")
        # VerQueryValue returns binary translation data, not useful as text. Query
        # common Unicode/English pages first, then discover pages from raw bytes.
        pointer = wintypes.LPVOID()
        length = wintypes.UINT()
        if query(buffer, "\\VarFileInfo\\Translation", ctypes.byref(pointer), ctypes.byref(length)):
            if pointer.value and length.value >= 4:
                raw = ctypes.string_at(pointer.value, length.value)
                for pos in range(0, len(raw) - 3, 4):
                    lang, page = struct.unpack_from("<HH", raw, pos)
                    translations.append(f"{lang:04x}{page:04x}")
        for key in result:
            for translation in dict.fromkeys(translations):
                value = get_value(f"\\StringFileInfo\\{translation}\\{key}")
                if value:
                    result[key] = value
                    break
    except (OSError, ValueError, ctypes.ArgumentError):
        pass
    return result


def parse_pe(path: Path) -> dict | None:
    """Parse PE/COFF headers, imported modules, and exported names."""
    try:
        data = path.read_bytes()
    except OSError:
        return None
    if len(data) < 0x40 or data[:2] != b"MZ":
        return None
    try:
        pe_offset = struct.unpack_from("<I", data, 0x3C)[0]
        if pe_offset < 0 or pe_offset + 24 > len(data) or data[pe_offset:pe_offset + 4] != b"PE\0\0":
            return None
        coff = pe_offset + 4
        machine, section_count, timestamp = struct.unpack_from("<HHI", data, coff)
        optional_size, characteristics = struct.unpack_from("<HH", data, coff + 16)
        optional = coff + 20
        if optional + optional_size > len(data) or optional_size < 2:
            return None
        magic = struct.unpack_from("<H", data, optional)[0]
        if magic == 0x10B:
            pe_kind = "PE32"
            directory_base = optional + 96
            number_rva_offset = optional + 92
            image_base = struct.unpack_from("<I", data, optional + 28)[0]
        elif magic == 0x20B:
            pe_kind = "PE32+"
            directory_base = optional + 112
            number_rva_offset = optional + 108
            image_base = struct.unpack_from("<Q", data, optional + 24)[0]
        else:
            pe_kind = f"Unknown optional header 0x{magic:04x}"
            directory_base = optional + optional_size
            number_rva_offset = optional + optional_size
            image_base = 0
        entry_point = struct.unpack_from("<I", data, optional + 16)[0]
        subsystem = struct.unpack_from("<H", data, optional + 68)[0]
        dll_characteristics = struct.unpack_from("<H", data, optional + 70)[0]
        directory_count = 0
        if number_rva_offset + 4 <= optional + optional_size:
            directory_count = struct.unpack_from("<I", data, number_rva_offset)[0]
        directories = []
        for index in range(min(directory_count, 16)):
            pos = directory_base + index * 8
            if pos + 8 <= optional + optional_size and pos + 8 <= len(data):
                directories.append(struct.unpack_from("<II", data, pos))
            else:
                directories.append((0, 0))
        sections = []
        section_offset = optional + optional_size
        for index in range(section_count):
            pos = section_offset + index * 40
            if pos + 40 > len(data):
                break
            name = data[pos:pos + 8].split(b"\0", 1)[0].decode("ascii", errors="replace")
            virtual_size, virtual_address, raw_size, raw_offset = struct.unpack_from("<IIII", data, pos + 8)
            section_flags = struct.unpack_from("<I", data, pos + 36)[0]
            sections.append({
                "name": name, "virtual_size": virtual_size,
                "virtual_address": virtual_address, "raw_size": raw_size,
                "raw_offset": raw_offset, "flags": section_flags,
            })

        def rva_offset(rva: int) -> int | None:
            for section in sections:
                start = section["virtual_address"]
                span = max(section["virtual_size"], section["raw_size"])
                if start <= rva < start + span:
                    delta = rva - start
                    if delta < section["raw_size"]:
                        offset = section["raw_offset"] + delta
                        return offset if 0 <= offset < len(data) else None
                    return None
            return rva if 0 <= rva < len(data) else None

        imports = []
        if len(directories) > 1 and directories[1][0]:
            offset = rva_offset(directories[1][0])
            if offset is not None:
                for index in range(4096):
                    pos = offset + index * 20
                    if pos + 20 > len(data):
                        break
                    descriptor = data[pos:pos + 20]
                    if descriptor == b"\0" * 20:
                        break
                    name_rva = struct.unpack_from("<I", descriptor, 12)[0]
                    name_offset = rva_offset(name_rva)
                    if name_offset is not None:
                        name = cstring(data, name_offset, 512)
                        if name:
                            imports.append(name)
        exports = []
        export_details = ""
        if directories and directories[0][0]:
            offset = rva_offset(directories[0][0])
            if offset is not None and offset + 40 <= len(data):
                number_functions, number_names = struct.unpack_from("<II", data, offset + 20)
                names_rva = struct.unpack_from("<I", data, offset + 32)[0]
                names_offset = rva_offset(names_rva)
                if names_offset is not None:
                    for index in range(min(number_names, 65536)):
                        pos = names_offset + index * 4
                        if pos + 4 > len(data):
                            break
                        name_offset = rva_offset(struct.unpack_from("<I", data, pos)[0])
                        if name_offset is not None:
                            name = cstring(data, name_offset, 1024)
                            if name:
                                exports.append(name)
                export_details = f"; {number_functions} export slots/{number_names} named"
        try:
            stamp = dt.datetime.fromtimestamp(timestamp, tz=dt.timezone.utc).isoformat()
        except (OverflowError, OSError, ValueError):
            stamp = f"raw 0x{timestamp:08x}"
        machine_name = MACHINES.get(machine, "Unknown")
        architecture = machine_name if machine in (0x014C, 0x01C4, 0xAA64, 0x8664, 0x0200) else "Unknown"
        if machine == 0x01C4:
            architecture = "ARM32"
        elif machine == 0xAA64:
            architecture = "ARM64"
        elif machine == 0x014C:
            architecture = "x86"
        elif machine == 0x8664:
            architecture = "x86-64"
        flags = []
        if characteristics & 0x2000:
            flags.append("DLL")
        if characteristics & 0x0002:
            flags.append("executable image")
        if characteristics & 0x0100 and pe_kind == "PE32":
            flags.append("32-bit machine")
        if dll_characteristics & 0x0020:
            flags.append("high-entropy VA")
        if dll_characteristics & 0x0040:
            flags.append("dynamic base")
        if dll_characteristics & 0x0100:
            flags.append("NX compatible")
        if dll_characteristics & 0x4000:
            flags.append("Control Flow Guard")
        security = directories[4] if len(directories) > 4 else (0, 0)
        details = (
            f"{pe_kind}; {machine_name}; subsystem {SUBSYSTEMS.get(subsystem, str(subsystem))}; "
            f"link timestamp {stamp}; entry RVA 0x{entry_point:x}; image base 0x{image_base:x}; "
            f"{len(sections)} sections ({', '.join(s['name'] for s in sections)}); "
            f"{len(imports)} imported modules; {len(exports)} named exports{export_details}; "
            f"characteristics 0x{characteristics:04x} ({', '.join(flags) or 'none listed'}); "
            f"DLL characteristics 0x{dll_characteristics:04x}; "
            f"embedded Authenticode directory {'present' if security[0] and security[1] else 'absent'} "
            f"(presence only; signature not validated)"
        )
        return {
            "machine": machine,
            "machine_text": f"0x{machine:04x} ({machine_name})",
            "architecture": architecture,
            "details": details,
            "imports": sorted(set(imports), key=str.lower),
            "exports": sorted(set(exports), key=str.lower),
            "timestamp": timestamp,
            "subsystem": SUBSYSTEMS.get(subsystem, str(subsystem)),
            "is_dll": bool(characteristics & 0x2000),
            "pe_kind": pe_kind,
        }
    except (IndexError, struct.error, ValueError, OverflowError):
        return None


def parse_inf(path: Path, root: Path) -> dict:
    text = read_text(path)
    sections: dict[str, list[str]] = defaultdict(list)
    current = ""
    for raw in text.splitlines():
        line = raw.strip()
        if not line or line.startswith(";"):
            continue
        match = re.match(r"^\[([^]]+)\]", line)
        if match:
            current = match.group(1).strip().lower()
            continue
        # Remove comments outside the common simple INF case. Quoted semicolons
        # are retained by this conservative split.
        if ";" in line and line.count('"') % 2 == 0:
            line = line.split(";", 1)[0].rstrip()
        if current and line:
            sections[current].append(line)
    strings: dict[str, str] = {}
    for line in sections.get("strings", []):
        if "=" in line:
            key, value = line.split("=", 1)
            strings[key.strip().lower()] = value.strip().strip('"')

    def expand(value: str) -> str:
        def replace(match: re.Match) -> str:
            return strings.get(match.group(1).lower(), match.group(0))
        return re.sub(r"%([^%]+)%", replace, value).strip().strip('"')

    version_lines = sections.get("version", [])
    version_values = {}
    catalogs = []
    architectures = set()
    for section_name, lines in sections.items():
        if re.search(r"\.ntarm64(?:\.|$)", section_name):
            architectures.add("ARM64")
        if re.search(r"\.ntarm(?:\.|$)", section_name):
            architectures.add("ARM32")
    for line in version_lines:
        if "=" not in line:
            continue
        key, value = line.split("=", 1)
        key = key.strip()
        value = expand(value)
        version_values[key] = value
        if key.lower().startswith("catalogfile"):
            catalogs.append(value)
            if key.lower().endswith("ntarm64"):
                architectures.add("ARM64")
            elif key.lower().endswith("ntarm"):
                architectures.add("ARM32")
    models = []
    hardware_ids = []
    install_sections = []
    # Only sections named by [Manufacturer] are device-models sections. Parsing
    # every section would incorrectly turn AddService/CopyFiles directives and
    # service-install section names into device descriptions or hardware IDs.
    model_bases = set()
    for line in sections.get("manufacturer", []):
        if "=" not in line:
            continue
        _manufacturer, right = line.split("=", 1)
        parts = [part.strip() for part in right.split(",")]
        if parts and parts[0]:
            model_bases.add(expand(parts[0]).lower())
    for section_name, lines in sections.items():
        base_name = section_name.split(".", 1)[0].lower()
        if base_name not in model_bases:
            continue
        for line in lines:
            if "=" not in line:
                continue
            left, right = line.split("=", 1)
            parts = [part.strip() for part in right.split(",")]
            if not parts or not parts[0]:
                continue
            ids = [expand(part) for part in parts[1:] if part and not part.startswith("{")]
            if not ids:
                continue
            description = expand(left)
            models.append(description)
            hardware_ids.extend(ids)
            install_sections.append(parts[0].lower())
    dependencies = []
    service_binaries = []
    for section_name, lines in sections.items():
        for line in lines:
            if "=" not in line:
                continue
            key, value = line.split("=", 1)
            key_lower = key.strip().lower()
            if key_lower in {"dependencies", "loadordergroup", "requiredprivileges"}:
                dependencies.extend(expand(part) for part in value.split(",") if part.strip())
            if key_lower == "servicebinary":
                service_binaries.append(expand(value))
    # Keep only plausible model IDs; this excludes install-section decorations.
    hardware_ids = sorted({item for item in hardware_ids if re.search(r"[\\&_]", item)}, key=str.lower)
    models = sorted({item for item in models if item and not item.startswith("%")}, key=str.lower)
    return {
        "path": path,
        "relative": relpath(path, root),
        "package": path.relative_to(root).parts[0] if path.relative_to(root).parts else "",
        "text": text,
        "models": models,
        "hardware_ids": hardware_ids,
        "architectures": sorted(architectures),
        "catalogs": catalogs,
        "dependencies": sorted(set(dependencies), key=str.lower),
        "service_binaries": service_binaries,
        "provider": version_values.get("Provider", ""),
        "class": version_values.get("Class", ""),
        "driverver": version_values.get("DriverVer", ""),
    }


def category_for(relative: str, extension: str) -> str:
    value = relative.lower()
    name = value.rsplit("/", 1)[-1]
    if "hardware.camera" in value or "/camera/" in f"/{value}" or re.search(r"qccam|cameraauth|icaros_cam", name) or extension in {".dcc", ".dfc"}:
        return "Camera"
    if re.search(r"synaptics|tchhid|touch|buttonconverter|kbd|mouclass|mouhid", name):
        return "Input/HID/Touch"
    if re.search(r"sensor|alsprx|fusionv2|pedometer|hall_|haptics", name) and "qccam" not in name:
        return "Sensors"
    if re.search(r"hid|nfc", name):
        return "NFC" if "nfc" in name else "Input/HID/Touch"
    if re.search(r"display|graphics|dxg|basicrender|gpu|monitor|oempanel|miradisp|colordata|\.icm$", name):
        return "Display/Graphics"
    if re.search(r"audio|qcaud|portcls|drmk|slimbus|\.wav$|\.wma$", name):
        return "Audio"
    if re.search(r"wlan|wifi|nwifi|vwifi|bdwlan|qwlan", name):
        return "Wi-Fi"
    if re.search(r"bth|bluetooth|rfcomm|qcbtuart", name):
        return "Bluetooth"
    if re.search(r"cell|ril|rmnet|mbb|qmux|lte|remoteat|remotefs|ipcrouter|adsprpc", name):
        return "Cellular/Modem"
    if re.search(r"usb|ucm|ucx|ufn|urs|typec|chipidea|synopsys", name):
        return "USB"
    if re.search(r"sdhost|sdbus|sdport|sdstor|stor|disk|partmgr|volmgr|mountmgr|fvevol|dumpfve|minvol", name):
        return "Storage"
    if re.search(r"batt|power|pmic|spmi|fxppm|acpi|pdc|gpuenergy|touch_power", name):
        return "Power/Battery/PMIC"
    if re.search(r"secure|security|trust|tpm|tbs|sec|crypto|crypt|bcrypt|cng|ksec|appid|origa|auth", name) and "cameraauth" not in name:
        return "Security/Trusted Execution"
    if "uefi" in value or extension in {".ffs", ".fv", ".fd", ".efi", ".pe32", ".te"}:
        return "UEFI/Firmware"
    if re.search(r"qc(gpio|i2c|spi|smmu|scm|pil|pep|subsys|smd|ocmem|tree|adc|epm|ipc|cdi|bif|mipi|rpen|mbam)|msgpio|spbcx|sercx|pci\.sys", name):
        return "SoC/Bus/Platform"
    if re.search(r"tcpip|afd\.sys|http\.sys|ndis|netio|netact|ndu|nsi|wfplwfs|fw_pk|fwpp|fwpk|pacer|wan|ras|vpn|win nat|winnat|ipnat|tdi|tdx|msrpc|nwifi", name):
        return "Network"
    if re.search(r"ntfs|fastfat|exfat|fileinfo|filecrypt|flt|fs_rec|wim|wof|clipsp", name):
        return "Filesystem"
    if extension in {".txt", ".md", ".json", ".xml", ".map", ".pdb", ".offset", ".xref", ".guided", ".gitignore"}:
        return "Documentation/Metadata"
    if extension in {".cab", ".appx", ".appxbundle", ".msixbundle", ".ppkg", ".devicemetadata-ms", ".cat", ".cat_", ".inf", ".inf_"} or "deployment-scripts" in value:
        return "Deployment/Package"
    if extension in {".wav", ".wma", ".ico", ".bmp", ".jpg", ".png", ".mui", ".pri", ".apri"}:
        return "Media/Resources"
    if extension in {".sys", ".dll", ".exe", ".wdf"} or name in {"hosts", "services", "protocol", "networks"}:
        return "System/Kernel"
    if extension in {".bin", ".img", ".mbn", ".tlv", ".acdb", ".raw", ".elf", ".stripped"}:
        return "UEFI/Firmware"
    return "Other/Unknown"


def driver_type_for(relative: str, extension: str, pe: dict | None, category: str) -> str:
    name = relative.rsplit("/", 1)[-1].lower()
    if extension == ".sys":
        return "Kernel-mode driver (extension/path; PE metadata separately verified)" if pe else "SYS file (not a parseable PE)"
    if extension == ".dll":
        if "/umdf/" in f"/{relative.lower()}" or "umdf" in name:
            return "User-mode driver/library (UMDF path evidence; DLL)"
        return "User-mode driver/library (DLL)"
    if extension == ".exe":
        return "Executable/tool"
    if extension in {".inf", ".inf_"}:
        return "INF installation manifest" + (" (compressed/renamed; not parsed as INF)" if extension == ".inf_" else "")
    if extension in {".cat", ".cat_"}:
        return "Security catalog (signature not validated)"
    if extension in {".dcc", ".dfc"}:
        return "Camera calibration data (WOA path corroboration; opaque format)" if "hardware.camera" in relative.lower() else "Opaque DCC/DFC data (camera association initially filename-based)"
    if extension == ".mui":
        return "Multilingual resource"
    if extension in {".ffs", ".fv", ".fd", ".pe32", ".te", ".efi"}:
        return "UEFI/firmware component"
    if extension in {".bin", ".img", ".mbn", ".tlv", ".acdb", ".raw", ".elf", ".stripped"}:
        return "Firmware/data blob (format not reverse engineered)"
    if extension in {".dat", ".msc", ".sam", ".wdf", ".xml", ".json", ".ui"}:
        return "Configuration/metadata/resource"
    if extension in {".cab", ".appx", ".appxbundle", ".msixbundle", ".ppkg", ".devicemetadata-ms"}:
        return "Deployment/package container"
    if extension in {".txt", ".md", ".map", ".pdb", ".offset", ".xref", ".guided", ".gitignore"}:
        return "Documentation/debug/build metadata"
    if extension in {".wav", ".wma", ".ico", ".bmp", ".jpg", ".png", ".pri", ".apri"}:
        return "Media/application resource"
    if extension in {".cmd", ".sign"}:
        return "Deployment script/signature artifact"
    if pe:
        return "PE image (nonstandard extension)"
    return "Unidentified/non-PE data"


def path_architecture(relative: str, extension: str, inf_architectures: Iterable[str] = ()) -> str:
    parts = {part.lower() for part in relative.split("/")}
    lower = relative.lower()
    arches = set(inf_architectures)
    if "arm64" in parts or ".arm64." in lower or "arm64" in Path(lower).stem.split("."):
        arches.add("ARM64")
    if "arm" in parts or ".arm." in lower:
        arches.add("ARM32")
    if arches:
        return " + ".join(sorted(arches)) + " (path/name/INF evidence; not a PE machine reading)"
    if extension in {".dcc", ".dfc", ".dat", ".msc", ".sam", ".tlv", ".bin", ".img", ".mbn", ".acdb", ".wav", ".wma", ".txt", ".md", ".json", ".xml", ".inf", ".cat"}:
        return "Not established (non-PE; no architecture assumed)"
    return "Unknown (non-PE)"


def filename_hardware_hypothesis(relative: str, category: str) -> str:
    name = relative.rsplit("/", 1)[-1]
    lower = name.lower()
    camera_patterns = [
        (r"qccamcore", "MSM8994 camera core"),
        (r"qccamrearsensor_primary", "MSM8994 rear/primary camera sensor (SMIApp)"),
        (r"qccamfrontsensor_secondary", "MSM8994 front/secondary camera sensor (SMIApp)"),
        (r"qccamsensor_tertiary", "MSM8994 tertiary camera sensor (SMIApp); iris role requires corroboration"),
        (r"qccamflashtertiary", "MSM8994 tertiary camera flash"),
        (r"qccamflash", "MSM8994 rear camera flash"),
        (r"qccamisp", "MSM8994 camera ISP"),
        (r"qccamjpege", "MSM8994 camera JPEG encoder"),
        (r"qccamplatform", "MSM8994 camera platform"),
        (r"qccamavs", "MSM8994 camera audio/video stream or AVS component (exact expansion unverified)"),
        (r"icaros_cam_esp_thermal", "camera ESP thermal component"),
        (r"icaros_cam_esp", "camera ESP component"),
        (r"cameraauthentication", "camera authentication"),
    ]
    for pattern, description in camera_patterns:
        if re.search(pattern, lower):
            return f"Filename hypothesis: {description}; not independently verified from the original extraction."
    if lower.endswith((".dcc", ".dfc")):
        return "Opaque calibration identifier; camera association is a filename/format hypothesis until correlated with WOA package context."
    if lower.startswith("qc") and "8994" in lower:
        return f"Filename hypothesis: Qualcomm MSM8994 {category} component; exact hardware binding not verified in the original extraction."
    if category != "Other/Unknown":
        return f"Filename/path hypothesis: {category}; no original INF hardware ID is available."
    return "Unknown — no verified hardware association in the original extraction."


def inf_for_record(record: dict, inf_entries: list[dict], basename_to_infs: dict[str, list[dict]]) -> list[dict]:
    if record["source"] != "WOA_DOWNLOADED":
        return []
    relative = record["relative_location"]
    package = relative.split("/", 1)[0]
    name = record["filename"].lower()
    candidates = [entry for entry in basename_to_infs.get(name, []) if entry["package"] == package]
    if record["extension"] == ".inf":
        own = [entry for entry in inf_entries if entry["relative"].lower() == relative.lower()]
        return own
    if record["extension"] == ".cat":
        stem = re.sub(r"\.(?:arm64|arm)?\.cat$", "", name)
        for entry in inf_entries:
            if entry["package"] != package:
                continue
            for catalog in entry["catalogs"]:
                cat_stem = re.sub(r"\.(?:arm64|arm)?\.cat$", "", Path(catalog).name.lower())
                if cat_stem == stem:
                    candidates.append(entry)
    unique = {entry["relative"]: entry for entry in candidates}
    return sorted(unique.values(), key=lambda entry: entry["relative"].lower())


def inventory(root: Path, source: str) -> tuple[list[dict], list[dict]]:
    files = sorted((path for path in root.rglob("*") if path.is_file()), key=lambda path: relpath(path, root).lower())
    inf_entries = []
    if source == "WOA_DOWNLOADED":
        for path in files:
            if path.suffix.lower() == ".inf":
                try:
                    inf_entries.append(parse_inf(path, root))
                except (OSError, UnicodeError, ValueError) as exc:
                    print(f"Warning: could not parse INF {path}: {exc}", file=sys.stderr)
    basename_to_infs: dict[str, list[dict]] = defaultdict(list)
    if inf_entries:
        names = {path.name.lower() for path in files}
        for entry in inf_entries:
            lower_text = entry["text"].lower()
            for name in names:
                # Require a filename token boundary; all names include punctuation
                # or alphanumerics and are regex-escaped.
                if re.search(r"(?<![a-z0-9_.-])" + re.escape(name) + r"(?![a-z0-9_.-])", lower_text):
                    basename_to_infs[name].append(entry)
    records = []
    for index, path in enumerate(files, 1):
        relative = relpath(path, root)
        extension = path.suffix.lower()
        pe = parse_pe(path)
        versions = version_info(path) if pe else {key: "" for key in (
            "FileDescription", "ProductName", "OriginalFilename", "FileVersion", "ProductVersion", "CompanyName")}
        category = category_for(relative, extension)
        record = {
            "source": source,
            "filename": path.name,
            "extension": extension or "[none]",
            "bytes": path.stat().st_size,
            "sha256": sha256_file(path),
            "architecture": pe["architecture"] if pe else "Unknown (non-PE)",
            "pe_machine": pe["machine_text"] if pe else "Not a PE/COFF image (MZ/PE test)",
            "pe_details": pe["details"] if pe else "No PE optional header parsed; see file type and hash.",
            "driver_type": driver_type_for(relative, extension, pe, category),
            "driver_category": category,
            "relative_location": relative,
            "hardware_association": "",
            "verified_description": "",
            "description_basis": "",
            "dependencies": "; ".join(pe["imports"]) if pe else "",
            "woa_equivalent": "",
            "compatibility": "",
            "re_status": (
                "Static PE headers/imports/exports/version resource only; no disassembly or runtime validation."
                if pe else "Static hash/type/path inspection only; no format-specific reverse engineering or runtime validation."
            ),
            "hardware_ids": "",
            "inf_associations": "",
            "imports": "; ".join(pe["imports"]) if pe else "",
            "exports": "; ".join(pe["exports"]) if pe else "",
            "version_original_filename": versions["OriginalFilename"],
            "version_file_description": versions["FileDescription"],
            "version_product_name": versions["ProductName"],
            "version_file_version": versions["FileVersion"],
            "version_company_name": versions["CompanyName"],
            "_pe": pe,
            "_path": path,
        }
        if versions["FileDescription"]:
            record["verified_description"] = versions["FileDescription"]
            record["description_basis"] = "Windows version resource FileDescription (verified embedded metadata; not hardware validation)."
        else:
            record["verified_description"] = "Unknown — no PE version-resource description available."
            record["description_basis"] = "No verified embedded description; filename/path statements are hypotheses only."
        if source == "ORIGINAL_FFU":
            record["hardware_association"] = filename_hardware_hypothesis(relative, category)
        records.append(record)
        if index % 250 == 0:
            print(f"  {source}: inventoried {index}/{len(files)}", file=sys.stderr)
    if source == "WOA_DOWNLOADED":
        for record in records:
            associated = inf_for_record(record, inf_entries, basename_to_infs)
            record["_infs"] = associated
            if associated:
                record["inf_associations"] = "; ".join(entry["relative"] for entry in associated)
                ids = sorted({item for entry in associated for item in entry["hardware_ids"]}, key=str.lower)
                models = sorted({item for entry in associated for item in entry["models"]}, key=str.lower)
                deps = sorted({item for entry in associated for item in entry["dependencies"]}, key=str.lower)
                record["hardware_ids"] = "; ".join(ids)
                if deps:
                    existing = [part for part in record["dependencies"].split("; ") if part]
                    record["dependencies"] = "; ".join(existing + ["INF: " + item for item in deps])
                if record["verified_description"].startswith("Unknown") and models:
                    record["verified_description"] = "; ".join(models)
                    record["description_basis"] = "Associated WOA INF model/string text (verified text; not runtime validation)."
                inf_arches = sorted({arch for entry in associated for arch in entry["architectures"]})
            else:
                inf_arches = []
            if not record["_pe"]:
                record["architecture"] = path_architecture(record["relative_location"], record["extension"], inf_arches)
            package_parts = record["relative_location"].split("/")
            package = package_parts[0]
            context = " > ".join(package_parts[:-1])
            association = f"Verified package/path context: {context}."
            if associated:
                models = sorted({item for entry in associated for item in entry["models"]}, key=str.lower)
                if models:
                    association += " INF model text: " + "; ".join(models) + "."
                if record["hardware_ids"]:
                    association += " INF hardware IDs: " + record["hardware_ids"] + "."
            else:
                association += " No direct INF filename reference found; hardware role beyond the path is unknown."
            association += " Package presence is not evidence of runtime hardware support."
            record["hardware_association"] = association
            if record["extension"] == ".inf" and associated:
                entry = associated[0]
                facts = []
                if entry["provider"]:
                    facts.append("Provider=" + entry["provider"])
                if entry["class"]:
                    facts.append("Class=" + entry["class"])
                if entry["driverver"]:
                    facts.append("DriverVer=" + entry["driverver"])
                if entry["models"]:
                    facts.append("Models=" + "; ".join(entry["models"]))
                if facts:
                    record["verified_description"] = " | ".join(facts)
                    record["description_basis"] = "Parsed INF Version/models/strings sections (verified text; not installation validation)."
        # DCC/DFC type is corroborated by their actual camera package path.
        for record in records:
            if record["extension"] in {".dcc", ".dfc"} and "hardware.camera" in record["relative_location"].lower():
                record["driver_type"] = "Camera calibration data (verified WOA package path; opaque format)"
    return records, inf_entries


def import_set(record: dict) -> set[str]:
    return {item.lower() for item in record["imports"].split("; ") if item}


def export_set(record: dict) -> set[str]:
    return {item.lower() for item in record["exports"].split("; ") if item}


def overlap_text(a: set[str], b: set[str], label: str) -> str:
    if not a or not b:
        return f"{label}: unavailable/empty"
    common = sorted(a & b)
    union = a | b
    return f"{label}: {len(common)}/{len(a)}/{len(b)} common/original/WOA, Jaccard={len(common)/len(union):.3f}"


def pair_compatibility(original: dict, woa: dict, hash_match: bool) -> str:
    oa = original["architecture"]
    wa = woa["architecture"]
    if hash_match:
        return f"Byte-identical SHA-256 match; architecture remains {oa}. Identity does not establish installation or hardware support."
    if oa == "ARM32" and wa == "ARM64":
        return "ARM64 counterpart candidate; not byte-equivalent to the ARM32 original. Static correlation only; installation and hardware operation unverified."
    if oa == "ARM32" and wa == "ARM32":
        return "ARM32 counterpart candidate only; native ARM64 compatibility is not evidenced."
    if not original["_pe"] or not woa["_pe"]:
        return "Data/package counterpart candidate; applicability depends on its associated driver and target. Runtime support unverified."
    return f"Architecture pairing {oa} -> {wa}; compatibility unknown without installation/runtime validation."


def correlate(original: list[dict], woa: list[dict]) -> tuple[list[dict], dict[str, list[dict]]]:
    by_hash: dict[str, list[dict]] = defaultdict(list)
    by_name: dict[str, list[dict]] = defaultdict(list)
    by_original_filename: dict[str, list[dict]] = defaultdict(list)
    for record in woa:
        by_hash[record["sha256"]].append(record)
        by_name[record["filename"].lower()].append(record)
        if record["version_original_filename"]:
            by_original_filename[record["version_original_filename"].lower()].append(record)
    matches_by_original: dict[str, list[dict]] = {}
    rows = []
    matched_woa = set()
    for source in original:
        candidates = {}
        for candidate in by_hash.get(source["sha256"], []):
            candidates[candidate["relative_location"]] = candidate
        for candidate in by_name.get(source["filename"].lower(), []):
            candidates[candidate["relative_location"]] = candidate
        original_names = {source["filename"].lower()}
        if source["version_original_filename"]:
            original_names.add(source["version_original_filename"].lower())
        for name in original_names:
            for candidate in by_original_filename.get(name, []):
                candidates[candidate["relative_location"]] = candidate
        source_original_name = source["version_original_filename"].lower()
        if source_original_name:
            for candidate in by_name.get(source_original_name, []):
                candidates[candidate["relative_location"]] = candidate
        matches = sorted(candidates.values(), key=lambda record: record["relative_location"].lower())
        matches_by_original[source["relative_location"]] = matches
        if not matches:
            rows.append({
                "original_relative_path": source["relative_location"],
                "original_sha256": source["sha256"],
                "original_architecture": source["architecture"],
                "match_type": "original_only_no_exact_correlation",
                "confidence": "No exact name/hash/PE-original-filename correlation",
                "woa_relative_path": "",
                "woa_sha256": "",
                "woa_architecture": "",
                "evidence": "No candidate under the conservative exact correlation rules; this does not prove that no functional replacement exists.",
                "imports_exports_comparison": "",
                "compatibility": "Unknown; no WOA counterpart established.",
                "hardware_association": source["hardware_association"],
            })
            continue
        for target in matches:
            matched_woa.add(target["relative_location"])
            hash_match = source["sha256"] == target["sha256"]
            name_match = source["filename"].lower() == target["filename"].lower()
            metadata = []
            if source["version_original_filename"] and source["version_original_filename"].lower() in {
                target["filename"].lower(), target["version_original_filename"].lower()
            }:
                metadata.append("OriginalFilename/name match")
            for field, label in (
                ("version_file_description", "FileDescription"),
                ("version_product_name", "ProductName"),
                ("version_file_version", "FileVersion"),
            ):
                if source[field] and target[field]:
                    metadata.append(f"{label} {'match' if source[field] == target[field] else 'differs'}")
            match_types = []
            if hash_match:
                match_types.append("exact_sha256")
            if name_match:
                match_types.append("exact_filename_case_insensitive")
            if metadata:
                match_types.append("pe_metadata")
            if hash_match:
                confidence = "High: byte-identical content"
            elif name_match and source["architecture"] != target["architecture"]:
                confidence = "High for same-name architecture counterpart; not binary equivalence"
            elif name_match:
                confidence = "High for filename correspondence; content differs"
            else:
                confidence = "Medium: PE OriginalFilename correlation only"
            comparison = "; ".join([
                overlap_text(import_set(source), import_set(target), "Imported modules"),
                overlap_text(export_set(source), export_set(target), "Named exports"),
            ]) if source["_pe"] and target["_pe"] else "Not applicable: at least one file is not a parsed PE"
            evidence = []
            if hash_match:
                evidence.append("SHA-256 identical")
            if name_match:
                evidence.append("filename identical ignoring case")
            evidence.extend(metadata or ["No shared PE version metadata"])
            evidence.append(f"PE machine {source['pe_machine']} -> {target['pe_machine']}")
            rows.append({
                "original_relative_path": source["relative_location"],
                "original_sha256": source["sha256"],
                "original_architecture": source["architecture"],
                "match_type": "+".join(match_types),
                "confidence": confidence,
                "woa_relative_path": target["relative_location"],
                "woa_sha256": target["sha256"],
                "woa_architecture": target["architecture"],
                "evidence": "; ".join(evidence),
                "imports_exports_comparison": comparison,
                "compatibility": pair_compatibility(source, target, hash_match),
                "hardware_association": target["hardware_association"],
            })
    for target in woa:
        if target["relative_location"] not in matched_woa:
            rows.append({
                "original_relative_path": "",
                "original_sha256": "",
                "original_architecture": "",
                "match_type": "woa_only_no_exact_correlation",
                "confidence": "No exact name/hash/PE-original-filename correlation",
                "woa_relative_path": target["relative_location"],
                "woa_sha256": target["sha256"],
                "woa_architecture": target["architecture"],
                "evidence": "WOA-only under conservative correlation rules; may be new, renamed, architecture-specific, or unrelated.",
                "imports_exports_comparison": "",
                "compatibility": target["compatibility"] or "Compatibility unknown; no original pairing established.",
                "hardware_association": target["hardware_association"],
            })
    return rows, matches_by_original


def apply_correlations(original: list[dict], woa: list[dict], matches: dict[str, list[dict]]) -> None:
    for record in original:
        candidates = matches.get(record["relative_location"], [])
        if candidates:
            equivalent_parts = []
            for candidate in candidates:
                tags = [candidate["architecture"]]
                hash_match = candidate["sha256"] == record["sha256"]
                name_match = candidate["filename"].lower() == record["filename"].lower()
                if hash_match:
                    tags.append("SHA-256 identical")
                if name_match:
                    tags.append("same filename")
                if not hash_match and not name_match:
                    tags.append("PE OriginalFilename-only candidate; medium confidence")
                equivalent_parts.append(f"{candidate['relative_location']} [{'; '.join(tags)}]")
            record["woa_equivalent"] = " | ".join(equivalent_parts)
            camera_paths = [
                candidate["relative_location"] for candidate in candidates
                if "HARDWARE.CAMERA.MMO_8994" in candidate["relative_location"]
                and (candidate["filename"].lower() == record["filename"].lower() or candidate["sha256"] == record["sha256"])
            ]
            if camera_paths and record["driver_category"] == "Camera":
                roles = sorted({"/".join(path.split("/")[2:-1]) for path in camera_paths})
                record["hardware_association"] += " Cross-source WOA path corroboration: " + "; ".join(roles) + "."
                if record["extension"] in {".dcc", ".dfc"}:
                    record["driver_type"] = "Camera calibration data (cross-source WOA path corroboration; opaque format)"
            has_arm64 = any(
                candidate["architecture"] == "ARM64"
                and (candidate["filename"].lower() == record["filename"].lower() or candidate["sha256"] == record["sha256"])
                for candidate in candidates
            )
            exact = any(candidate["sha256"] == record["sha256"] for candidate in candidates)
            if has_arm64 and record["_pe"]:
                record["compatibility"] = "Same-name/hash correlation includes an ARM64 WOA artifact; not proof of functional equivalence or hardware support. Original ARM32 binary is not native ARM64."
            elif has_arm64:
                record["compatibility"] = "Same-name/hash correlation includes an ARM64-labelled WOA artifact; data applicability and runtime support remain unverified."
            elif exact and not record["_pe"]:
                record["compatibility"] = "Byte-identical WOA data artifact found; architecture-neutral applicability is not assumed and depends on the associated INF/driver. Runtime support unverified."
            elif exact:
                record["compatibility"] = "Byte-identical WOA artifact found, but no ARM64 same-name/hash counterpart under conservative correlation. Native ARM64 support not evidenced."
            else:
                record["compatibility"] = "WOA candidate found, but no ARM64 same-name/hash counterpart under conservative correlation. Compatibility unknown."
        else:
            record["woa_equivalent"] = "No exact-name/hash/PE-original-filename match in the analyzed WOA snapshot."
            record["compatibility"] = "Unknown; no WOA counterpart established. Absence of a match is not proof of incompatibility."
    for record in woa:
        record["woa_equivalent"] = "Self (WOA source): " + record["relative_location"]
        arch = record["architecture"]
        if arch == "ARM64":
            record["compatibility"] = "ARM64 PE/package artifact; static presence only. Installation and Lumia 950 XL hardware operation are unverified."
        elif arch == "ARM32":
            record["compatibility"] = "ARM32 artifact; not a native ARM64 binary. ARM64 package siblings or runtime compatibility are not assumed."
        elif "ARM64" in arch:
            record["compatibility"] = "ARM64 path/name/INF evidence only; no PE machine confirmation. Installation and hardware operation unverified."
        else:
            record["compatibility"] = "Architecture-neutral status and target applicability not established; associated INF/driver and runtime validation required."


def write_csv(path: Path, rows: list[dict], fields: list[str]) -> None:
    with path.open("w", encoding="utf-8-sig", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields, extrasaction="ignore")
        writer.writeheader()
        for row in rows:
            writer.writerow({field: one_line(row.get(field, "")) if field not in {"bytes"} else row.get(field, "") for field in fields})


def summary_counts(records: list[dict]) -> dict:
    return {
        "files": len(records),
        "bytes": sum(record["bytes"] for record in records),
        "pe": sum(bool(record["_pe"]) for record in records),
        "architectures": Counter(record["architecture"] for record in records),
        "extensions": Counter(record["extension"] for record in records),
        "categories": Counter(record["driver_category"] for record in records),
    }


def counter_table(counter: Counter, limit: int | None = None) -> list[str]:
    lines = ["| Value | Files |", "|---|---:|"]
    items = counter.most_common(limit)
    lines.extend(f"| {md(key)} | {value} |" for key, value in items)
    return lines


def inventory_markdown(title: str, root: Path, records: list[dict], matches: dict[str, list[dict]] | None = None) -> str:
    stats = summary_counts(records)
    lines = [
        f"# {title}", "",
        "> Static inventory generated from the read-only source tree. No file was installed or executed. "
        "PE machine, imports, exports, and version resources are verified static metadata. INF text and package paths are verified as text/locations only. "
        "Filename-derived hardware roles are explicitly hypotheses. No runtime hardware support is claimed.", "",
        "## Scope and method", "",
        f"- Source root: `{root}`",
        f"- Recursive regular-file count: **{stats['files']}**; total bytes: **{stats['bytes']:,}**.",
        f"- Parseable MZ/PE images: **{stats['pe']}**. Every file, including non-SYS files, is listed below and hashed in the CSV.",
        "- SHA-256 is calculated for every file. PE parsing uses COFF/optional headers and import/export directories; version descriptions use Windows version resources.",
        "- `Unknown` means not established by this snapshot. It does not mean unsupported or nonfunctional.",
        "- Full dependencies, exports, hashes, PE details, INF associations, compatibility notes, and RE status are in the companion CSV.", "",
        "## Architecture counts", "",
        *counter_table(stats["architectures"]), "",
        "## Category counts", "",
    ]
    category_counts = stats["categories"]
    lines.extend(["| Category | Files |", "|---|---:|"])
    for category in CATEGORY_ORDER:
        if category_counts[category]:
            lines.append(f"| {category} | {category_counts[category]} |")
    lines.extend(["", "## Extension counts", "", *counter_table(stats["extensions"]), "", "## Complete recursive file inventory", "",
                  "| File | Extension | Bytes | Architecture | Driver/artifact type | Relative location | Verified description | Hardware association | Compatibility |",
                  "|---|---|---:|---|---|---|---|---|---|"])
    for record in sorted(records, key=lambda item: item["relative_location"].lower()):
        lines.append(
            f"| {md(record['filename'])} | {md(record['extension'])} | {record['bytes']} | {md(record['architecture'])} | "
            f"{md(record['driver_type'])} | {md(record['relative_location'])} | {md(record['verified_description'])} | "
            f"{md(record['hardware_association'])} | {md(record['compatibility'])} |"
        )
    if matches is not None:
        camera = [record for record in records if record["driver_category"] == "Camera"]
        lines.extend(["", "## Key original-camera correlations", "",
                      "These are static correlations, not camera enablement claims. `ARM64 same-name` means an ARM64 artifact exists under the same filename; it does not prove equivalent functionality.", "",
                      "| Original file | Original role evidence | ARM32 WOA exact-name | ARM64 WOA same-name | Byte-identical WOA copy | Assessment |",
                      "|---|---|---|---|---|---|"])
        for record in sorted(camera, key=lambda item: item["filename"].lower()):
            candidates = matches.get(record["relative_location"], [])
            arm32 = [item for item in candidates if item["architecture"] == "ARM32" and item["filename"].lower() == record["filename"].lower()]
            arm64 = [item for item in candidates if item["architecture"] == "ARM64" and item["filename"].lower() == record["filename"].lower()]
            exact = [item for item in candidates if item["sha256"] == record["sha256"]]
            lines.append(
                f"| {md(record['relative_location'])} | {md(record['hardware_association'])} | {len(arm32)} | {len(arm64)} | {len(exact)} | {md(record['compatibility'])} |"
            )
    lines.append("")
    return "\n".join(lines)


def categories_markdown(original: list[dict], woa: list[dict]) -> str:
    lines = [
        "# Driver categories and evidence rules", "",
        "This taxonomy is an inventory aid, not a support claim. Categories are assigned from verified WOA package paths where available and otherwise from conservative filename rules. "
        "The original extraction contains no INF files, so original hardware bindings remain hypotheses unless corroborated by a WOA exact-name/hash correlation.", "",
        "## Evidence vocabulary", "",
        "- **Verified PE fact:** COFF machine, PE32/PE32+, subsystem, imported modules, named exports, version resource, or embedded-signature-directory presence.",
        "- **Verified INF fact:** literal parsed INF model, hardware ID, service dependency, catalog, or architecture decoration. It is not proof that installation succeeds.",
        "- **Verified path fact:** a file's actual location in a named WOA package. It does not establish runtime support.",
        "- **Hypothesis:** hardware meaning inferred from a filename or extension without an original INF.",
        "- **Unknown:** no adequate evidence in these two trees. No negative support conclusion is drawn.", "",
        "## Category totals", "",
        "| Category | Original FFU | WOA downloaded | Original PE | WOA PE | Interpretation |",
        "|---|---:|---:|---:|---:|---|",
    ]
    interpretations = {
        "Camera": "Core/sensor/ISP/JPEG/flash/thermal/authentication/calibration artifacts; no camera functionality claim.",
        "Sensors": "Non-camera sensor and sensor-framework artifacts; camera sensors remain under Camera.",
        "Input/HID/Touch": "HID, keyboard, mouse, buttons, and touch artifacts.",
        "Display/Graphics": "Display, graphics, monitor, color, and related artifacts.",
        "Audio": "Audio drivers and audio resources.",
        "Wi-Fi": "WLAN/Wi-Fi drivers and firmware-like artifacts.",
        "Bluetooth": "Bluetooth bus/protocol/audio artifacts.",
        "Cellular/Modem": "RIL, modem, IPC, RMNET, and cellular artifacts.",
        "NFC": "NFC controller/CX artifacts.",
        "USB": "USB host/function/controller/type-C artifacts.",
        "Storage": "Disk, SD, storage, volume, and related artifacts.",
        "Power/Battery/PMIC": "ACPI, battery, power, PMIC, and SPMI artifacts.",
        "Security/Trusted Execution": "Security, cryptography, trusted-runtime, and authentication artifacts other than camera authentication.",
        "SoC/Bus/Platform": "Qualcomm SoC, GPIO/I2C/SPI, memory, and platform artifacts.",
        "Network": "General networking artifacts not specifically Wi-Fi/cellular.",
        "Filesystem": "Filesystem and filter artifacts.",
        "System/Kernel": "General Windows/system binaries without a more specific classification.",
        "UEFI/Firmware": "UEFI volumes/modules and firmware/data blobs.",
        "Deployment/Package": "INF/catalog/package/deployment artifacts not already assigned to a hardware category.",
        "Documentation/Metadata": "Text, JSON, XML, maps, and debug/build metadata.",
        "Media/Resources": "Media and application resources not already assigned to a hardware category.",
        "Other/Unknown": "Insufficient evidence for a more specific category.",
    }
    for category in CATEGORY_ORDER:
        o = [record for record in original if record["driver_category"] == category]
        w = [record for record in woa if record["driver_category"] == category]
        if not o and not w:
            continue
        lines.append(f"| {category} | {len(o)} | {len(w)} | {sum(bool(r['_pe']) for r in o)} | {sum(bool(r['_pe']) for r in w)} | {interpretations[category]} |")
    lines.extend(["", "## Category file index", "",
                  "Every file is indexed by category below. Full metadata remains in the CSV inventories.", ""])
    for category in CATEGORY_ORDER:
        for label, records in (("Original FFU", original), ("WOA downloaded", woa)):
            selected = sorted((record for record in records if record["driver_category"] == category), key=lambda r: r["relative_location"].lower())
            if not selected:
                continue
            lines.extend([f"### {category} — {label} ({len(selected)})", "", "| File | Architecture | Type | Relative location |", "|---|---|---|---|"])
            for record in selected:
                lines.append(f"| {md(record['filename'])} | {md(record['architecture'])} | {md(record['driver_type'])} | {md(record['relative_location'])} |")
            lines.append("")
    return "\n".join(lines)


HARDWARE_ROWS = [
    ("Camera core", r"qccamcore8994"),
    ("Camera rear/primary sensor", r"qccamrearsensor_primary"),
    ("Camera front/secondary sensor", r"qccamfrontsensor_secondary"),
    ("Camera tertiary sensor / WOA Iris path", r"qccamsensor_tertiary"),
    ("Camera rear flash", r"qccamflash8994"),
    ("Camera tertiary flash", r"qccamflashtertiary8994"),
    ("Camera ISP", r"qccamisp8994"),
    ("Camera JPEG encoder", r"qccamjpege8994|qcwicencoder"),
    ("Camera platform", r"qccamplatform8994"),
    ("Camera AVS/video stream", r"qccamavs8994|qccamavs\.wp"),
    ("Camera thermal/ESP", r"icaros_cam_esp"),
    ("Camera authentication", r"cameraauthentication|cameraauth"),
    ("Camera calibration", r"\.(?:dcc|dfc)$|camcalibration"),
    ("Non-camera sensors", r"sensors|sensor1|alsprx|fusionv2|pedometer|hall_"),
    ("Touch", r"synaptics|tchhid|touch_power|synafw"),
    ("Display/graphics", r"display|graphics|dxg|basicrender|gpu|miradisp|oempanel"),
    ("Audio", r"audio|qcaud|portcls|slimbus"),
    ("Wi-Fi", r"wlan|wifi|nwifi|vwifi"),
    ("Bluetooth", r"bth|bluetooth|rfcomm|qcbtuart"),
    ("Cellular/modem", r"cellular|msril|rmnet|qcmbb|qmux|ipcrouter|remoteat|remotefs"),
    ("USB", r"usb|ucm|ucx|ufn|urs|typec"),
    ("NFC", r"nfc"),
    ("Battery/power/PMIC", r"batt|pmic|spmi|fxppm|acpi"),
    ("Storage/SD/UFS", r"storage|sdbus|sdport|sdstor|storufs|usbstor|disk\.sys"),
    ("Security/trusted runtime", r"trustedrt|tpm|sec_mgr|secmgr|mmo_sec|qcscm"),
    ("UEFI/firmware", r"uefi|\.ffs$|\.fv$|\.fd$|\.pe32$|\.te$"),
]


def hardware_matrix_markdown(original: list[dict], woa: list[dict], matches: dict[str, list[dict]]) -> str:
    lines = [
        "# Hardware-to-driver support evidence matrix", "",
        "> **No runtime support claim is made.** `ARM64 artifact` means a matching file exists in the downloaded WOA tree, not that it installs or operates on a Lumia 950 XL. "
        "`Not evidenced` means this static snapshot did not establish the item. Original FFU hardware roles are filename hypotheses unless WOA path/INF corroboration is stated.", "",
        "| Hardware/component | Original FFU evidence | WOA ARM32 | WOA ARM64 | INF / hardware-ID evidence | Exact-hash links | Static assessment |",
        "|---|---|---:|---:|---|---:|---|",
    ]
    for label, pattern in HARDWARE_ROWS:
        regex = re.compile(pattern, re.I)
        o = [record for record in original if regex.search(record["relative_location"])]
        w = [record for record in woa if regex.search(record["relative_location"])]
        arm32 = [record for record in w if record["architecture"] == "ARM32"]
        arm64 = [record for record in w if record["architecture"] == "ARM64"]
        infs = [record for record in w if record["extension"] == ".inf"]
        ids = sorted({item for record in infs for item in record["hardware_ids"].split("; ") if item})
        exact_links = 0
        arm64_name_links = 0
        for record in o:
            for candidate in matches.get(record["relative_location"], []):
                if candidate["sha256"] == record["sha256"]:
                    exact_links += 1
                if candidate["architecture"] == "ARM64" and candidate["filename"].lower() == record["filename"].lower():
                    arm64_name_links += 1
        original_text = ", ".join(f"{r['relative_location']} ({r['architecture']})" for r in o[:8])
        if len(o) > 8:
            original_text += f", … {len(o) - 8} more"
        inf_text = f"{len(infs)} matching-path INF(s)"
        if ids:
            inf_text += "; IDs: " + "; ".join(ids[:8]) + ("; …" if len(ids) > 8 else "")
        elif infs:
            inf_text += "; no model hardware IDs parsed from matching-path rows"
        else:
            inf_text += "; no matching-path INF row"
        if arm64:
            assessment = f"ARM64 artifact(s) present; {arm64_name_links} original-to-ARM64 same-name link(s). Runtime/install support unknown."
        elif w and not arm32 and all(not record["_pe"] for record in w):
            assessment = "Only non-PE data/INF artifacts matched this row; no architecture inference is made. Applicability depends on associated drivers and remains unverified."
        elif w:
            assessment = "WOA artifacts present but no ARM64 artifact matched these rows; native ARM64 support not evidenced."
        elif o:
            assessment = "Original-only under this row's naming rule; WOA replacement/support unknown."
        else:
            assessment = "Not evidenced in the analyzed trees by this naming rule."
        lines.append(f"| {label} | {md(original_text or 'None matched')} | {len(arm32)} | {len(arm64)} | {md(inf_text)} | {exact_links} | {md(assessment)} |")
    lines.extend(["", "## Camera INF hardware IDs and target decorations", "",
                  "The following facts come directly from camera-package INFs. They are installation metadata, not test results.", "",
                  "| INF | Architectures decorated | Models | Hardware IDs | Catalogs |", "|---|---|---|---|---|"])
    camera_infs = [record for record in woa if record["extension"] == ".inf" and record["relative_location"].lower().startswith("hardware.camera.mmo_8994/")]
    for record in sorted(camera_infs, key=lambda r: r["relative_location"].lower()):
        entry = record["_infs"][0] if record.get("_infs") else {}
        lines.append(
            f"| {md(record['relative_location'])} | {md(', '.join(entry.get('architectures', [])) or 'None parsed')} | "
            f"{md('; '.join(entry.get('models', [])) or 'None parsed')} | {md('; '.join(entry.get('hardware_ids', [])) or 'None parsed')} | "
            f"{md('; '.join(entry.get('catalogs', [])) or 'None parsed')} |"
        )
    lines.extend(["", "## Interpretation limits", "",
                  "- ARM32 and ARM64 files with the same name are treated as counterparts, not as byte-equivalent or functionally equivalent binaries.",
                  "- Import/export overlap is reported in `DRIVER_CORRELATION_MATRIX.csv` as supporting evidence only; common Windows imports are not unique hardware evidence.",
                  "- Catalog files were inventoried and hashed, but Authenticode/catalog trust chains were not validated.",
                  "- Calibration DCC/DFC contents were not decoded. Their camera role is corroborated by the WOA `Drivers/Camera/Sensors/Calibration` path and exact correlations where present.",
                  "- Independent Stage 1 camera source exists under `drivers/camera/`; it is not a functional camera implementation.", ""])
    return "\n".join(lines)


def unidentified_markdown(original: list[dict], woa: list[dict]) -> str:
    selected = []
    for record in original + woa:
        unknown_description = record["verified_description"].startswith("Unknown")
        driver_relevant = record["extension"] in DRIVER_EXTENSIONS or bool(record["_pe"])
        if driver_relevant and unknown_description:
            selected.append(record)
    lines = [
        "# Unidentified or weakly described driver-relevant files", "",
        f"This report lists **{len(selected)}** PE/firmware/configuration/driver-relevant files for which no PE `FileDescription` or associated INF model description was found. "
        "It does not list every file with uncertain hardware support. Media, documentation, and generic package resources are excluded unless they are parseable PE images.", "",
        "A file can have a useful filename hypothesis and still appear here because its embedded description is unverified. Conversely, a version-resource description does not prove a hardware binding. "
        "The original FFU extraction has no INFs, so many original associations necessarily remain hypotheses.", "",
        "| Source | Relative location | Extension | Bytes | Architecture | Current best evidence | Dependencies | RE status |",
        "|---|---|---|---:|---|---|---|---|",
    ]
    for record in sorted(selected, key=lambda r: (r["source"], r["relative_location"].lower())):
        lines.append(
            f"| {record['source']} | {md(record['relative_location'])} | {md(record['extension'])} | {record['bytes']} | {md(record['architecture'])} | "
            f"{md(record['hardware_association'])} | {md(record['dependencies'] or 'None parsed/not applicable')} | {md(record['re_status'])} |"
        )
    lines.extend(["", "## Recommended evidence to resolve unknowns", "",
                  "1. Obtain original FFU INF/catalog/package manifests and map service names to ACPI/device nodes.",
                  "2. Validate catalog/Authenticode signatures and compare signed catalog membership; this was not done here.",
                  "3. For opaque firmware/calibration blobs, identify container magic and version headers before assigning a sensor or hardware role.",
                  "4. Use installation logs and device-stack observations on a sacrificial test setup before changing any support status from unknown.",
                  "5. Treat same-name ARM64 files as candidates requiring dependency and interface review, not automatic replacements.", ""])
    return "\n".join(lines)


def correlation_markdown_summary(rows: list[dict]) -> str:
    counts = Counter()
    for row in rows:
        if "exact_sha256" in row["match_type"]:
            counts["relationships_with_exact_hash"] += 1
        if "exact_filename_case_insensitive" in row["match_type"]:
            counts["relationships_with_exact_name"] += 1
        if row["match_type"] == "original_only_no_exact_correlation":
            counts["original_only_files"] += 1
        if row["match_type"] == "woa_only_no_exact_correlation":
            counts["woa_only_files"] += 1
    return counts


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--original", type=Path, default=Path(r"C:\Users\USER\Desktop\woa\MainOS-drivers"))
    parser.add_argument("--woa", type=Path, default=Path(r"C:\Users\USER\Desktop\Lumia\WOA.Deployer\Downloaded"))
    parser.add_argument("--output", type=Path, default=Path(r"C:\Users\USER\Desktop\Lumia950XL-Kimi-Development\inventory"))
    args = parser.parse_args()
    original_root = args.original.resolve()
    woa_root = args.woa.resolve()
    output = args.output.resolve()
    if not original_root.is_dir() or not woa_root.is_dir():
        parser.error("Both source roots must exist and be directories.")
    if output in {original_root, woa_root} or original_root in output.parents or woa_root in output.parents:
        parser.error("Output must not be inside either read-only source tree.")
    output.mkdir(parents=True, exist_ok=True)

    print("Inventorying original FFU extraction…", file=sys.stderr)
    original, _ = inventory(original_root, "ORIGINAL_FFU")
    print("Inventorying WOA downloaded tree…", file=sys.stderr)
    woa, inf_entries = inventory(woa_root, "WOA_DOWNLOADED")
    print("Correlating exact hashes, names, PE metadata, imports, and exports…", file=sys.stderr)
    correlation_rows, matches = correlate(original, woa)
    apply_correlations(original, woa, matches)

    write_csv(output / "ORIGINAL_FFU_DRIVERS.csv", original, FIELDS)
    write_csv(output / "WOA_DOWNLOADED_DRIVERS.csv", woa, FIELDS)
    correlation_fields = [
        "original_relative_path", "original_sha256", "original_architecture",
        "match_type", "confidence", "woa_relative_path", "woa_sha256",
        "woa_architecture", "evidence", "imports_exports_comparison",
        "compatibility", "hardware_association",
    ]
    write_csv(output / "DRIVER_CORRELATION_MATRIX.csv", correlation_rows, correlation_fields)
    (output / "ORIGINAL_FFU_DRIVERS.md").write_text(inventory_markdown("Original FFU / MainOS driver inventory", original_root, original, matches), encoding="utf-8")
    (output / "WOA_DOWNLOADED_DRIVERS.md").write_text(inventory_markdown("WOA Deployer downloaded driver inventory", woa_root, woa), encoding="utf-8")
    (output / "DRIVER_CATEGORIES.md").write_text(categories_markdown(original, woa), encoding="utf-8")
    (output / "HARDWARE_DRIVER_SUPPORT_MATRIX.md").write_text(hardware_matrix_markdown(original, woa, matches), encoding="utf-8")
    (output / "UNIDENTIFIED_DRIVERS.md").write_text(unidentified_markdown(original, woa), encoding="utf-8")

    stats = correlation_markdown_summary(correlation_rows)
    original_camera = [record for record in original if record["driver_category"] == "Camera"]
    camera_binary = [record for record in original_camera if record["_pe"]]
    camera_arm64 = [record for record in original_camera if any(
        candidate["architecture"] == "ARM64" and candidate["filename"].lower() == record["filename"].lower()
        for candidate in matches.get(record["relative_location"], [])
    )]
    camera_exact = [record for record in original_camera if any(
        candidate["sha256"] == record["sha256"] for candidate in matches.get(record["relative_location"], [])
    )]
    summary = {
        "original_files": len(original),
        "original_bytes": sum(record["bytes"] for record in original),
        "original_pe": sum(bool(record["_pe"]) for record in original),
        "woa_files": len(woa),
        "woa_bytes": sum(record["bytes"] for record in woa),
        "woa_pe": sum(bool(record["_pe"]) for record in woa),
        "woa_infs_parsed": len(inf_entries),
        "correlation_rows": len(correlation_rows),
        **stats,
        "original_camera_files": len(original_camera),
        "original_camera_pe": len(camera_binary),
        "original_camera_with_exact_hash_match": len(camera_exact),
        "original_camera_with_arm64_same_name": len(camera_arm64),
        "unidentified_driver_relevant": sum(
            (record["extension"] in DRIVER_EXTENSIONS or bool(record["_pe"])) and record["verified_description"].startswith("Unknown")
            for record in original + woa
        ),
    }
    print(json.dumps(summary, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
