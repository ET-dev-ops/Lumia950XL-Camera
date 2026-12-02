@echo off
setlocal
cd /d "%~dp0"
set LOG=%~dp0camtrace-collect.log
call :Run > "%LOG%" 2>&1
type "%LOG%"
echo.
echo Saved to %LOG%
echo Copy camtrace-boot.etl, camtrace-restart.etl and camtrace-collect.log to the PC.
pause
exit /b 0

:Run
echo Lumia 950 XL camera trace collection
echo.
echo --- Stop the boot session (captures the first AVStream attempt after boot) ---
logman.exe stop LumiaCam -ets
logman.exe delete "autosession\LumiaCam"
echo.
echo --- Second capture: restart AVStream once while tracing ---
if exist "%~dp0camtrace-restart.etl" del /q "%~dp0camtrace-restart.etl"
logman.exe start LumiaCamRestart -o "%~dp0camtrace-restart.etl" -pf "%~dp0camtrace-providers.txt" -ets
tools\devcon.exe restart "@DISPLAY\QCOM_AVSTREAM_8994\*"
ping -n 16 127.0.0.1 >nul
logman.exe stop LumiaCamRestart -ets
echo.
dir "%~dp0camtrace-*.etl"
echo.
echo --- Sensor probe state ---
tools\devcon.exe status "@DISPLAY\QCOM_AVSTREAM_8994\*"
tools\devcon.exe status "ACPI\QCOM2434"
tools\devcon.exe status "ACPI\QCOM2432"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Services\Lumia950XLSensor\Parameters" /v AvsProbeArmed
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Avs"
exit /b 0
