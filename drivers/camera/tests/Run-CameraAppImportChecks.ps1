# Read-only: run Check-ImportList.ps1 (static mode) for the Windows Camera candidates staged next to this script.
# Controls first: the 2025 builds are known to import MFSENSORGROUP!MFCreateCameraControlMonitor (22H2+ only),
# so the check must report exactly that for them; then the 2021 ARM32 candidate.
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$fw = @('Microsoft.VCLibs.140.00', 'Microsoft.NET.Native.Framework.2.2', 'Microsoft.NET.Native.Runtime.2.2', 'Microsoft.UI.Xaml.2.8')
$runs = @(
    @{ Name = 'control: 2025.2505.2.0 ARM64 vs System32'; List = 'imports-2505-arm64.txt'; Dir = 'C:\Windows\System32'; Arch = 'Arm64' },
    @{ Name = 'control: 2025.2501.1.0 ARM32 vs SysArm32'; List = 'imports-2501-arm.txt'; Dir = 'C:\Windows\SysArm32'; Arch = 'Arm' },
    @{ Name = 'candidate: 2021.105.10.0 ARM32 vs SysArm32'; List = 'imports-2021-arm.txt'; Dir = 'C:\Windows\SysArm32'; Arch = 'Arm' }
)
foreach ($r in $runs) {
    "#### $($r.Name)"
    & (Join-Path $here 'Check-ImportList.ps1') -List (Join-Path $here $r.List) -StaticDir $r.Dir -FrameworkArch $r.Arch -Framework $fw
}
