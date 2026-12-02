@echo off
setlocal
cd /d "%~dp0"
set LOG=%~dp0camtrace-disable.log
call :Run > "%LOG%" 2>&1
type "%LOG%"
echo.
echo Saved to %LOG%
pause
exit /b 0

:Run
echo Lumia 950 XL camera trace cleanup (undoes Enable-CamTrace.cmd)
echo.
logman.exe stop LumiaCam -ets >nul 2>&1
logman.exe delete "autosession\LumiaCam"
reg.exe delete "HKLM\SYSTEM\CurrentControlSet\Services\qccamavs\Tracing" /v TraceEnable /f
reg.exe delete "HKLM\SYSTEM\ControlSet001\Control\Session Manager\Debug Print Filter" /v IHVSTREAMING /f
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Services\Lumia950XLSensor\Parameters" /v CamTraceCreatedAvsKey
if not errorlevel 1 (
  echo Removing the qccamavs key that Enable-CamTrace.cmd created.
  reg.exe delete "HKLM\SYSTEM\CurrentControlSet\Services\qccamavs" /f
  reg.exe delete "HKLM\SYSTEM\CurrentControlSet\Services\Lumia950XLSensor\Parameters" /v CamTraceCreatedAvsKey /f
)
echo Done. If camtrace-enable.log showed an older IHVSTREAMING value, re-add it by hand.
exit /b 0
