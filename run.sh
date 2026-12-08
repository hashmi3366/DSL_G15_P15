#!/bin/bash
# ==============================================================================
#  Air University - CS 216L Data Structures Lab - P15 Run Script (Linux/macOS)
#  Group 15 | BSCS-3-B
# ==============================================================================
#  Usage:
#    chmod +x run.sh
#    ./run.sh           # Run interactive menu
#    ./run.sh --demo    # Run demo mode
#    ./run.sh --tests   # Run test suite
# ==============================================================================

set -e

TARGET="./bank_system"
TEST_TARGET="./run_tests"

# Build if binary doesn't exist
if [ ! -f "${TARGET}" ]; then
  echo "Binary not found. Building first..."
  ./build.sh
fi

case "${1}" in
  --demo)
    echo "Running demo mode..."
    ${TARGET} --demo
    ;;
  --tests)
    if [ ! -f "${TEST_TARGET}" ]; then
      ./build.sh
    fi
    ${TEST_TARGET}
    ;;
  *)
    ${TARGET}
    ;;
esac
