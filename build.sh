#!/bin/bash
# ==============================================================================
#  Air University - CS 216L Data Structures Lab - P15 Build Script (Linux/macOS)
#  Group 15 | BSCS-3-B | Portable Lab PC Build Script
# ==============================================================================
#  Usage:
#    chmod +x build.sh
#    ./build.sh               # Build all targets
#    ./build.sh tests         # Build and run tests
#    ./build.sh clean         # Clean compiled files
#
#  Requires: g++ with C++17 support (g++ 9+ recommended, tested on g++ 13)
#  Compile from project root: ./build.sh
# ==============================================================================

set -e

CXX=${CXX:-g++}
CXXFLAGS="-std=c++17 -Wall -Wextra -Iinclude"

SRCS="src/main.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp"
TEST_SRCS="tests/test_suite.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp"
GEN_SRCS="data/generate_dataset.cpp"

TARGET="bank_system"
TEST_TARGET="run_tests"
GEN_TARGET="data/generate_dataset"

echo "================================================================="
echo " Air University - CS 216L Data Structures Lab Semester Project"
echo " Building P15: Bank Transaction System with Fraud Detection"
echo "================================================================="

case "${1}" in
  clean)
    echo "Cleaning compiled files..."
    rm -f "${TARGET}" "${TEST_TARGET}" "${GEN_TARGET}"
    echo "Clean complete."
    ;;
  tests)
    echo "[1/2] Compiling Main Application..."
    ${CXX} ${CXXFLAGS} ${SRCS} -o "${TARGET}" && echo "      OK: ${TARGET}"
    echo "[2/2] Compiling & Running Test Suite..."
    ${CXX} ${CXXFLAGS} ${TEST_SRCS} -o "${TEST_TARGET}" && echo "      OK: ${TEST_TARGET}"
    echo ""
    ./"${TEST_TARGET}"
    ;;
  *)
    echo "[1/3] Compiling Main Application..."
    ${CXX} ${CXXFLAGS} ${SRCS} -o "${TARGET}" && echo "      Successfully compiled ${TARGET}!"
    echo "[2/3] Compiling Dataset Generator..."
    ${CXX} ${CXXFLAGS} ${GEN_SRCS} -o "${GEN_TARGET}" && echo "      Successfully compiled ${GEN_TARGET}!"
    echo "[3/3] Compiling Automated Test Suite..."
    ${CXX} ${CXXFLAGS} ${TEST_SRCS} -o "${TEST_TARGET}" && echo "      Successfully compiled ${TEST_TARGET}!"
    echo "================================================================="
    echo " BUILD COMPLETE! All executables are ready."
    echo "   Run ./${TARGET}         for the interactive banking menu"
    echo "   Run ./${TARGET} --demo  for automated demo mode"
    echo "   Run ./${TEST_TARGET}    to run automated test assertions"
    echo "   Run ${GEN_TARGET}       to regenerate the dataset"
    echo "================================================================="
    ;;
esac
