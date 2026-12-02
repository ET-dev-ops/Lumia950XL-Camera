#!/usr/bin/env python3
"""Inventory external components directly implicated by camera binaries/firmware."""
from pathlib import Path
import importlib.util
import json

PROJECT = Path(r"C:\Users\USER\Desktop\Lumia950XL-Kimi-Development")
MAINOS = Path(r"C:\Users\USER\Desktop\woa\MainOS-drivers")
WOA = Path(r"C:\Users\USER\Desktop\Lumia\WOA.Deployer\Downloaded")
spec = importlib.util.spec_from_file_location("camera_inventory", PROJECT / "reverse-engineering/analysis/camera_inventory.py")
ci = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ci)

# name, evidence, selected paths. Paths are explicit to avoid treating unrelated
# same-named components as camera implementations.
ITEMS = [
    ("ks.sys", "Direct AVS/JPEG import; AVStream filter/pin/profile APIs", ["MainOS:ks.sys"]),
    ("WdfLdr.sys", "Direct KMDF camera-component loader import", ["MainOS:WdfLdr.sys"]),
    ("WUDFRd.sys / WUDFPf.sys", "UMDF camera-authentication hosting", ["MainOS:WUDFRd.sys", "MainOS:WUDFPf.sys"]),
    ("qcsmmu8994.sys", "SMMU/VCM strings and MMU1/MMU2 firmware dependencies", ["MainOS:qcsmmu8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SMMU/arm/qcsmmu8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SMMU/arm64/qcsmmu8994.sys"]),
    ("qcdxkm8994.sys / dxgkrnl.sys / dxgmms*.sys", "AVS graphics-allocation strings and AVS0 graphics-child firmware path", ["MainOS:qcdxkm8994.sys", "MainOS:dxgkrnl.sys", "MainOS:dxgmms1.sys", "MainOS:dxgmms2.sys", "WOA:PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/qcdxkm8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/qcdxkm8994.sys"]),
    ("qci2c8994.sys", "Platform CCI/I2C dependency; QCOM240E INF correlation", ["MainOS:qci2c8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/I2C/arm/qci2c8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/I2C/arm64/qci2c8994.sys"]),
    ("qcgpio.sys", "CAMP GIO0 resources; QCOM2405 INF correlation", ["MainOS:qcgpio.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/GPIO/arm/qcgpio.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/GPIO/arm64/qcgpio.sys"]),
    ("qcpmic8994.sys / qcpmicgpio8994.sys / qcpmicapps8994.sys / qcpmic3p8994.sys", "Flash PMIC/SPMI strings and CAMP/FLHT PMIC resources", ["MainOS:qcpmic8994.sys", "MainOS:qcpmicgpio8994.sys", "MainOS:qcpmicapps8994.sys", "MainOS:qcpmic3p8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm64/qcpmic8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm64/qcpmicgpio8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm64/qcpmicapps8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm64/qcpmic3p8994.sys"]),
    ("qcspmi8994.sys", "Flash SPMI strings and PMIC firmware dependency", ["MainOS:qcspmi8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPMI/arm/qcspmi8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPMI/arm64/qcspmi8994.sys"]),
    ("QCpep8994.sys", "PoFx calls and pervasive camera PEP0 dependencies", ["MainOS:QCpep8994.sys", "WOA:PLATFORM.SOC_QC899X.8994_MINIMAL/Drivers/SOC/PowerManagement/arm/QCpep8994.sys", "WOA:PLATFORM.SOC_QC899X.8994_MINIMAL/Drivers/SOC/PowerManagement/arm64/QCpep8994.sys"]),
    ("qcabd8994.sys", "Camera _PS0/_PS3 references to ABD_; QCOM2431 INF correlation", ["MainOS:qcabd8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/arm/qcabd8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/arm64/qcabd8994.sys"]),
    ("qcipcrouter8994.sys / qcadsprpc8994.sys", "Platform gyro IPC/QMUX/ADSP sensor1 diagnostics", ["MainOS:qcipcrouter8994.sys", "MainOS:qcadsprpc8994.sys", "WOA:PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm/qcipcrouter8994.sys", "WOA:PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm64/qcipcrouter8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/RPC/arm/qcadsprpc8994.sys", "WOA:PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/RPC/arm64/qcadsprpc8994.sys"]),
    ("qcSensors8994.dll / qcSensor1UM8994.dll / SscAlgorithmBridge8994.dll / SensorsCx.dll", "Potential gyro/ADSP user-mode sensor dependencies; exact runtime route unresolved", ["MainOS:umdf/qcSensors8994.dll", "MainOS:umdf/SscAlgorithmBridge8994.dll", "MainOS:umdf/SensorsCx.dll", "WOA:OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/qcSensor1UM8994.dll", "WOA:OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/qcSensors8994.dll", "WOA:OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/SscAlgorithmBridge8994.dll", "WOA:OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/qcSensor1UM8994.dll", "WOA:OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/qcSensors8994.dll", "WOA:OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/SscAlgorithmBridge8994.dll"]),
    ("WppRecorderUM.dll", "Direct ARM64 null CameraAuthentication import; supplied only in the separate USB package in these references", ["WOA:HARDWARE.USB.MMO_USBC/Controller/arm/WppRecorderUM.dll", "WOA:HARDWARE.USB.MMO_USBC/Controller/arm64/WppRecorderUM.dll"]),
    ("Icaros.dll", "Direct original ARM32 CameraAuthentication import; not found in either reference root", []),
    ("MFPlat.DLL", "Direct original ARM32 CameraAuthentication import; not found in either reference root (expected OS-side dependency, not proven present on target)", []),
    ("MSVCR120.dll", "MainOS CameraAuthentication imports this name; not found under that name in the reference roots", []),
]


def resolve(specifier: str) -> Path:
    owner, rel = specifier.split(":", 1)
    return (MAINOS if owner == "MainOS" else WOA) / rel


def main() -> None:
    records = []
    for name, evidence, paths in ITEMS:
        images = []
        for specifier in paths:
            path = resolve(specifier)
            if not path.exists():
                images.append({"reference": specifier, "missing": True})
                continue
            pe = ci.parse_pe(path)
            images.append({"reference": specifier, "size": path.stat().st_size, "sha256": pe["sha256"], "architecture": pe.get("architecture"), "entry_point_rva": pe.get("entry_point_rva_hex"), "imported_dlls": [i["dll"] for i in pe.get("imports", [])], "export_count": len(pe.get("exports", [])), "pdb_path": pe.get("pdb_path")})
        records.append({"component": name, "evidence": evidence, "images": images, "found": bool(images)})
    out = PROJECT / "reverse-engineering/reports"
    (out / "camera_external_dependencies.json").write_text(json.dumps(records, indent=2), encoding="utf-8")
    lines = ["# Camera external dependencies", "", "These are supporting dependencies, not additional camera implementations. Direct imports, diagnostic strings, INF correlations, and firmware dependencies are distinguished in the evidence column. Presence here does not prove runtime use or Windows 11 compatibility.", "", "| Component | Evidence | Inventoried images |", "|---|---|---|"]
    for r in records:
        if not r["images"]:
            images = "**Not found in supplied reference roots**"
        else:
            images = "<br>".join(f"`{i['reference']}` — {i.get('architecture', 'missing')}, {i.get('size', 0)} bytes, SHA-256 `{i.get('sha256', 'n/a')}`" for i in r["images"])
        lines.append(f"| {r['component']} | {r['evidence']} | {images} |")
    lines += ["", "## Blockers", "", "- `Icaros.dll`, `MFPlat.DLL`, and `MSVCR120.dll` are unresolved original authentication dependencies; no replacement should be inferred from the null ARM64 authentication image.", "- The target must supply compatible KS/KMDF/UMDF, SMMU, graphics, PEP, PMIC/SPMI, GPIO, ACPI, IPC/ADSP, and sensor components. Their presence in the reference package is not proof of load success.", "- Dynamic dependency routes marked unresolved require on-device interface/log evidence or further caller analysis; they are not promoted to hard requirements solely from strings.", ""]
    (out / "CAMERA_EXTERNAL_DEPENDENCIES.md").write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {len(records)} external dependency groups")


if __name__ == "__main__":
    main()
