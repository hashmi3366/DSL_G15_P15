# ==============================================================================
#  Air University, Islamabad - CS 216L Data Structures Lab Semester Project
#  Project P15: Bank Transaction System with Fraud Detection (Group 15)
#  Standard Portable Makefile (Compliant with Linux, macOS, and Windows Lab PCs)
# ==============================================================================

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude

SRCS = src/main.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp
TEST_SRCS = tests/test_suite.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp
GEN_SRCS = data/generate_dataset.cpp

ifeq ($(OS),Windows_NT)
    TARGET = bank_system.exe
    TEST_TARGET = run_tests.exe
    GEN_TARGET = data/generate_dataset.exe
    RM = del /Q /F
else
    TARGET = bank_system
    TEST_TARGET = run_tests
    GEN_TARGET = data/generate_dataset
    RM = rm -f
endif

HDRS = $(wildcard include/*.h)

all: $(TARGET) $(GEN_TARGET) $(TEST_TARGET)

# Headers are listed too, so editing a .h file triggers a rebuild
$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

$(GEN_TARGET): $(GEN_SRCS)
	$(CXX) $(CXXFLAGS) $(GEN_SRCS) -o $(GEN_TARGET)

$(TEST_TARGET): $(TEST_SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) $(TEST_SRCS) -o $(TEST_TARGET)

# On Windows (cmd.exe) paths to run or delete must use backslashes
test: $(TEST_TARGET)
ifeq ($(OS),Windows_NT)
	.\$(TEST_TARGET)
else
	./$(TEST_TARGET)
endif

generate: $(GEN_TARGET)
ifeq ($(OS),Windows_NT)
	$(subst /,\,$(GEN_TARGET))
else
	./$(GEN_TARGET)
endif

clean:
ifeq ($(OS),Windows_NT)
	-$(RM) $(subst /,\,$(TARGET) $(GEN_TARGET) $(TEST_TARGET))
else
	$(RM) $(TARGET) $(GEN_TARGET) $(TEST_TARGET)
endif

.PHONY: all test generate clean
