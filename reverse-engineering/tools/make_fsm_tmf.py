"""Write a TMF so tracefmt can decode FrameServerMonitor.dll (10.0.22000.1) WPP messages.

There is no Microsoft TMF/PDB. Message numbers and argument types come from the decompiled
call sites (Ghidra, see reverse-engineering/reports/FRAME_DELIVERY_AND_CAMERA_APP.md section 3).
Each trace helper calls TraceMessage with (this pointer, ...) as listed below.
Usage: python make_fsm_tmf.py <out.tmf>
"""
import sys

MSG_GUID = "acebea0b-795a-35fa-89d8-6c1991b37add"

# helper signature -> list of (name, tmf item type, printf spec)
SIGS = {
    "p_hr": [("this", "ItemPtr", "p"), ("hr", "ItemLong", "08x")],                        # FUN_1800049c8
    "p": [("this", "ItemPtr", "p")],                                                       # FUN_180005a10
    "p_hr_ws": [("this", "ItemPtr", "p"), ("hr", "ItemLong", "08x"), ("s", "ItemWString", "s")],  # FUN_180004a20
    "p_ws": [("this", "ItemPtr", "p"), ("s", "ItemWString", "s")],                         # FUN_180005ab8
    "p_s": [("this", "ItemPtr", "p"), ("s", "ItemString", "s")],                           # FUN_18000c1e8
    "p_s_ws": [("this", "ItemPtr", "p"), ("s", "ItemString", "s"), ("w", "ItemWString", "s")],    # FUN_18000c268
    "p_hr_s": [("this", "ItemPtr", "p"), ("hr", "ItemLong", "08x"), ("s", "ItemString", "s")],    # FUN_18000c0b0
}

# message number -> (signature, meaning taken from the call site)
MSGS = {
    0x11: ("p", "service start: begin"),
    0x12: ("p_hr", "service start: earlier failure"),
    0x13: ("p_hr", "service start: already started"),
    0x14: ("p_hr", "MFCreateSensorGroupIdManager failed"),
    0x15: ("p_hr", "CM_Register_Notification SENSOR_CAMERA failed"),
    0x16: ("p_hr", "CM_Register_Notification VIDEO_CAMERA failed"),
    0x17: ("p_hr", "CM_Register_Notification third class failed"),
    0x18: ("p_hr", "MFInitializeSensorGroupStore failed"),
    0x19: ("p_hr", "FUN_18000e4b8 failed"),
    0x1A: ("p_hr", "IdManager check failed"),
    0x1B: ("p_hr", "full rescan failed"),
    0x1C: ("p_hr", "sensor-group interface list failed"),
    0x1D: ("p_hr_s", "network camera rescan result"),
    0x1E: ("p_hr", "service start: failed"),
    0x1F: ("p_hr", "service start: done"),
    0x55: ("p", "incremental update: begin"),
    0x56: ("p_hr", "incremental: IdManager failed"),
    0x57: ("p_hr", "incremental: store get 1 failed"),
    0x58: ("p_hr", "incremental: QI 1 failed"),
    0x59: ("p_hr", "incremental: store get 2 failed"),
    0x5A: ("p_hr", "incremental: QI 2 failed"),
    0x5B: ("p", "incremental: scan VIDEO_CAMERA"),
    0x5C: ("p_hr", "incremental: VIDEO_CAMERA scan failed"),
    0x5D: ("p", "incremental: scan SENSOR_CAMERA"),
    0x5E: ("p_hr", "incremental: SENSOR_CAMERA scan failed"),
    0x5F: ("p_hr", "incremental: count failed"),
    0x60: ("p_hr", "incremental: get item failed"),
    0x61: ("p_hr", "incremental: FUN_18000daa8 failed"),
    0x62: ("p", "incremental: nothing to do (true)"),
    0x63: ("p_hr", "incremental: device count failed"),
    0x64: ("p_hr", "incremental: get device failed"),
    0x65: ("p_hr", "incremental: out of memory"),
    0x67: ("p", "incremental: no multi-device groups"),
    0x68: ("p", "incremental: scan sensor groups"),
    0x69: ("p_hr", "incremental: sensor-group scan failed"),
    0x6A: ("p_hr", "incremental: count 2 failed"),
    0x6B: ("p", "incremental: no sensor groups"),
    0x6C: ("p_hr", "incremental: FUN_18000f910 failed"),
    0x6D: ("p_hr", "incremental: failed"),
    0x6E: ("p_hr_s", "incremental: done, result"),
    0x84: ("p_hr", "rescan: null out"),
    0x85: ("p_hr", "rescan: VIDEO_CAMERA pass failed"),
    0x86: ("p_hr", "rescan: SENSOR_CAMERA pass failed"),
    0x87: ("p_hr", "rescan: device count failed"),
    0x88: ("p_hr", "rescan(multi): step 0x48 failed"),
    0x89: ("p_hr", "rescan(multi): QI failed"),
    0x8A: ("p_hr", "rescan(multi): GetId failed"),
    0x8B: ("p_hr", "rescan(multi): MFCreateSensorGroupById failed"),
    0x8C: ("p_hr", "rescan(multi): QI publisher failed"),
    0x8D: ("p_hr", "rescan(multi): FUN_18002a8c0 failed"),
    0x8E: ("p_hr", "rescan(multi): publish step 0x48 failed"),
    0x8F: ("p_hr", "rescan(multi): publish step 0x28 failed"),
    0x90: ("p_hr", "rescan(multi): FUN_18000e280 failed"),
    0x91: ("p_hr", "rescan(multi): MFCreateSensorGroupById (2) failed"),
    0x92: ("p_hr", "rescan(multi): QI publisher (2) failed"),
    0x93: ("p_hr", "rescan(multi): publish step 0x48 (2) failed"),
    0x94: ("p_hr", "rescan(multi): publish step 0x28 (2) failed"),
    0xBF: ("p_hr", "class pass: null out"),
    0xC0: ("p_hr", "class pass: interface list failed"),
    0xC1: ("p_hr_ws", "class pass: reference string read failed"),
    0xC2: ("p_s_ws", "class pass: is virtual camera"),
    0xC3: ("p_hr", "class pass: virtual camera handling failed"),
    0xC4: ("p_hr_ws", "class pass: interface failed (ignored)"),
    0xC5: ("p_hr", "interface: null link"),
    0xC6: ("p_hr", "interface: build/compare (FUN_180012508) failed"),
    0xC7: ("p_hr", "interface: MFCreateSensorGroupById failed"),
    0xC8: ("p_hr", "interface: QI publisher failed"),
    0xC9: ("p_hr", "interface: publish failed"),
    0xCA: ("p_hr", "interface: ID string invalid"),
    0xCB: ("p_hr", "interface: ID property write failed"),
    0xCC: ("p_ws", "interface: already up to date"),
    0xCD: ("p_hr", "interface: out of memory"),
    0xCE: ("p_hr", "interface: FUN_18000daa8 failed"),
    0xD1: ("p_hr", "compare: null out"),
    0xD2: ("p_hr", "compare: null link"),
    0xD3: ("p_hr", "compare: store not initialised"),
    0xD4: ("p_ws", "compare: begin for link"),
    0xD5: ("p_hr", "compare: store could not build group for link"),
    0xD6: ("p_hr", "compare: QI failed"),
    0xD7: ("p_s", "compare: computed hash"),
    0xD8: ("p_s", "compare: published header"),
    0xD9: ("p_s", "compare: published bytes 1"),
    0xDA: ("p_s", "compare: published hash"),
    0xDB: ("p_s", "compare: computed header"),
    0xDC: ("p_s", "compare: computed bytes 1"),
    0xDD: ("p_s", "compare: computed bytes 2"),
    0xDE: ("p_hr_ws", "compare: failed for link"),
}


def main(out):
    lines = [
        "// FrameServerMonitor.dll 10.0.22000.1 - reconstructed from decompiled call sites (no PDB)",
        f"{MSG_GUID} FrameServerMonitor // SRC=fsmonitor_reconstructed MJ= MN=",
    ]
    for num, (sig, meaning) in sorted(MSGS.items()):
        args = SIGS[sig]
        fmt = " ".join(f"{n}=%{10 + i}!{spec}!" for i, (n, _, spec) in enumerate(args))
        meaning_q = meaning.replace('"', "'")
        lines.append(f'#typev fsm_{num:02x} {num} "%0 [FSM 0x{num:02X}] {meaning_q} {fmt}" //   LEVEL=0 FLAGS=0 FUNC=fsm')
        lines.append("{")
        for i, (n, t, _) in enumerate(args):
            lines.append(f"{n}, {t} -- {10 + i}")
        lines.append("}")
    with open(out, "w", newline="\r\n") as f:
        f.write("\n".join(lines) + "\n")
    print(f"wrote {out}: {len(MSGS)} messages")


if __name__ == "__main__":
    main(sys.argv[1])
