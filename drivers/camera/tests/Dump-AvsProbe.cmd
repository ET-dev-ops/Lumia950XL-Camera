@echo off
setlocal
cd /d "%~dp0"
set LOG=%~dp0avs-probe-dump.log
call :Run > "%LOG%" 2>&1
type "%LOG%"
echo.
echo Saved to %LOG%
pause
exit /b 0

:Run
echo Lumia 950 XL v0.5.2 AVStream probe + cmd 0x0E from open + cmd 0x12/0x15 AEC sensor info + CSI/session streaming telemetry + cmd 0x0E future resolution + cmd 0x1A zeros + cmd 0x16 tail (ARM64 layout) + 0x15/0x16 gated on 0x3C SET + cmd 0x10/0x16/0x17 CAMIF + frame format + cmd 0x11 channel table + chromatix + CSI clock-mux + FD power-up + MMU1/VFE/FD diagnostic - log dump (read-only)
echo Open the Camera app first, wait a few seconds, close it, then run this.
echo.
tools\devcon.exe status "@DISPLAY\QCOM_AVSTREAM_8994\*"
tools\devcon.exe status "ACPI\QCOM2434"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Services\Lumia950XLSensor\Parameters" /v AvsProbeArmed
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "PixelOrder"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "PowerHeld"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "IspClock"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Ispif"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Csi1"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Mux"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Mmu1"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "VfeDomain"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "FdPower"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "FdGdsc"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "FdClk"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "FrameFormat"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Avs"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Csi"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Session"
exit /b 0
