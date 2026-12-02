# Read-only: check a list of "dll|function" imports (from drivers/camera/tools/appx_imports.py --list) against
# this Windows build. Prints only problems plus a summary.
#
# Default (live) mode: each DLL is loaded with DONT_RESOLVE_DLL_REFERENCES (no DllMain runs) from System32
# (API-set names resolve too), or from the newest installed copy of each -Framework package, and every
# function is looked up with GetProcAddress. Use it for apps of the same architecture as this PowerShell.
#
# -StaticDir mode (for apps of another architecture, e.g. ARM32 apps on ARM64 Windows, where the ARM32
# PowerShell cannot run because the image has no ARM32 .NET): nothing is loaded for execution. API-set
# names (api-*/ext-*) are mapped to their host DLL by the native loader (the API-set schema is shared by all
# architectures); the host DLL is then read as a file from -StaticDir (e.g. C:\Windows\SysArm32) or from the
# newest -Framework package of -FrameworkArch, and its export table is searched by name / ordinal.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File Check-ImportList.ps1 -List imports.txt `
#       -Framework Microsoft.VCLibs.140.00,Microsoft.UI.Xaml.2.8
#   powershell ... -List imports-arm.txt -StaticDir C:\Windows\SysArm32 -FrameworkArch Arm -Framework ...
param(
    [Parameter(Mandatory = $true)][string]$List,
    [string[]]$Framework = @(),
    [string]$StaticDir = '',
    [string]$FrameworkArch = ''
)
$ErrorActionPreference = 'Stop'
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
public static class ImpCheck {
    [DllImport("kernel32", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern IntPtr LoadLibraryExW(string name, IntPtr file, uint flags);
    [DllImport("kernel32", CharSet = CharSet.Ansi, SetLastError = true)]
    public static extern IntPtr GetProcAddress(IntPtr module, string name);
    [DllImport("kernel32", EntryPoint = "GetProcAddress", SetLastError = true)]
    public static extern IntPtr GetProcAddressOrdinal(IntPtr module, IntPtr ordinal);
    [DllImport("kernel32", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern uint GetModuleFileNameW(IntPtr module, StringBuilder name, uint size);

    public static string ModulePath(IntPtr h) {
        var sb = new StringBuilder(1024);
        GetModuleFileNameW(h, sb, 1024);
        return sb.ToString();
    }

    // Export names plus "#<ordinal>" for every non-empty export slot, read from the file (any architecture).
    public static HashSet<string> Exports(string path) {
        var set = new HashSet<string>(StringComparer.Ordinal);
        byte[] d = File.ReadAllBytes(path);
        int pe = BitConverter.ToInt32(d, 0x3C);
        int nsec = BitConverter.ToUInt16(d, pe + 6);
        int optSize = BitConverter.ToUInt16(d, pe + 20);
        int opt = pe + 24;
        int dd = opt + (BitConverter.ToUInt16(d, opt) == 0x20B ? 112 : 96);
        uint expRva = BitConverter.ToUInt32(d, dd);
        if (expRva == 0) return set;
        int secTab = opt + optSize;
        Func<uint, int> off = rva => {
            for (int i = 0; i < nsec; i++) {
                int s = secTab + 40 * i;
                uint vs = BitConverter.ToUInt32(d, s + 8), va = BitConverter.ToUInt32(d, s + 12);
                uint rs = BitConverter.ToUInt32(d, s + 16), raw = BitConverter.ToUInt32(d, s + 20);
                if (rva >= va && rva < va + Math.Max(vs, rs)) return (int)(rva - va + raw);
            }
            return -1;
        };
        int e = off(expRva);
        uint ordBase = BitConverter.ToUInt32(d, e + 16), nFuncs = BitConverter.ToUInt32(d, e + 20), nNames = BitConverter.ToUInt32(d, e + 24);
        int funcs = off(BitConverter.ToUInt32(d, e + 28)), names = off(BitConverter.ToUInt32(d, e + 32));
        for (uint i = 0; i < nFuncs; i++)
            if (BitConverter.ToUInt32(d, funcs + 4 * (int)i) != 0) set.Add("#" + (ordBase + i));
        for (uint i = 0; i < nNames; i++) {
            int p = off(BitConverter.ToUInt32(d, names + 4 * (int)i));
            int end = p; while (d[end] != 0) end++;
            set.Add(Encoding.ASCII.GetString(d, p, end - p));
        }
        return set;
    }
}
'@
$DONT_RESOLVE = 0x1; $SEARCH_SYSTEM32 = 0x800

$Framework = @($Framework | ForEach-Object { $_ -split ',' } | Where-Object { $_ })  # -File passes "a,b" as one string
$procArch = @{ 'ARM64' = 'Arm64'; 'ARM' = 'Arm'; 'AMD64' = 'X64'; 'x86' = 'X86' }[$env:PROCESSOR_ARCHITECTURE]
if (-not $FrameworkArch) { $FrameworkArch = $procArch }
"process: $env:PROCESSOR_ARCHITECTURE  mode: $(if ($StaticDir) { "static, $StaticDir" } else { 'live' })  framework arch: $FrameworkArch"
# Newest installed folder of each framework package for that architecture (or neutral)
$fwDirs = @()
foreach ($f in $Framework) {
    $p = Get-AppxPackage -Name $f -ErrorAction SilentlyContinue | Where-Object { $_.Architecture -in $FrameworkArch, 'Neutral' } |
        Sort-Object { [version]$_.Version } -Descending | Select-Object -First 1
    if ($p) { $fwDirs += $p.InstallLocation; "framework: $($p.PackageFullName)" } else { "framework: $f NOT INSTALLED" }
}

$byDll = [ordered]@{}
foreach ($line in Get-Content $List) {
    if ($line -notmatch '^([^|]+)\|(.+)$') { continue }
    if (-not $byDll.Contains($Matches[1])) { $byDll[$Matches[1]] = New-Object System.Collections.ArrayList }
    [void]$byDll[$Matches[1]].Add($Matches[2])
}
$total = 0; $missing = 0; $dllMissing = 0
foreach ($dll in $byDll.Keys) {
    $funcs = $byDll[$dll]
    $total += $funcs.Count
    if ($StaticDir) {
        $hostName = $dll
        if ($dll -match '^(api|ext)-') {
            $h = [ImpCheck]::LoadLibraryExW($dll, [IntPtr]::Zero, $DONT_RESOLVE -bor $SEARCH_SYSTEM32)
            if ($h -eq [IntPtr]::Zero) {  # host not loadable in this process's architecture: map it as a data file instead
                $h = [ImpCheck]::LoadLibraryExW($dll, [IntPtr]::Zero, 0x2 -bor 0x20 -bor $SEARCH_SYSTEM32)  # AS_DATAFILE | AS_IMAGE_RESOURCE
            }
            # Data-file handles carry tag bits in the low 2 bits; GetModuleFileName needs the plain base.
            $hostName = if ($h -ne [IntPtr]::Zero) { Split-Path -Leaf ([ImpCheck]::ModulePath([IntPtr]($h.ToInt64() -band -4))) } else { '' }
        }
        $path = $null
        if ($hostName) {
            foreach ($d in @($StaticDir) + $fwDirs) {
                $cand = Join-Path $d $hostName
                if (Test-Path -LiteralPath $cand) { $path = $cand; break }
            }
        }
        if (-not $path) {
            $dllMissing++; $missing += $funcs.Count
            "DLL NOT FOUND  $dll  (host '$hostName', $($funcs.Count) imports)"
            continue
        }
        $exp = [ImpCheck]::Exports($path)
        foreach ($fn in $funcs) { if (-not $exp.Contains($fn)) { $missing++; "MISSING  $dll ! $fn   (searched $path)" } }
        continue
    }
    $h = [ImpCheck]::LoadLibraryExW($dll, [IntPtr]::Zero, $DONT_RESOLVE -bor $SEARCH_SYSTEM32)
    $where = 'System32'
    if ($h -eq [IntPtr]::Zero) {
        foreach ($d in $fwDirs) {
            $cand = Join-Path $d $dll
            if (Test-Path $cand) { $h = [ImpCheck]::LoadLibraryExW($cand, [IntPtr]::Zero, $DONT_RESOLVE); $where = $d; break }
        }
    }
    if ($h -eq [IntPtr]::Zero) {
        $dllMissing++; $missing += $funcs.Count
        "DLL NOT FOUND  $dll  ($($funcs.Count) imports)  err=$([Runtime.InteropServices.Marshal]::GetLastWin32Error())"
        continue
    }
    foreach ($fn in $funcs) {
        $addr = if ($fn -match '^#(\d+)$') { [ImpCheck]::GetProcAddressOrdinal($h, [IntPtr][int]$Matches[1]) } else { [ImpCheck]::GetProcAddress($h, $fn) }
        if ($addr -eq [IntPtr]::Zero) { $missing++; "MISSING  $dll ! $fn   (loaded from $where)" }
    }
}
"summary: $($byDll.Count) DLLs, $total imports, $missing missing, $dllMissing DLLs not found  (Windows $([Environment]::OSVersion.Version))"
