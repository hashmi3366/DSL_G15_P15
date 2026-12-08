#include <iostream>
#include <string>

#if __has_include("../include/BankSystem.h")
#include "../include/BankSystem.h"
#elif __has_include("include/BankSystem.h")
#include "include/BankSystem.h"
#else
#include "BankSystem.h"
#endif

int main(int argc, char* argv[]) {
    std::cout << "=================================================================\n";
    std::cout << "       AIR UNIVERSITY - CS 216L DATA STRUCTURES LAB             \n";
    std::cout << "               SEMESTER PROJECT (FALL 2026)                      \n";
    std::cout << "   P15: BANK TRANSACTION SYSTEM WITH FRAUD DETECTION            \n";
    std::cout << "=================================================================\n";
    std::cout << "Group 15 Members:\n";
    std::cout << "  - Abdul Rehman Hashmi         (2504763) - Team Leader\n";
    std::cout << "  - Muhammad Abdullah Siddiqui  (2501233) - Member\n";
    std::cout << "  - Meerab Yaseen               (2501372) - Member\n";
    std::cout << "Instructor: Mr. Shakir Hussain\n";
    std::cout << "=================================================================\n\n";

    // Command-line options:
    //   --demo            run the automated walkthrough instead of the menu
    //   --data <folder>   load a different dataset folder (e.g. one supplied by the instructor)
    bool demoMode = false;
    std::string dataFolder = "data";
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--demo") {
            demoMode = true;
        } else if (arg == "--data" && i + 1 < argc) {
            dataFolder = argv[++i];
        } else {
            std::cout << "[WARN] Unknown option ignored: " << arg << "\n";
            std::cout << "       Usage: bank_system [--demo] [--data <folder>]\n";
        }
    }

    BankSystem bank(dataFolder);

    // Automatically load existing dataset on startup
    std::cout << "Initializing system and loading dataset from '" << dataFolder << "'...\n";
    bank.loadAll(dataFolder);

    if (demoMode) {
        std::cout << "\n>>> [DEMO MODE: AUTOMATED SYSTEM WALKTHROUGH] <<<\n";
        bank.printSystemDiagnostics();
        bank.showTop10();
        bank.detectFraudCycles();
        std::cout << "\nProcessing queued inter-bank transfers...\n";
        bank.processPendingTransfers();
        std::cout << "\nDemonstrating transaction reversal via Stack on Acc #1000000006...\n";
        bank.reverseLastN(1000000006LL, 2);
        std::cout << "\n[DEMO COMPLETE: All core and advanced features executed successfully!]\n";
        return 0;
    }

    // Launch menu-driven interface
    bank.runMenu();

    return 0;
}
