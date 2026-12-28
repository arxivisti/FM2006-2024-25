@echo off
rem The viewer examines itself; nothing is shown but this report. It is kept in
rem self_test\ together with four pictures.
rem
rem     self_test.bat        the window stays for 20 seconds, any key closes it
rem     self_test.bat /q     it closes at once
setlocal
cd /d "%~dp0"
start "" /wait /b "%~dp0fm2006_pixel25d_viewer.exe" --self-test self_test
set "CODE=%ERRORLEVEL%"
if /i not "%~1"=="/q" "%SystemRoot%\System32\timeout.exe" /t 20
exit /b %CODE%
