@echo off
setlocal
for /f %%i in ('powershell -NoProfile -Command "Get-Date -Format yyyyMMdd_HHmmss"') do set VER=%%i
set /a V2=1%VER:~4,4%-10000, V3=1%VER:~9,4%-10000, V4=1%VER:~13,2%-100
set VERNUM=%VER:~0,4%,%V2%,%V3%,%V4%
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build mkdir build
del /q build\nic-switch*.exe build\nic-switch*.com 2>nul
rc /nologo /c65001 /dVER_NUM=%VERNUM% /dVER_STR=\"%VER%\" /fo build\app.res res\app.rc || exit /b 1
cl /nologo /EHsc /O2 /utf-8 /DAPP_VER=L\"%VER%\" /Fo:build\ /Fe:build\nic-switch.exe src\main.cpp build\app.res /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTUAC:"level='requireAdministrator' uiAccess='false'" || exit /b 1
if not exist build\con mkdir build\con
rem Console build (nic-switch.com): cmd waits for it, so /? can page and %%ERRORLEVEL%% works. Type "nic-switch" and .com wins over .exe.
cl /nologo /EHsc /O2 /utf-8 /DNIC_CONSOLE /DAPP_VER=L\"%VER%\" /Fo:build\con\ /Fe:build\nic-switch.com src\main.cpp build\app.res /link /SUBSYSTEM:CONSOLE /ENTRY:wWinMainCRTStartup /MANIFEST:EMBED /MANIFESTUAC:"level='asInvoker' uiAccess='false'" || exit /b 1
echo built build\nic-switch.exe + build\nic-switch.com  version %VER%
