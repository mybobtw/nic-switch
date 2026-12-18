@echo off
setlocal
for /f %%i in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd_HHmmss"') do set VER=%%i
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
rc /nologo /fo build\app.res res\app.rc || exit /b 1
cl /nologo /EHsc /O2 /utf-8 /DAPP_VER=L\"%VER%\" /Fo:build\ /Fe:build\nic-switch_%VER%.exe src\main.cpp build\app.res /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'" || exit /b 1
echo built build\nic-switch_%VER%.exe
