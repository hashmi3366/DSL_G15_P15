@echo off
setlocal
cd /d "%~dp0"

echo Building Bank Transaction System...
call "%~dp0build.bat"
if errorlevel 1 goto end

echo Launching Bank Transaction System...
"%~dp0bank_system.exe"

:end
pause
