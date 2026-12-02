"""Summarize existing REA import evidence without rereading reference binaries."""
import json
from pathlib import Path

root = Path(__file__).resolve().parents[1] / "rea"
names = [
    "VideoStream__arm64__qccamavs8994.sys.imports.json",
    "Platform__arm64__qccamplatform8994.sys.imports.json",
    "ISP__arm64__qccamisp8994.sys.imports.json",
    "Core__arm64__qccamcore8994.sys.imports.json",
    "Sensors__Rear__arm__qccamrearsensor_primarySMIApp8994.sys.imports.json",
]
for name in names:
    evidence = json.loads((root / name).read_text(encoding="utf-8-sig"))
    result = evidence["normalized_result"]
    print(f"\n### {name} — {result['coverage']['imports']} imported functions")
    for module in result["imports"]:
        functions = [
            function.get("name") or f"ordinal:{function.get('ordinal')}"
            for function in module["functions"]
        ]
        print(f"{module['name']} ({len(functions)}): " + "; ".join(functions))
