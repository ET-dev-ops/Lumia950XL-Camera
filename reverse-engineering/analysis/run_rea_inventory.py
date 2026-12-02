#!/usr/bin/env python3
"""Generate REA PE import/export Evidence for every camera SYS/DLL.

REA and Ghidra are used from their existing installations. No setup, package
acquisition, target execution, or reference-tree writes are performed.
"""
from __future__ import annotations

import json
import os
from pathlib import Path
import subprocess

PROJECT = Path(r"C:\Users\USER\Desktop\Lumia950XL-Kimi-Development")
PACKAGE = Path(r"C:\Users\USER\Desktop\Lumia\WOA.Deployer\Downloaded\HARDWARE.CAMERA.MMO_8994\Drivers\Camera")
OUT = PROJECT / "reverse-engineering" / "rea"
REA = Path(r"C:\Users\USER\rea\scripts\rea.mjs")
ENV = os.environ.copy()
ENV.update({
    "GHIDRA_INSTALL_DIR": r"C:\Users\USER\rea-engines\ghidra_12.1.4_PUBLIC",
    "JAVA_HOME": r"C:\Users\USER\rea-engines\jdk21.0.13_0",
    "REA_ANALYSIS_PROVIDER": "ghidra",
})


def run(command: list[str], output: Path) -> dict:
    proc = subprocess.run(command, env=ENV, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=120)
    output.write_text(proc.stdout, encoding="utf-8")
    if proc.stderr:
        output.with_suffix(output.suffix + ".stderr.txt").write_text(proc.stderr, encoding="utf-8")
    return {"command": command, "output": str(output.relative_to(PROJECT)), "exit_code": proc.returncode, "stdout_bytes": len(proc.stdout.encode("utf-8")), "stderr": proc.stderr[-2000:]}


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    results = [run(["node", str(REA), "doctor", "--format", "json"], OUT / "doctor.json")]
    for path in sorted(PACKAGE.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in (".sys", ".dll"):
            continue
        stem = str(path.relative_to(PACKAGE)).replace("\\", "__")
        for command, suffix in (("inspect-pe-imports", "imports"), ("inspect-native-exports", "exports")):
            output = OUT / f"{stem}.{suffix}.json"
            if output.exists() and output.stat().st_size > 0:
                try:
                    json.loads(output.read_text(encoding="utf-8"))
                    results.append({"command": ["node", str(REA), command, str(path), "--format", "json"], "output": str(output.relative_to(PROJECT)), "exit_code": 0, "reused": True})
                    print(f"REUSED {stem} {suffix}", flush=True)
                    continue
                except (ValueError, UnicodeError):
                    pass
            results.append(run(["node", str(REA), command, str(path), "--format", "json"], output))
            print(f"{proc_status(results[-1])} {stem} {suffix}", flush=True)
    (OUT / "inventory_run.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
    failures = [r for r in results if r["exit_code"] != 0 and not r["output"].endswith("doctor.json")]
    print(f"Completed {len(results)} REA commands; non-doctor failures: {len(failures)}")
    if failures:
        raise SystemExit(1)


def proc_status(result: dict) -> str:
    return "OK" if result["exit_code"] == 0 else f"FAIL({result['exit_code']})"


if __name__ == "__main__":
    main()
