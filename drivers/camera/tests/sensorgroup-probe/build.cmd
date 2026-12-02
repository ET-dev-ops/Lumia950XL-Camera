@echo off
rem Builds SensorGroupProbe.exe for ARM64 (static CRT) into drivers\camera\build\sensorgroup-probe.
setlocal
set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat"
set "SRC=%~dp0SensorGroupProbe.cpp"
set "OUT=%~dp0..\..\build\sensorgroup-probe"
if not exist "%OUT%" mkdir "%OUT%"
call "%VCVARS%" x64_arm64 >nul || exit /b 1
cl /nologo /EHsc /W4 /O2 /MT /DUNICODE /D_UNICODE /Fo"%OUT%\\" /Fe"%OUT%\SensorGroupProbe.exe" "%SRC%" /link /SUBSYSTEM:CONSOLE || exit /b 1
echo built %OUT%\SensorGroupProbe.exe
