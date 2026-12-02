@echo off
setlocal
cd /d "%~dp0"
set LOG=%~dp0stage2-sensor-install.log
call :Run > "%LOG%" 2>&1
type "%LOG%"
echo.
echo Review %LOG%. No reboot or boot-setting change was forced.
pause
exit /b %ERRORLEVEL%

:Run
echo Lumia 950 XL sensor driver v0.5.2 - CMD 0x0E SERVED FROM OPEN (AEC BRACKETING) + CMD 0x12 W10M SENSOR-INFO BLOCK + CMD 0x15 PIXEL CLOCKS (AEC) + AVS 0x02/0x03 REAL STREAMING (CSID0+CSIPHY0 PER W10M, SENSOR STREAM-ON, SESSION POWER) + CMD 0x0E FUTURE SENSOR RESOLUTION (ZOOM/FOV) + CMD 0x1A (CHANNEL GAIN) + CMD 0x16 TAIL ARM64 LAYOUT (ROLLOFF SCALE) + CMD 0x15/0x16 ZERO UNTIL 0x3C SET (W10M OPEN STATE) + CMD 0x16 CROP/SCALE (OUTPUT CLAMP) + CMD 0x15 FRAME INTERVAL + CMD 0x10/0x16/0x17 (OPERATION + CAMIF) + READ-ONLY SMIA++ FRAME FORMAT + CMD 0x11 CSI CHANNEL TABLE (VFE PIX FREQUENCY) + CMD 0x3C PREVIEW REQUEST + FD DOMAIN POWER-UP (MMU6 FIX) + DIAGNOSTICS + AVSTREAM CONTRACT PROBE + W10M CHROMATIX + W10M CSI CLOCK-MUX AT OPEN/CLOSE + ISP CLOCKS + READ-ONLY CLOCK/ISPIF/MUX PROBE
echo Keeps the v0.3.0 rear stream test (identity-gated sensor writes, ~0.5 s stream).
echo NEW: arms a ONE-SHOT probe that exposes the rear sensor interface to the running
echo Qualcomm AVStream driver and records every sensor command it sends. The probe
echo answers with canned data. v0.4.11: sensor open/close also send the Windows 10
echo Mobile CSI clock-mux platform calls (the platform driver does the writes). The arm flag is cleared and
echo flushed by the driver before the interface appears, so if anything crashes the
echo next boot comes up with the probe disabled.
echo.
net session >nul 2>&1
if errorlevel 1 (
    echo ERROR: Run from an elevated administrator command prompt.
    exit /b 5
)
if not exist "Lumia950XLSensor.inf" exit /b 2
if not exist "tools\devcon.exe" exit /b 2

certutil.exe -addstore -f TrustedPublisher "Lumia950XLCamera-Test.cer"
if errorlevel 1 exit /b 10
certutil.exe -addstore -f Root "Lumia950XLCamera-Test.cer"
if errorlevel 1 exit /b 11

pnputil.exe /add-driver "Lumia950XLSensor.inf" /install
set PNP_RC=%ERRORLEVEL%
if not "%PNP_RC%"=="0" (
    echo pnputil returned %PNP_RC%. A non-zero code here usually means the device
    echo was already up-to-date ^(0 packages added^) or a reboot is pending, not a
    echo real failure. Continuing to the read-only status and registry dump.
)

echo Forcing the staged driver onto the sensor nodes (pnputil /install will not
echo replace an already-bound driver, so a version bump alone does not rebind)...
tools\devcon.exe updateni Lumia950XLSensor.inf "ACPI\QCOM2439"
tools\devcon.exe updateni Lumia950XLSensor.inf "ACPI\QCOM2436"
echo.
echo === AVS probe: arming (one-shot) BEFORE the rear rebind ===
echo (log 21: a separate "devcon restart ACPI\QCOM2434" was deferred to reboot, so the
echo  arm is now consumed by the updateni rebind, which does restart the node)
reg.exe add "HKLM\SYSTEM\CurrentControlSet\Services\Lumia950XLSensor\Parameters" /v AvsProbeArmed /t REG_DWORD /d 1 /f
tools\devcon.exe updateni Lumia950XLSensor.inf "ACPI\QCOM2434"
echo Driver nodes for the rear sensor (confirms which DriverVer is active):
tools\devcon.exe drivernodes "ACPI\QCOM2434"
ping -n 4 127.0.0.1 >nul
echo Arm flag after restart (driver sets it back to 0 when consumed):
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Services\Lumia950XLSensor\Parameters" /v AvsProbeArmed
echo Restarting the Qualcomm AVStream device so it re-runs sensor detection...
tools\devcon.exe restart "@DISPLAY\QCOM_AVSTREAM_8994\*"
ping -n 9 127.0.0.1 >nul
tools\devcon.exe status "@DISPLAY\QCOM_AVSTREAM_8994\*"

tools\devcon.exe status ACPI\QCOM245E
tools\devcon.exe resources ACPI\QCOM245E
sc.exe query qcCameraPlatform
tools\devcon.exe status ACPI\QCOM240E
sc.exe query qci2c

tools\devcon.exe status ACPI\QCOM2434
tools\devcon.exe status ACPI\QCOM2439
tools\devcon.exe status ACPI\QCOM2436
sc.exe query Lumia950XLSensor

echo Detection registry values, if created:
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "ModelId"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "ModelId"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "ModelId"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Status"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "Status"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "Status"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "PlatformStatus"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "PlatformStatus"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "PlatformStatus"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "PlatformStage"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "PlatformStage"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "PlatformStage"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "PlatformQueryFlags"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "PlatformQueryFlags"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "PlatformQueryFlags"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "LastCciStatus"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "LastCciStatus"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "LastCciStatus"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "CciAttempts"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "CciAttempts"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "CciAttempts"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Comp"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "Comp"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "Comp"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "PowerActivateStatus"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "PowerActivateStatus"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "PowerActivateStatus"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Conn"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "Conn"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "Conn"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Gpio"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "Gpio"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "Gpio"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Rail"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "Rail"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "Rail"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Ps0"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "Ps0"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "Ps0"
echo MMCC read-only probe (CBCR bit0=enable, bit31=CLK_OFF); mclk0 + CCI clocks:
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Mclk"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "Mclk"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "Mclk"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Cbcr"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2439" /s /f "Cbcr"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2436" /s /f "Cbcr"
echo TLMM pinmux probe, rear node (Cfg FUNC_SEL = bits[5:2]; GPIO13 mclk0 / 17-18 cci0 expect 1):
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Tlmm"
echo Pad samples (ones out of 256: MCLK toggling = mixed; idle I2C with pull-ups = 256):
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Ones"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "FoundCci"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Scan"
echo SMIA++ identity of the device that answered (16-bit register addressing):
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Revision"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Manufacturer"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "SmiaVersion"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "SensorModelId"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "SensorFirmware"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "SerialNumber"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "IdReg"
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "ModelIdReread"
echo CCI bus survey, both masters. Value = master*0x1000000 + addr*0x10000 + reg0 byte:
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Survey"
echo STREAM TEST (stage: 1 gate failed, 2 init written, 3 mode written, 4 streaming, 5 stopped OK, 6 write failed).
echo Success = StreamFrame0..9 values change while streaming:
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Stream"
echo.
echo === AVS CONTRACT PROBE ===
echo AvsProbeActive=1 means the interface was exposed. AvsGetFnTableCount ^> 0 means
echo AVStream opened us. AvsLog holds up to 128 calls (68 bytes each: seq, cmd, inLen,
echo outLen, status, retLen, irql/flags, first 40 input bytes).
reg.exe query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434" /s /f "Avs"
echo Run Dump-AvsProbe.cmd again after opening the Camera app.

echo.
echo Stage 2 commands completed (pnputil rc=%PNP_RC%). Camera capture is not implemented.
echo Preserve this log and any WinDbg output.
exit /b 0
