#ifndef DATA_PATH_H
#define DATA_PATH_H

#include <string>
#include <fstream>

/**
 * @brief Dynamic data path resolver for CS 216L P15 Bank System.
 * Automatically resolves the relative path to the 'data' directory whether
 * the application is run from the project root, bin/, tests/, or parent directory.
 * Complies strictly with the 6 allowed standard headers (<string>, <fstream>).
 */
inline std::string resolveDataPath(const std::string& defaultDir = "data") {
    // 1. Direct path check (e.g. running from project root)
    std::string p1 = defaultDir + "/accounts.dat";
    std::ifstream f1(p1.c_str());
    if (f1.good()) {
        f1.close();
        return defaultDir;
    }

    // 2. Parent directory check (e.g. running from tests/ or bin/)
    std::string p2 = "../" + defaultDir + "/accounts.dat";
    std::ifstream f2(p2.c_str());
    if (f2.good()) {
        f2.close();
        return "../" + defaultDir;
    }

    // 3. Grandparent directory check
    std::string p3 = "../../" + defaultDir + "/accounts.dat";
    std::ifstream f3(p3.c_str());
    if (f3.good()) {
        f3.close();
        return "../../" + defaultDir;
    }

    // Default fallback
    return defaultDir;
}

#endif // DATA_PATH_H
