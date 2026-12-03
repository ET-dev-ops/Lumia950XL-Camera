"""v0.5.4b PC parity test: drivers/camera/source/sensor/modes.c against the reference model
reverse-engineering/dcc/dcc_mode_descriptors.py.

Steps:
  1. generate the DCC tables header (tools/gen_dcc_tables.py) into build/pc-parity/;
  2. compile modes.c with tests/pc/modes_parity.c into a user-mode program (MSVC x64);
  3. write a command script: several limit sets, the table dump, a request grid
     (sizes x op modes x intervals x zoom x min size x flags x ctx+0x74 x keep-streaming),
     current-mode/zoom-rebase sequences and mode-configuration sequences (LumiaModesConfigure:
     wrappers x op modes x intervals x keep-streaming, plus FindSensorMode -> configure chains;
     the line time carries over between calls as in W10M);
  4. run the script through the C program and through the Python model;
  5. compare line by line. Any difference fails the test (exit code 1).

The DCC file is a read-only reference and the outputs contain DCC-derived values: everything
generated stays under drivers/camera/build/ (not published).

Usage: python -I modes_parity.py [--dcc PATH] [--keep]
"""
import argparse
import importlib.util
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
CAM = ROOT / 'drivers' / 'camera'
MODEL = ROOT / 'reverse-engineering' / 'dcc' / 'dcc_mode_descriptors.py'
GEN = CAM / 'tools' / 'gen_dcc_tables.py'
OUT = CAM / 'build' / 'pc-parity'
DEFAULT_DCC = Path(r'C:\Users\USER\Desktop\woa\MainOS-drivers\0AEACA05.dcc')
VCVARS = Path(r'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat')
MODE_NONE = 0xFFFF

# L: extclk expected lanemode maxlane hq_mhz dpcm derate tree raw10 vtl opl minfll minfb binfll binfb
LIMIT_SETS = {
    'interim-raw10': (960, 960, 3, 1300, 320, 0, 1, 1, 1, 4, 4, 234, 86, 234, 86),
    'w10m-full':     (960, 960, 3, 1300, 320, 1, 1, 1, 0, 4, 4, 234, 86, 234, 86),
    'no-dpcm':       (960, 960, 3, 1300, 320, 0, 1, 1, 0, 4, 4, 234, 86, 234, 86),
    'vt2':           (960, 960, 3, 1300, 320, 1, 1, 1, 0, 2, 4, 234, 86, 234, 86),
    'no-derate':     (960, 960, 3, 1300, 320, 1, 0, 1, 0, 4, 4, 234, 86, 234, 86),
    'no-lane-tree':  (960, 960, 3, 1300, 320, 1, 1, 0, 0, 4, 4, 234, 86, 234, 86),
    'lane-1189':     (960, 960, 3, 1189, 320, 1, 1, 1, 0, 4, 4, 234, 86, 234, 86),
    'lane-mode-1':   (960, 960, 1, 1300, 320, 1, 1, 1, 0, 4, 4, 234, 86, 234, 86),
    'extclk-1000':   (960, 1000, 3, 1300, 320, 1, 1, 1, 0, 4, 4, 234, 86, 234, 86),
    'long-fll':      (960, 960, 3, 1300, 200, 0, 1, 1, 0, 4, 4, 4000, 86, 2000, 50),
}
F32_TESTS = 20000000   # random float32 checks against the host FPU, plus edge cases
SEQUENCE_SETS = ('interim-raw10', 'w10m-full', 'no-dpcm')

# M: max fll, max ll, binned max fll, binned max ll, extra columns, extra rows (configure limits) [HW defaults]
CONFIG_DEFAULT = (65535, 32752, 65535, 32752, 0, 4)   # phone [HW]: ModeTableLimits, extra rows 4
CONFIG_SETS = {
    'phone':        CONFIG_DEFAULT,
    'max-fll-2000': (2000, 32752, 2000, 32752, 0, 0),     # long intervals hit the max-frame-length branch
    'max-ll-7000':  (65535, 7000, 65535, 7000, 64, 2),    # line-length clamp, extra columns in the stretch
    'tight':        (300, 6100, 300, 6100, 16, 7),        # frame length clamped, client blanking
    'odd':          (65535, 32751, 3001, 9999, 3, 1),     # odd max line length, binned set differs
    'wide':         (65535, 32752, 65535, 32752, 3000, 40),   # pixel-rate limit stretches the line length
}
CONFIG_INTERVALS = (0, 1, 1525, 1526, 8333, 16666, 20833, 31249, 31250, 31251, 33333, 39154, 41666, 48473,
                    66666, 100000, 333333, 833333, 1000000, 2000000, 5000000, 99999999, 100000000, 100000001,
                    0x7FFFFFFF, 0x80000000, 0xFFFFFFFF)
CONFIG_OPS = (1, 2, 4, 3, 0)
CONFIG_RANDOM = 30000

SIZES = [
    (4160, 3120), (4000, 3000), (4192, 2358), (3840, 2160), (3264, 2448), (3072, 2304), (2592, 1944),
    (2048, 1536), (1600, 1200), (1920, 1080), (1280, 960), (1024, 768), (1280, 720), (800, 600),
    (640, 480), (320, 240), (480, 480), (640, 640), (1520, 1520), (3120, 3120),
    (5344, 3744), (5344, 3008), (5345, 3008), (4992, 3744), (4993, 3745), (2672, 1504), (2673, 1505),
    (2496, 1872), (1284, 724), (1285, 724), (1792, 1008), (5136, 2896), (3584, 2016), (1440, 1080),
    (2560, 1440), (800, 448), (1280, 720), (4096, 2160), (640, 360), (176, 144), (1, 1), (6000, 4000),
    (7680, 4320), (0, 1080), (1920, 1),
]
VIDEO_SIZES = [(1280, 720), (1920, 1080), (3840, 2160), (800, 448), (640, 480), (1440, 1080),
               (2672, 1504), (1284, 724), (1792, 1008), (2560, 1440), (720, 720), (721, 721), (1920, 1088),
               (5344, 3008), (2496, 1872)]
OPS = (1, 2, 4, 3, 8)
INTERVALS = (0, 8333, 16666, 31249, 31250, 33333, 38460, 38461, 41666, 66666, 66667, 100000, 1000000)


def f32_bits(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]


ZOOMS = (0x00000000, 0x80000000, 0x3F800000, 0x40000000, 0x3FC00000, 0x3F000000,
         f32_bits(5344 / 5136), 0xBF800000, 0x7FC00000)
MINS = ((0, 0), (1920, 1080), (2672, 1504), (0xFFFFFFFF, 0xFFFFFFFF))


def script():
    lines = []

    def find(op, w, h, mw=0, mh=0, iv=33333, z=0, flags=0, ctx74=0, keep=0):
        lines.append(f'F {op} {w} {h} {mw} {mh} {iv} {z:08X} {flags:X} {ctx74} {keep}')

    def grid():
        for w, h in SIZES:                       # A: sizes x ops x intervals
            for op in OPS:
                for iv in INTERVALS:
                    find(op, w, h, iv=iv)
        for w, h in SIZES:                       # B: zoom x minimum size
            for op in (1, 2, 4):
                for iv in (16666, 33333, 41666, 66666):
                    for z in ZOOMS:
                        for mw, mh in MINS:
                            find(op, w, h, mw, mh, iv, z)
        for w, h in VIDEO_SIZES:                 # C: video flags, ctx+0x74, keep streaming
            for iv in INTERVALS:
                for flags in (0, 0x10):
                    for ctx74 in (0, 480, 719, 720, 1080, -1):
                        for keep in (0, 1):
                            find(4, w, h, iv=iv, flags=flags, ctx74=ctx74, keep=keep)
        for w, h in SIZES:
            for op in (1, 2):
                for iv in INTERVALS:
                    find(op, w, h, iv=iv, keep=1)

    def mini():
        for w, h in SIZES:
            for op in (1, 2, 4):
                for z in ZOOMS:
                    find(op, w, h, iv=33333, z=z)

    def configs(seed):
        for w in range(19):                      # every wrapper (and invalid ones), op, interval, keep
            for op in CONFIG_OPS:
                for iv in CONFIG_INTERVALS:
                    for keep in (0, 1):
                        lines.append(f'G {w} {op} {iv} {keep}')
        rng = seed
        for _ in range(CONFIG_RANDOM):           # random order: the line time carries over
            rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
            w = rng % 10
            op = (1, 2, 4, 4, 1, 3)[(rng >> 8) % 6]
            iv = (rng >> 4) % (1200000 if (rng >> 20) & 1 else 70000)
            lines.append(f'G {w} {op} {iv} {(rng >> 24) & 1}')
        for w, h in VIDEO_SIZES + SIZES[:20]:    # FindSensorMode -> configure, as ConfigResolution
            for op in (1, 2, 4):
                for iv in INTERVALS:
                    find(op, w, h, iv=iv)
                    lines.append(f'G @ {op} {iv} 0')

    lines.append('C')
    lines.append(f'T {F32_TESTS} 20261203')
    for name, limits in LIMIT_SETS.items():
        lines.append('L ' + ' '.join(str(v) for v in limits))
        lines.append('M ' + ' '.join(str(v) for v in CONFIG_DEFAULT))
        lines.append('D')
        grid()
        configs(len(lines))
        if name in SEQUENCE_SETS:
            for cname, cl in CONFIG_SETS.items():
                if cl == CONFIG_DEFAULT:
                    continue
                lines.append('M ' + ' '.join(str(v) for v in cl))
                lines.append('D')
                configs(len(lines) + 7)
            lines.append('M ' + ' '.join(str(v) for v in CONFIG_DEFAULT))
            lines.append('D')
        if name in SEQUENCE_SETS:
            for w in range(18):                  # each wrapper from a fresh table, not streaming
                lines.append('D')
                lines.append(f'S {w} 0')
                mini()
            lines.append('D')                    # chained switches: the rebase accumulates
            for w in (3, 0, 5, 1, 4, 2, 6, 3, 99):
                lines.append(f'S {w} 0')
                mini()
            lines.append(f'S 2 1')               # streaming: current changes, no rebase
            mini()
    return [line + '\n' for line in lines]


def load_model():
    spec = importlib.util.spec_from_file_location('dcc_mode_descriptors', MODEL)
    model = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(model)
    return model


SKIP_CODES = {
    'unsupported data format': 1,
    'excluded (interim RAW10-only set)': 2,
}


def skip_code(d):
    s = d.get('skip')
    if s is None:
        return 6 if not d.get('ops') else 0
    if s in SKIP_CODES:
        return SKIP_CODES[s]
    if s.startswith('lane mode'):
        return 3
    if s.startswith('extclk'):
        return 4
    if s.startswith('lane rate'):
        return 5
    raise ValueError(s)


CFG_FIELDS = ('wrapper', 'dcc_mode', 'op_mode', 'interval_us', 'usage', 'limit', 'req_fps', 'fixed_fps',
              'blank_us', 'user_ll', 'wanted', 'll', 'fll', 'min_fll', 'req_fll', 'max_llpck', 'fps', 'op_ll',
              'line_ns', 'frame_interval', 'vt_hz', 'op_hz', 'ddr_hz', 'settle', 'channel_pps')


def run_model(lines, dcc):
    M = load_model()
    out = []
    args = None
    cfg_args = None
    ext = dict(zip(('max_fll', 'max_ll', 'bin_max_fll', 'bin_max_ll', 'extra_columns', 'extra_rows'),
                   CONFIG_DEFAULT))
    rows = pub = order = None
    hq = False
    last_found = MODE_NONE
    for line in lines:
        t = line.split()
        if not t:
            continue
        if t[0] == 'C':
            out.append('C OK 17\n')
        elif t[0] == 'T':
            out.append(f'T OK {t[1]}\n')
        elif t[0] == 'L':
            v = [int(x) for x in t[1:]]
            args = argparse.Namespace(
                dcc=str(dcc), extclk_x100=v[0], expected_extclk_x100=v[1], lane_mode=v[2],
                max_lane_mbps=v[3], hq_limit_mhz=v[4], dpcm=v[5], derate=v[6], lane_clock_tree=v[7],
                raw10_only=v[8], vt_lanes=v[9], op_lanes=v[10], min_fll=v[11], min_fblank=v[12],
                bin_min_fll=v[13], bin_min_fblank=v[14], est_fblank=0)
            out.append(line)
        elif t[0] == 'M':
            ext = dict(zip(('max_fll', 'max_ll', 'bin_max_fll', 'bin_max_ll', 'extra_columns', 'extra_rows'),
                           (int(x) for x in t[1:7])))
            out.append(line)
        elif t[0] == 'D':
            cfg_args = argparse.Namespace(**vars(args), **ext)   # the table keeps the limits it was built with
            rows = M.build(args)
            pub, order = M.wrapper(rows, args)
            hq = any((d['ops'] & M.OP_HQ_VIDEO) and d['fps100'] >= 3000 for d in pub)
            for d in rows:
                if d['dcc_mode'] > 17:
                    continue
                ysub = (d['subsample'] & 0xF) * (d['binning'] & 0xF)
                out.append(
                    f"B {d['dcc_mode']} {d['cdcc']} {d['fmt_reg']:04X} {d['woi'][0]} {d['woi'][1]} "
                    f"{d['out'][0]} {d['out'][1]} {d['extclk_x100']} {d['lane_mode']} {d['vt_khz']} "
                    f"{d['op_khz']} {d['line_length']} {d['binning']:02X} {d['subsample']:02X} "
                    f"{d['woi'][1] // ysub} {d['fll']} {d['fps100']} {d['usage']:03X} {skip_code(d)} "
                    f"{d.get('lane_mbps', 0)} {d.get('op_ll', 0)} {d.get('pix_derated', 0)} "
                    f"{d.get('ops', 0):08X} {d.get('min_interval_us', 0)} {d.get('line_ns', 0)}\n")
            for d in pub:
                out.append(f"P {d['wrapper']} {d['dcc_mode']} {d['aspect']} {d['out_aspect']} "
                           f"{f32_bits(d['zoom_x']):08X} {f32_bits(d['zoom_y']):08X} {f32_bits(d['zoom']):08X}\n")
            out.append('O' + ''.join(f" {d['wrapper']}" for d in order) + '\n')
            out.append(f'H {1 if hq else 0}\n')
        elif t[0] == 'F':
            op, w, h, mw, mh, iv = (int(x) for x in t[1:7])
            zbits, flags, ctx74, keep = int(t[7], 16), int(t[8], 16), int(t[9]), int(t[10])
            if h == 0:
                last_found = MODE_NONE
                out.append(f'R 1 {MODE_NONE} 00000000 0 0 0 0\n')
                continue
            info = {}
            zoom = struct.unpack('<f', struct.pack('<I', zbits))[0]
            d, _, x1000 = M.find_sensor_mode(order, w, h, op, iv, mw, mh, hq_supported=hq, zoom=zoom,
                                             flags=flags, ctx74=ctx74, keep_streaming=bool(keep), info=info)
            last_found = d['wrapper'] if d else MODE_NONE
            out.append(f"R {0 if d else 1} {d['wrapper'] if d else MODE_NONE} {info['mask']:08X} "
                       f"{info['interval']} {1 if info['rate'] else 0} {1 if x1000 is not None else 0} "
                       f"{x1000 or 0}\n")
        elif t[0] == 'G':
            w, op, iv, keep = (int(x) for x in t[1:5])
            if w < len(pub):
                c = M.configure(pub[w], cfg_args, op, iv, bool(keep))
            else:
                c = dict(status=M.CFG_BAD_MODE, wrapper=w, op_mode=op, interval_us=iv, usage=0)
            if c['status'] != M.CFG_OK:
                out.append(f"G {c['status']} {c['wrapper']} {c['op_mode']} {c['interval_us']} {c['usage']}\n")
            else:
                out.append('G 0 ' + ' '.join(str(c[k]) for k in CFG_FIELDS) + f" {c['flags']:02X}\n")
        elif t[0] == 'S':
            w, streaming = int(t[1]), int(t[2])
            if not streaming and w <= 0x4F and w < len(pub):
                M.zoom_rebase(order, pub[w])
            out.append(f'S {w} {streaming}\n')
            for d in pub:
                out.append(f"Z {d['wrapper']} {f32_bits(d['zoom_x']):08X} {f32_bits(d['zoom_y']):08X} "
                           f"{f32_bits(d['zoom']):08X}\n")
    return out


def build_c(dcc):
    OUT.mkdir(parents=True, exist_ok=True)
    header = OUT / 'lumia_dcc_tables.h'
    subprocess.run([sys.executable, '-I', str(GEN), str(dcc), str(header), '4'], check=True)
    exe = OUT / 'modes_parity.exe'
    cmd = OUT / 'build-parity.cmd'
    cmd.write_text(
        '@echo off\r\n'
        # vcvars prints a harmless "vswhere.exe is not recognized" on stderr; PowerShell 5.1 callers with
        # ErrorActionPreference Stop turn redirected native stderr into an error, so keep it in a log
        # and show it only when vcvars fails.
        f'call "{VCVARS}" x64 >"{OUT / "vcvars.log"}" 2>&1 || (type "{OUT / "vcvars.log"}" & exit /b 1)\r\n'
        f'cl /nologo /W4 /WX /O2 /DLUMIA_MODES_USER_TEST=1 /I "{CAM / "include"}" /I "{OUT}" /Fo"{OUT}\\\\" /Fe"{exe}" '
        f'"{CAM / "tests" / "pc" / "modes_parity.c"}" "{CAM / "source" / "sensor" / "modes.c"}" || exit /b 1\r\n',
        encoding='ascii')
    subprocess.run(['cmd', '/c', str(cmd)], check=True)
    return exe


def resolve_found(lines, dcc):
    """Replace 'G @' with the wrapper the previous F returned (from the Python model; the F results
    themselves are compared line by line, so a wrong pick still fails the test)."""
    M = load_model()
    args = None
    order = []
    hq = False
    found = MODE_NONE
    out = []
    for i, line in enumerate(lines):
        t = line.split()
        if t and t[0] == 'F' and not (i + 1 < len(lines) and lines[i + 1].startswith('G @')):
            out.append(line)
            continue
        if t and t[0] == 'L':
            v = [int(x) for x in t[1:]]
            args = argparse.Namespace(
                dcc=str(dcc), extclk_x100=v[0], expected_extclk_x100=v[1], lane_mode=v[2],
                max_lane_mbps=v[3], hq_limit_mhz=v[4], dpcm=v[5], derate=v[6], lane_clock_tree=v[7],
                raw10_only=v[8], vt_lanes=v[9], op_lanes=v[10], min_fll=v[11], min_fblank=v[12],
                bin_min_fll=v[13], bin_min_fblank=v[14], est_fblank=0)
        elif t and t[0] == 'D':
            pub, order = M.wrapper(M.build(args), args)
            hq = any((d['ops'] & M.OP_HQ_VIDEO) and d['fps100'] >= 3000 for d in pub)
        elif t and t[0] == 'S' and int(t[2]) == 0 and int(t[1]) < len(order) and int(t[1]) <= 0x4F:
            M.zoom_rebase(order, sorted(order, key=lambda e: e['wrapper'])[int(t[1])])
        elif t and t[0] == 'F':
            op, w, h, mw, mh, iv = (int(x) for x in t[1:7])
            if h == 0:
                found = MODE_NONE
            else:
                zoom = struct.unpack('<f', struct.pack('<I', int(t[7], 16)))[0]
                d, _, _ = M.find_sensor_mode(order, w, h, op, iv, mw, mh, hq_supported=hq, zoom=zoom,
                                             flags=int(t[8], 16), ctx74=int(t[9]), keep_streaming=bool(int(t[10])))
                found = d['wrapper'] if d else MODE_NONE
        elif t and t[0] == 'G' and t[1] == '@':
            line = f'G {found} {t[2]} {t[3]} {t[4]}\n'
        out.append(line)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dcc', type=Path, default=DEFAULT_DCC)
    args = ap.parse_args()
    exe = build_c(args.dcc)
    lines = resolve_found(script(), args.dcc)
    script_path = OUT / 'parity-script.txt'
    script_path.write_text(''.join(lines), encoding='ascii')
    c_out = subprocess.run([str(exe), str(script_path)], check=False, capture_output=True, text=True)
    if c_out.returncode != 0:
        print(c_out.stdout[-2000:], c_out.stderr[-2000:])
        raise SystemExit(f'C program failed: {c_out.returncode}')
    c_lines = c_out.stdout.splitlines(keepends=True)
    py_lines = run_model(lines, args.dcc)
    (OUT / 'parity-c.txt').write_text(''.join(c_lines), encoding='ascii')
    (OUT / 'parity-py.txt').write_text(''.join(py_lines), encoding='ascii')
    finds = sum(1 for x in lines if x.startswith('F'))
    gs = sum(1 for x in lines if x.startswith('G'))
    gok = sum(1 for x in py_lines if x.startswith('G 0 '))
    mism = [(i, a, b) for i, (a, b) in enumerate(zip(c_lines, py_lines)) if a != b]
    if len(c_lines) != len(py_lines):
        mism.append((min(len(c_lines), len(py_lines)), f'<{len(c_lines)} lines>', f'<{len(py_lines)} lines>'))
    found = sum(1 for x in py_lines if x.startswith('R 0'))
    print(f'script: {len(lines)} commands, {finds} FindSensorMode requests ({found} found), '
          f'{gs} configurations ({gok} OK), {len(LIMIT_SETS)} limit sets; output {len(c_lines)} lines')
    if mism:
        for i, a, b in mism[:20]:
            print(f'line {i}:\n  C : {a.rstrip()}\n  py: {b.rstrip()}')
        raise SystemExit(f'PARITY FAILED: {len(mism)} differing lines')
    print('PARITY OK: modes.c matches dcc_mode_descriptors.py on every line')


if __name__ == '__main__':
    main()
