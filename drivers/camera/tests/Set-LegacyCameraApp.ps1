# Windows Camera for Windows 11 21H2 (build 22000) test phones. Dry run unless -Apply or -Rollback.
#
# Why: every Windows Camera build from 2025 on (2025.2501 ... 2026.2608) has a normal import of
# MFSENSORGROUP.dll!MFCreateCameraControlMonitor, which exists only on Windows 11 22H2 (22621) and later, so on
# 22000 the app fails with 0xA00F429F<WindowShowFailed> (0x8007007F) whatever the camera driver does.
# Windows Camera 2021.105.10.0 (ARM32, Microsoft-signed, from the Store CDN) resolves all 493 imports on 22000
# (testing/logs/cameraapp-2505/check-camera-candidates-on-22000.txt).
#
# This is app configuration for one phone. It does not touch the camera driver. On 22H2 and later it does nothing:
# there the current Store app has the APIs it needs.
#
#   -Apply                  install the 2021 bundle over the current Camera app for this user
#                           (Add-AppxPackage -ForceUpdateFromAnyVersion), recording the previous state first
#   -BlockStoreAutoUpdate   with -Apply: set policy HKLM\SOFTWARE\Policies\Microsoft\WindowsStore AutoDownload=2
#                           (no automatic Store app updates, all apps), so the Store does not put 2026 back
#   -Rollback               remove the policy value if this script set it, then ask the Store to update apps
#                           (the Store reinstalls the current Camera app)
param(
    [string]$Bundle = (Join-Path $PSScriptRoot 'Microsoft.WindowsCamera_2021.105.10.0_neutral_~_8wekyb3d8bbwe.appxbundle'),
    [string]$ExpectedSha256 = 'D9A61DECCAC4B98402B1E5101713E10ECA880E1D622694C2931DC76D2C900373',
    [string]$StateFile = (Join-Path $PSScriptRoot 'legacy-camera-app-state.json'),
    [switch]$Apply,
    [switch]$BlockStoreAutoUpdate,
    [switch]$Rollback,
    [switch]$Force
)
$ErrorActionPreference = 'Stop'
$family = 'Microsoft.WindowsCamera'
$policyKey = 'HKLM:\SOFTWARE\Policies\Microsoft\WindowsStore'
$build = [Environment]::OSVersion.Version.Build
$mode = if ($Rollback) { 'ROLLBACK' } elseif ($Apply) { 'APPLY' } else { 'DRY RUN (no changes)' }
"== Set-LegacyCameraApp  mode: $mode  Windows build $build"

function Get-PolicyValue {
    if (-not (Test-Path $policyKey)) { return @{ KeyExists = $false; Value = $null } }
    $v = (Get-ItemProperty $policyKey -ErrorAction SilentlyContinue).AutoDownload
    return @{ KeyExists = $true; Value = $v }
}
function Show-Camera {
    Get-AppxPackage -Name $family | ForEach-Object { "camera app: $($_.PackageFullName)  status=$($_.Status)" }
}

if ($Rollback) {
    if (-not (Test-Path $StateFile)) { throw "no state file ${StateFile}: nothing recorded by -Apply" }
    $state = Get-Content $StateFile -Raw | ConvertFrom-Json
    "recorded before -Apply: camera=$($state.previous_package)  policy key existed=$($state.policy_key_existed)  AutoDownload=$($state.policy_autodownload)"
    if ($state.policy_set_by_script) {
        if ($null -eq $state.policy_autodownload) { Remove-ItemProperty $policyKey -Name AutoDownload -ErrorAction SilentlyContinue; 'removed policy value AutoDownload' }
        else { Set-ItemProperty $policyKey -Name AutoDownload -Value ([int]$state.policy_autodownload) -Type DWord; "restored policy AutoDownload=$($state.policy_autodownload)" }
        if (-not $state.policy_key_existed -and (Test-Path $policyKey) -and -not (Get-Item $policyKey).Property) { Remove-Item $policyKey; 'removed empty policy key' }
    } else { 'policy was not changed by this script; left as is' }
    'asking the Store to scan for app updates (it reinstalls the current Camera app)'
    try {
        Get-CimInstance -Namespace 'root\cimv2\mdm\dmmap' -ClassName 'MDM_EnterpriseModernAppManagement_AppManagement01' |
            Invoke-CimMethod -MethodName UpdateScanMethod | Out-Null
        'update scan requested'
    } catch { "update scan request failed ($($_.Exception.Message)); open Microsoft Store > Library > Get updates instead" }
    Show-Camera
    return
}

if ($build -ge 22621 -and -not $Force) {
    "Windows build $build is 22H2 or later: the current Store Camera app has MFCreateCameraControlMonitor. Nothing to do."
    Show-Camera
    return
}

# --- checks (all modes) ---
if (-not (Test-Path -LiteralPath $Bundle)) { throw "bundle not found: $Bundle" }
$sha = (Get-FileHash -LiteralPath $Bundle -Algorithm SHA256).Hash
"bundle: $Bundle"
"  SHA-256 $sha  $(if ($sha -eq $ExpectedSha256) { 'matches' } else { 'DOES NOT MATCH ' + $ExpectedSha256 })"
$sig = Get-AuthenticodeSignature -LiteralPath $Bundle
"  signature: $($sig.Status)  $($sig.SignerCertificate.Subject)"
$ok = ($sha -eq $ExpectedSha256) -and ($sig.Status -eq 'Valid') -and ($sig.SignerCertificate.Subject -like 'CN=Microsoft Corporation,*')

# Manifest of the ARM package inside the bundle: identity and dependencies
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$zip = [IO.Compression.ZipFile]::OpenRead($Bundle)
try {
    [xml]$bm = (New-Object IO.StreamReader($zip.GetEntry('AppxMetadata/AppxBundleManifest.xml').Open())).ReadToEnd()
    $entry = $bm.Bundle.Packages.Package | Where-Object { $_.Type -eq 'application' -and $_.Architecture -eq 'arm' } | Select-Object -First 1
    $ms = New-Object IO.MemoryStream; $zip.GetEntry($entry.FileName).Open().CopyTo($ms); $ms.Position = 0
    $inner = New-Object IO.Compression.ZipArchive($ms)
    [xml]$am = (New-Object IO.StreamReader($inner.GetEntry('AppxManifest.xml').Open())).ReadToEnd()
} finally { $zip.Dispose() }
"  package: $($am.Package.Identity.Name) $($am.Package.Identity.Version) $($am.Package.Identity.ProcessorArchitecture)"
foreach ($d in $am.Package.Dependencies.PackageDependency) {
    $have = Get-AppxPackage -Name $d.Name | Where-Object { $_.Architecture -eq 'Arm' -and [version]$_.Version -ge [version]$d.MinVersion } |
        Sort-Object { [version]$_.Version } -Descending | Select-Object -First 1
    "  dependency $($d.Name) >= $($d.MinVersion): $(if ($have) { 'OK ' + $have.Version } else { 'MISSING' })"
    if (-not $have) { $ok = $false }
}
$cur = Get-AppxPackage -Name $family | Select-Object -First 1
Show-Camera
$pol = Get-PolicyValue
"store policy: key exists=$($pol.KeyExists)  AutoDownload=$($pol.Value)"
if (-not $ok) { throw 'checks failed; nothing changed' }

if (-not $Apply) {
    'dry run: would install the bundle over the current Camera app (Add-AppxPackage -ForceUpdateFromAnyVersion)'
    if ($BlockStoreAutoUpdate) { 'dry run: would set policy AutoDownload=2 (Store app auto-updates off, all apps)' }
    "dry run: would record the previous state in $StateFile"
    return
}

# --- apply ---
if (-not (Test-Path $StateFile)) {
    [ordered]@{
        recorded = (Get-Date).ToString('s'); build = $build
        previous_package = $cur.PackageFullName
        policy_key_existed = $pol.KeyExists; policy_autodownload = $pol.Value; policy_set_by_script = $false
    } | ConvertTo-Json | Set-Content -Path $StateFile -Encoding UTF8
    "recorded previous state in $StateFile"
} else { "state file already exists, kept: $StateFile" }

Add-AppxPackage -Path $Bundle -ForceUpdateFromAnyVersion -ForceApplicationShutdown
'Add-AppxPackage done'

if ($BlockStoreAutoUpdate) {
    if (-not (Test-Path $policyKey)) { New-Item -Path $policyKey -Force | Out-Null }
    Set-ItemProperty $policyKey -Name AutoDownload -Value 2 -Type DWord
    $state = Get-Content $StateFile -Raw | ConvertFrom-Json
    $state.policy_set_by_script = $true
    $state | ConvertTo-Json | Set-Content -Path $StateFile -Encoding UTF8
    'set policy AutoDownload=2 (Store app auto-updates off)'
}
Show-Camera
