@echo off
setlocal
cd /d "%~dp0"
set LOG=%~dp0camtrace-enable.log
call :Run > "%LOG%" 2>&1
type "%LOG%"
echo.
echo Saved to %LOG%
echo.
echo NEXT: reboot the phone, wait about one minute after the desktop appears,
echo then run Collect-CamTrace.cmd as administrator.
pause
exit /b 0

:Run
echo Lumia 950 XL camera trace setup (Qualcomm AVStream + ISP built-in ETW text logging)
echo.
echo This changes (undo with Disable-CamTrace.cmd):
echo   HKLM\SYSTEM\CurrentControlSet\Services\qccamavs\Tracing  TraceEnable = 1
echo   HKLM\SYSTEM\ControlSet001\Control\Session Manager\Debug Print Filter  IHVSTREAMING = 0x3FFF
echo   boot trace session autosession\LumiaCam (removed again by Collect-CamTrace.cmd)
echo   one-shot sensor probe arm (Lumia950XLSensor\Parameters\AvsProbeArmed = 1)
echo No driver, boot, or signing setting is changed.
echo.
reg.exe query "HKLM\SYSTEM\Select" /v Current
echo --- Existing qccamavs service key (before) ---
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Services\qccamavs"
if errorlevel 1 (
  echo NOTE: no qccamavs key existed. Recording that so Disable-CamTrace.cmd removes it again.
  reg.exe add "HKLM\SYSTEM\CurrentControlSet\Services\Lumia950XLSensor\Parameters" /v CamTraceCreatedAvsKey /t REG_DWORD /d 1 /f
)
echo --- Existing IHVSTREAMING filter value (before) ---
reg.exe query "HKLM\SYSTEM\ControlSet001\Control\Session Manager\Debug Print Filter" /v IHVSTREAMING
echo.
reg.exe add "HKLM\SYSTEM\CurrentControlSet\Services\qccamavs\Tracing" /v TraceEnable /t REG_DWORD /d 1 /f
reg.exe add "HKLM\SYSTEM\ControlSet001\Control\Session Manager\Debug Print Filter" /v IHVSTREAMING /t REG_DWORD /d 0x3fff /f
echo.
rem Providers: AVStream (qccamavs8994) and ISP (qccamisp8994), all keywords, all levels.
> "%~dp0camtrace-providers.txt" echo {E0141511-4523-463E-9709-B1A6FADBCBFB} 0xffffffffffffffff 0xff
>> "%~dp0camtrace-providers.txt" echo {62774A98-5C63-43E1-8B13-3C5E8958E414} 0xffffffffffffffff 0xff
type "%~dp0camtrace-providers.txt"
logman.exe delete "autosession\LumiaCam" >nul 2>&1
if exist "%~dp0camtrace-boot.etl" del /q "%~dp0camtrace-boot.etl"
logman.exe create trace "autosession\LumiaCam" -o "%~dp0camtrace-boot.etl" -pf "%~dp0camtrace-providers.txt"
logman.exe query "autosession\LumiaCam"
echo.
reg.exe add "HKLM\SYSTEM\CurrentControlSet\Services\Lumia950XLSensor\Parameters" /v AvsProbeArmed /t REG_DWORD /d 1 /f
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Services\Lumia950XLSensor\Parameters" /v AvsProbeArmed
exit /b 0
