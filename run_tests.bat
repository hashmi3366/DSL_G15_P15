@echo off
setlocal
cd /d "%~dp0"

if not exist "run_tests.exe" (
    echo [INFO] run_tests.exe not found. Compiling first...
    call "%~dp0build.bat"
    if errorlevel 1 goto end
)

echo Running Automated Test Suite (154 Test Assertions)...
"%~dp0run_tests.exe"

:end
pause
