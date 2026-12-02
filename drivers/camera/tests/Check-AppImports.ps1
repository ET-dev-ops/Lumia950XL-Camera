# Read-only: find imports of an app's binaries that this Windows build cannot resolve
# (Windows PowerShell 5.1, on the phone). Used for the Camera app error 0x8007007F
# (ERROR_PROC_NOT_FOUND), which a delay-loaded import missing from the OS produces.
#
# For every .exe/.dll under -Path (default: the Windows Camera package and its framework
# dependencies) it parses the normal and delay import tables, loads each named DLL with
# LoadLibraryEx(DONT_RESOLVE_DLL_REFERENCES | LOAD_LIBRARY_SEARCH_SYSTEM32 | ..._APPLICATION_DIR),
# which does not run DllMain, and checks each function with GetProcAddress.
# Only problems are printed. Nothing is written.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Check-AppImports.ps1 [-Path <dir>] [-All]
param([string[]]$Path, [switch]$All)
$ErrorActionPreference = 'Stop'

Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;

public static class PeImports {
    [DllImport("kernel32", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern IntPtr LoadLibraryExW(string name, IntPtr file, uint flags);
    [DllImport("kernel32", CharSet = CharSet.Ansi, SetLastError = true)]
    static extern IntPtr GetProcAddress(IntPtr module, string name);
    [DllImport("kernel32", SetLastError = true)]
    static extern IntPtr GetProcAddress(IntPtr module, IntPtr ordinal);
    [DllImport("kernel32", SetLastError = true)]
    static extern bool SetDllDirectoryW([MarshalAs(UnmanagedType.LPWStr)] string dir);
    [DllImport("kernel32", SetLastError = true)]
    static extern IntPtr AddDllDirectory([MarshalAs(UnmanagedType.LPWStr)] string dir);

    const uint DONT_RESOLVE = 0x1, SEARCH_APP_DIR = 0x200, SEARCH_USER_DIRS = 0x400, SEARCH_SYSTEM32 = 0x800;
    static Dictionary<string, IntPtr> cache = new Dictionary<string, IntPtr>(StringComparer.OrdinalIgnoreCase);
    static Dictionary<string, int> cacheErr = new Dictionary<string, int>(StringComparer.OrdinalIgnoreCase);

    public static void AddDir(string dir) { AddDllDirectory(dir); }

    class Sec { public uint Va, Vs, Raw, RawSize; }

    static uint U32(byte[] b, long o) { return BitConverter.ToUInt32(b, (int)o); }
    static ushort U16(byte[] b, long o) { return BitConverter.ToUInt16(b, (int)o); }
    static ulong U64(byte[] b, long o) { return BitConverter.ToUInt64(b, (int)o); }

    static long Off(List<Sec> secs, uint rva) {
        foreach (var s in secs) {
            uint size = Math.Max(s.Vs, s.RawSize);
            if (rva >= s.Va && rva < s.Va + size) return (long)s.Raw + (rva - s.Va);
        }
        return -1;
    }

    static string Str(byte[] b, long o) {
        if (o < 0 || o >= b.Length) return null;
        int e = (int)o; while (e < b.Length && b[e] != 0) e++;
        return Encoding.ASCII.GetString(b, (int)o, e - (int)o);
    }

    // returns lines "kind|dll|function|status"
    public static List<string> Check(string file, bool all) {
        var res = new List<string>();
        byte[] b = File.ReadAllBytes(file);
        if (b.Length < 0x40 || b[0] != 'M' || b[1] != 'Z') return res;
        long pe = U32(b, 0x3C);
        if (pe + 24 > b.Length || U32(b, pe) != 0x4550) return res;
        ushort machine = U16(b, pe + 4);
        int nsec = U16(b, pe + 6);
        int optSize = U16(b, pe + 20);
        long opt = pe + 24;
        ushort magic = U16(b, opt);
        bool pe64 = magic == 0x20B;
        long dd = opt + (pe64 ? 112 : 96);
        uint ndd = U32(b, opt + (pe64 ? 108 : 92));
        var secs = new List<Sec>();
        long sh = opt + optSize;
        for (int i = 0; i < nsec; i++) {
            long s = sh + 40 * i;
            secs.Add(new Sec { Vs = U32(b, s + 8), Va = U32(b, s + 12), RawSize = U32(b, s + 16), Raw = U32(b, s + 20) });
        }
        res.Add("info|" + string.Format("machine=0x{0:X4} pe64={1}", machine, pe64) + "||");
        int thunk = pe64 ? 8 : 4;
        // normal imports
        if (ndd > 1) {
            uint rva = U32(b, dd + 8);
            long o = rva != 0 ? Off(secs, rva) : -1;
            for (; o >= 0 && o + 20 <= b.Length; o += 20) {
                uint oft = U32(b, o), nameRva = U32(b, o + 12), ft = U32(b, o + 16);
                if (nameRva == 0) break;
                string dll = Str(b, Off(secs, nameRva));
                Walk(b, secs, dll, oft != 0 ? oft : ft, thunk, pe64, "import", all, res);
            }
        }
        // delay imports
        if (ndd > 13) {
            uint rva = U32(b, dd + 13 * 8);
            long o = rva != 0 ? Off(secs, rva) : -1;
            for (; o >= 0 && o + 32 <= b.Length; o += 32) {
                uint attrs = U32(b, o), nameRva = U32(b, o + 4), intRva = U32(b, o + 16);
                if (nameRva == 0) break;
                if ((attrs & 1) == 0) { res.Add("delay|?|?|old-style VA descriptor skipped"); continue; }
                string dll = Str(b, Off(secs, nameRva));
                Walk(b, secs, dll, intRva, thunk, pe64, "delay", all, res);
            }
        }
        return res;
    }

    static void Walk(byte[] b, List<Sec> secs, string dll, uint tRva, int thunk, bool pe64, string kind, bool all, List<string> res) {
        IntPtr h;
        if (!cache.TryGetValue(dll, out h)) {
            h = LoadLibraryExW(dll, IntPtr.Zero, DONT_RESOLVE | SEARCH_APP_DIR | SEARCH_USER_DIRS | SEARCH_SYSTEM32);
            cache[dll] = h;
            cacheErr[dll] = Marshal.GetLastWin32Error();
        }
        if (h == IntPtr.Zero) { res.Add(kind + "|" + dll + "|*|DLL NOT LOADED err=" + cacheErr[dll]); return; }
        long t = Off(secs, tRva);
        int count = 0, missing = 0;
        for (; t >= 0 && t + thunk <= b.Length; t += thunk) {
            ulong v = pe64 ? U64(b, t) : U32(b, t);
            if (v == 0) break;
            count++;
            bool byOrd = pe64 ? (v & 0x8000000000000000UL) != 0 : (v & 0x80000000UL) != 0;
            string fn; IntPtr p;
            if (byOrd) { ushort ord = (ushort)(v & 0xFFFF); fn = "#" + ord; p = GetProcAddress(h, (IntPtr)ord); }
            else { fn = Str(b, Off(secs, (uint)(v & 0x7FFFFFFF)) + 2); p = fn == null ? IntPtr.Zero : GetProcAddress(h, fn); }
            if (p == IntPtr.Zero) { missing++; res.Add(kind + "|" + dll + "|" + fn + "|MISSING err=" + Marshal.GetLastWin32Error()); }
            else if (all) res.Add(kind + "|" + dll + "|" + fn + "|ok");
        }
        res.Add("sum|" + dll + "|" + kind + "|" + count + " functions, " + missing + " missing");
    }
}
'@

if (-not $Path) {
    $pkg = Get-AppxPackage Microsoft.WindowsCamera | Select-Object -First 1
    if (-not $pkg) { throw 'Microsoft.WindowsCamera not installed' }
    $Path = @($pkg.InstallLocation)
    "package: $($pkg.PackageFullName)"
    foreach ($dep in $pkg.Dependencies) {
        "dependency: $($dep.PackageFullName)"
        $Path += $dep.InstallLocation
    }
}
foreach ($dir in $Path) { if (Test-Path -LiteralPath $dir) { [PeImports]::AddDir($dir) | Out-Null } }

foreach ($dir in $Path) {
    if (-not (Test-Path -LiteralPath $dir)) { "skip (not found): $dir"; continue }
    $files = Get-ChildItem -LiteralPath $dir -Recurse -File -ErrorAction SilentlyContinue | Where-Object { $_.Extension -in '.exe', '.dll' }
    foreach ($f in $files) {
        try { $lines = [PeImports]::Check($f.FullName, [bool]$All) } catch { "== $($f.FullName)  read failed: $($_.Exception.InnerException.Message)"; continue }
        $bad = @($lines | Where-Object { $_ -match '\|(MISSING|DLL NOT LOADED|old-style)' })
        $info = ($lines | Where-Object { $_ -like 'info|*' } | Select-Object -First 1) -replace '^info\|', '' -replace '\|+$', ''
        "== $($f.FullName.Substring($dir.Length).TrimStart('\'))  [$info]  problems: $($bad.Count)"
        foreach ($l in $bad) { $p = $l -split '\|'; "   {0,-6} {1} ! {2}  -> {3}" -f $p[0], $p[1], $p[2], $p[3] }
        if ($All) { foreach ($l in $lines | Where-Object { $_ -like 'sum|*' }) { $p = $l -split '\|'; "   {0} ({1}): {2}" -f $p[1], $p[2], $p[3] } }
    }
}
