@echo off
setlocal
cd /d "%~dp0"

echo =================================================================
echo  Air University - CS 216L Data Structures Lab Semester Project
echo  Compiling P15: Bank Transaction System with Fraud Detection
echo =================================================================

echo [1/3] Compiling Main Application (bank_system.exe)...
g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp -o bank_system.exe
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to compile bank_system.exe
    pause
    exit /b %ERRORLEVEL%
)
echo       Successfully compiled bank_system.exe!

echo [2/3] Compiling Dataset Generator (data/generate_dataset.exe)...
g++ -std=c++17 -Wall -Wextra data/generate_dataset.cpp -o data/generate_dataset.exe
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to compile generate_dataset.exe
    pause
    exit /b %ERRORLEVEL%
)
echo       Successfully compiled data/generate_dataset.exe!

echo [3/3] Compiling Automated Test Suite (run_tests.exe)...
g++ -std=c++17 -Wall -Wextra -Iinclude tests/test_suite.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp -o run_tests.exe
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to compile run_tests.exe
    pause
    exit /b %ERRORLEVEL%
)
echo       Successfully compiled run_tests.exe!

echo =================================================================
echo  BUILD COMPLETE! All executables are ready.
echo  - Run .\bank_system.exe for interactive banking menu
echo  - Run .\bank_system.exe --demo for automated demo mode
echo  - Run .\run_tests.exe to run 154 automated test assertions
echo =================================================================
