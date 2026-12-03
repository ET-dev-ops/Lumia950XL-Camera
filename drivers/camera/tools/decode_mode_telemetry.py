"""Decode the v0.5.4b mode-selection telemetry from a `reg query ...\\Device Parameters\\Detection` dump.

Usage: python -I decode_mode_telemetry.py <reg-query-output.txt>

Prints the selected mode, the counters, the last request/result/configuration and the per-stream
values (what stream start wrote and read back). Read-only: it only parses the text file.
"""
import re
import struct
import sys

CONFIG_FIELDS = ('Status', 'Wrapper', 'DccMode', 'OpMode', 'IntervalUs', 'Usage', 'PixelRateLimitMhz',
                 'RequestFps100', 'FixedFps100', 'MinFrameBlankUs', 'UserLineLength', 'WantedFps100',
                 'LineLength', 'FrameLength', 'MinFrameLength', 'RequiredFrameLength', 'MaxLineLengthPck',
                 'Fps100', 'OpLineLength', 'LineTimeNs', 'FrameIntervalUs', 'VtHz', 'OpHz', 'DdrClkHz',
                 'SettleCount', 'ChannelRatePps', 'Flags')
COUNT_FIELDS = ('selected', 'pending', 'captureType', 'selects', 'switches', 'findFail', 'configFail',
                'unmapped', 'noTable', 'pending|resolved<<16', 'pendingWhileStreaming',
                'streamStopForSet|configStatus<<16')
SESSION = ('SessionDccMode', 'SessionModeSelected', 'SessionSettleCount', 'SessionLineLengthWritten',
           'SessionFrameLengthWritten', 'SessionLineLengthReadback', 'SessionFrameLengthReadback',
           'SessionCoarseReadback', 'SessionStartCount', 'SessionGate', 'SessionStartStage', 'SessionFrameCount',
           'ModeSelected', 'ModeSelectedDcc', 'AvsSensorConfigured', 'Avs3CSetCount')


def values(text):
    out = {}
    for m in re.finditer(r"^\s+(\w+)\s+(REG_DWORD|REG_BINARY|REG_SZ)\s+(\S*)\s*$", text, flags=re.M):
        name, kind, val = m.groups()
        if kind == 'REG_DWORD':
            out[name] = int(val, 16)
        elif kind == 'REG_BINARY':
            out[name] = bytes.fromhex(val)
        else:
            out[name] = val
    return out


def main(path):
    v = values(open(path, encoding='utf-8', errors='replace').read())
    for name in SESSION:
        if name in v:
            x = v[name]
            print(f'{name:28} {x.hex() if isinstance(x, bytes) else (hex(x) if x > 0xFFFF else x)}')
    if 'ModeCounts' in v:
        c = struct.unpack(f'<{len(v["ModeCounts"]) // 4}I', v['ModeCounts'])
        print('ModeCounts:', ', '.join(f'{k}={x:#x}' if '<<' in k else f'{k}={x}' for k, x in zip(COUNT_FIELDS, c)))
    if 'ModeRequest' in v and len(v['ModeRequest']) >= 40:
        r = struct.unpack('<8Ii?3x', v['ModeRequest'][:40])
        print(f'ModeRequest: op={r[0]} {r[1]}x{r[2]} min={r[3]}x{r[4]} interval={r[5]} zoom={r[6]:#x} '
              f'flags={r[7]:#x} ctx74={r[8]} keep={r[9]}')
    if 'ModeResult' in v and len(v['ModeResult']) >= 24:
        r = struct.unpack('<4I??2xI', v['ModeResult'][:24])
        print(f'ModeResult: status={r[0]} wrapper={r[1]} mask={r[2]:#x} interval={r[3]} '
              f'pixRate={r[4]} upscaled={r[5]} upscaleX1000={r[6]}')
    if 'ModeConfig' in v:
        c = struct.unpack(f'<{len(v["ModeConfig"]) // 4}I', v['ModeConfig'])
        print('ModeConfig:', ', '.join(f'{k}={x}' for k, x in zip(CONFIG_FIELDS, c)))


if __name__ == '__main__':
    main(sys.argv[1])
