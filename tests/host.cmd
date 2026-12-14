@echo off
setlocal
pushd "%~dp0.."
if not exist build-host mkdir build-host
if not defined VCToolsInstallDir call "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W4 /std:c++20 /D_CRT_SECURE_NO_WARNINGS /I main tests\host.cpp /Fo:build-host\host.obj /Fe:build-host\host.exe
if errorlevel 1 exit /b 1
build-host\host.exe build-host\vectors.iq
if errorlevel 1 exit /b 1
python tests\verify.py
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W4 /std:c++20 /D_CRT_SECURE_NO_WARNINGS /DRASTAR_CAPTURE_TIMING=1 /I main tests\host.cpp /Fo:build-host\capture.obj /Fe:build-host\capture.exe
if errorlevel 1 exit /b 1
build-host\capture.exe build-host\capture.iq
if errorlevel 1 exit /b 1
python tests\verify.py --capture
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W4 /std:c++20 /I main /I phone\main tests\phone.cpp /Fo:build-host\phone.obj /Fe:build-host\phone.exe
if errorlevel 1 exit /b 1
build-host\phone.exe
exit /b %errorlevel%
