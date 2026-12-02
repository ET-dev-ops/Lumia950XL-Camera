#!/usr/bin/env python3
"""Make uniquely named, hash-verified analysis copies for the independent project."""
from pathlib import Path
import hashlib
import json
import shutil

PROJECT = Path(r"C:\Users\USER\Desktop\Lumia950XL-Kimi-Development")
PACKAGE = Path(r"C:\Users\USER\Desktop\Lumia\WOA.Deployer\Downloaded\HARDWARE.CAMERA.MMO_8994\Drivers\Camera")
OUT = PROJECT / "reverse-engineering" / "analysis" / "ghidra-input"


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    manifest = []
    for source in sorted(PACKAGE.rglob("*")):
        if not source.is_file() or source.suffix.lower() not in (".sys", ".dll"):
            continue
        rel = source.relative_to(PACKAGE)
        # CRTs are inventory-only; all camera-specific SYS/DLLs are imported.
        if source.name.lower() in ("luvcr120.dll", "lavcr120.dll"):
            continue
        parts = list(rel.parts)
        arch = "arm64" if "arm64" in (p.lower() for p in parts) else "arm"
        destination = OUT / f"{source.stem}.{arch}{source.suffix}"
        if destination.exists() and digest(destination) != digest(source):
            raise RuntimeError(f"Refusing to replace different input: {destination}")
        if not destination.exists():
            shutil.copyfile(source, destination)
        manifest.append({"source": str(source), "input": str(destination), "sha256": digest(source), "copy_sha256": digest(destination)})
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    print(f"Prepared {len(manifest)} unique camera analysis inputs")


if __name__ == "__main__":
    main()
