@echo off
setlocal
cd /d "%~dp0"

if not exist "bank_system.exe" (
    echo [INFO] bank_system.exe not found. Compiling first...
    call "%~dp0build.bat"
    if errorlevel 1 goto end
)

echo Launching Bank Transaction System in Automated Demo Mode...
"%~dp0bank_system.exe" --demo

:end
pause
