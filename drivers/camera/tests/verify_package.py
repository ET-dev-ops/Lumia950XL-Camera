"""Static Stage 1 package checks; these are not hardware tests."""
import hashlib
import json
import struct
import sys
from pathlib import Path


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest().upper()


def main(package_arg):
    package = Path(package_arg).resolve()
    required = [
        "Lumia950XLCamera.sys",
        "Lumia950XLCamera.pdb",
        "Lumia950XLCamera.inf",
        "Lumia950XLCamera.cat",
        "manifest.json",
        "README.md",
        "TESTING.md",
    ]
    for name in required:
        assert (package / name).is_file(), f"Missing {name}"

    manifest = json.loads((package / "manifest.json").read_text(encoding="utf-8-sig"))
    for entry in manifest:
        path = package / entry["Name"]
        assert path.stat().st_size == entry["Bytes"], f"Size mismatch: {path.name}"
        assert sha256(path) == entry["SHA256"].upper(), f"Hash mismatch: {path.name}"

    data = (package / "Lumia950XLCamera.sys").read_bytes()
    pe_offset = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[pe_offset:pe_offset + 4] == b"PE\0\0"
    machine = struct.unpack_from("<H", data, pe_offset + 4)[0]
    optional_size = struct.unpack_from("<H", data, pe_offset + 20)[0]
    optional = pe_offset + 24
    subsystem = struct.unpack_from("<H", data, optional + 68)[0]
    certificate_rva, certificate_size = struct.unpack_from("<II", data, optional + 112 + 4 * 8)
    assert machine == 0xAA64, f"Unexpected machine 0x{machine:04X}"
    assert subsystem == 1, f"Unexpected subsystem {subsystem}"
    assert optional_size >= 112 + 5 * 8
    signed = (package / "Lumia950XLCamera-Test.cer").is_file()
    if signed:
        assert certificate_rva and certificate_size, "SYS embedded signature is absent"
    else:
        assert not certificate_rva and not certificate_size, "Unsigned package unexpectedly has a SYS signature"

    inf = (package / "Lumia950XLCamera.inf").read_text(encoding="utf-8-sig").lower()
    assert "root\\lumia950xlcamera" in inf
    for physical_id in ("qcom2432", "qcom2434", "qcom2436", "qcom2439", "qcom_avstream_8994"):
        assert physical_id not in inf, f"Stage 1 INF unexpectedly binds physical ID {physical_id}"

    print(f"PASS: {package}")
    signature_text = "embedded signature" if signed else "unsigned test package"
    print(f"Verified hashes, ARM64 AA64/Native PE, {signature_text}, and root-only Stage 1 INF.")
    print("No driver loading or camera hardware functionality was tested.")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: verify_package.py PACKAGE_DIRECTORY")
    main(sys.argv[1])
