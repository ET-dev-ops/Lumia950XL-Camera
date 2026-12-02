"""Decode the Qualcomm camera text messages in a phone ETL capture.

qccamavs8994 and qccamisp8994 log through EtwWrite(handle, descriptor, NULL, 1, &{ansiText}):
one data item holding a NUL-terminated ANSI string (FUN_140016b28 in the AVS,
FUN_140008288 in the ISP). The providers have no manifest on the phone, so tracerpt
shows only hex. This tool finds each event by provider GUID and prints its text in
timestamp order.

Usage:  python -I decode_camtrace.py camtrace-boot.etl [camtrace-restart.etl ...]
"""
import struct
import sys
import uuid
from pathlib import Path

PROVIDERS = {
    uuid.UUID("E0141511-4523-463E-9709-B1A6FADBCBFB"): "AVS",
    uuid.UUID("62774A98-5C63-43E1-8B13-3C5E8958E414"): "ISP",
}

# On-disk EVENT_HEADER record: Size u16, HeaderType u16, Flags u16, EventProperty u16,
# ThreadId u32, ProcessId u32, TimeStamp u64, ProviderId GUID (+0x18),
# EventDescriptor 16 bytes (+0x28), ProcessorTime u64 (+0x38), ActivityId GUID (+0x40),
# then optional extended items, then user data (+0x50 when there are none).
GUID_OFFSET = 0x18
HEADER_SIZE = 0x50


def printable_runs(blob, minimum=4):
    run = bytearray()
    for byte in blob:
        if 0x20 <= byte < 0x7F or byte in (0x09,):
            run.append(byte)
            continue
        if len(run) >= minimum:
            yield run.decode("ascii")
        run = bytearray()
    if len(run) >= minimum:
        yield run.decode("ascii")


def ticks_per_ms(path):
    """Event timestamp units, from the TRACE_LOGFILE_HEADER in the first buffer.

    ClockType (ReservedFlags) 1 = QueryPerformanceCounter (PerfFreq ticks/s),
    2 = system time (100 ns), 3 = CPU cycle counter (CpuSpeedInMHz).
    Located relative to TimerResolution: +28 CpuSpeedInMHz, +232 PerfFreq,
    +248 ReservedFlags (64-bit header layout; verified against tracerpt on the
    phone traces: PerfFreq 19200000, ClockType 1). Before 2026-11-30 this tool
    assumed 100 ns units, overstating every interval 1.92x on this phone.
    """
    head = Path(path).read_bytes()[:1 << 16]
    for resolution in (156250, 100144, 10000):
        index = head.find(struct.pack("<I", resolution))
        if index < 0 or index + 252 > len(head):
            continue
        cpu_mhz = struct.unpack_from("<I", head, index + 28)[0]
        perf_freq = struct.unpack_from("<q", head, index + 232)[0]
        clock_type = struct.unpack_from("<I", head, index + 248)[0]
        if clock_type == 1 and perf_freq > 0:
            return perf_freq / 1000.0, f"QPC {perf_freq} Hz"
        if clock_type == 2:
            return 10000.0, "system time (100 ns)"
        if clock_type == 3 and cpu_mhz > 0:
            return cpu_mhz * 1000.0, f"CPU cycles {cpu_mhz} MHz"
    return 10000.0, "UNKNOWN clock - assuming 100 ns units"


def decode(path):
    data = Path(path).read_bytes()
    events = []
    for guid, tag in PROVIDERS.items():
        needle = guid.bytes_le
        position = data.find(needle)
        while position != -1:
            record = position - GUID_OFFSET
            if record >= 0:
                size, _, flags = struct.unpack_from("<HHH", data, record)
                if HEADER_SIZE < size <= 0x2000 and record + size <= len(data):
                    timestamp = struct.unpack_from("<Q", data, record + 0x10)[0]
                    event_id, version, channel, level = struct.unpack_from("<HBBB", data, record + 0x28)
                    body = data[record + HEADER_SIZE:record + size]
                    runs = list(printable_runs(body))
                    text = max(runs, key=len) if runs else body.hex()
                    events.append((timestamp, tag, event_id, level, flags, text.strip()))
            position = data.find(needle, position + 1)
    events.sort()
    return events


def main(paths):
    if not paths:
        print(__doc__)
        return 2
    for path in paths:
        events = decode(path)
        divisor, clock = ticks_per_ms(path)
        print(f"=== {path}: {len(events)} AVS/ISP events (clock: {clock}) ===")
        base = events[0][0] if events else 0
        for timestamp, tag, event_id, level, flags, text in events:
            millis = (timestamp - base) / divisor
            print(f"{millis:10.1f} ms  {tag}  id={event_id:<3} lvl={level:<3} {text}")
        if not events:
            print("No provider events found. Strings in the file, for a manual look:")
            for text in printable_runs(Path(path).read_bytes(), minimum=12):
                print("   ", text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
