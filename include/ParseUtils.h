#ifndef PARSE_UTILS_H
#define PARSE_UTILS_H

#include <string>
#include <cstdlib>

/**
 * @brief Small helpers used to read the .dat files STRICTLY.
 * @details Used by Account, Transaction and TransferRequest. A field that breaks a rule is never
 *          "fixed" silently (for example, a negative balance is NOT changed to 0). Instead the
 *          parser reports the problem, and BankSystem::loadAll prints a warning and skips the line.
 * @note Only <string> and <cstdlib> are used (allowed headers).
 */

 // Largest values allowed in a data file (same limits as BankSystem::MAX_AMOUNT / MAX_BALANCE)
constexpr double FILE_MAX_AMOUNT = 999999999999.99;   // one transaction / transfer
constexpr double FILE_MAX_BALANCE = 1000000000000.00; // one account balance

// Removes spaces, tabs and '\r' at both ends
inline std::string trimField(const std::string& s) {
    size_t start = 0;
    size_t end = s.length();
    while (start < end && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) start++;
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) end--;
    return s.substr(start, end - start);
}

// Splits "a|b|c" into fields (each one trimmed). Fills at most maxFields entries,
// but always returns the REAL number of fields so the caller can report "too many fields".
inline int splitFields(const std::string& line, std::string* fields, int maxFields) {
    int count = 0;
    size_t start = 0;
    while (true) {
        size_t bar = line.find('|', start);
        std::string token = (bar == std::string::npos) ? line.substr(start) : line.substr(start, bar - start);
        if (count < maxFields) {
            fields[count] = trimField(token);
        }
        count++;
        if (bar == std::string::npos) break;
        start = bar + 1;
    }
    return count;
}

// True if s is 1 to maxLen characters long and every character is a digit 0-9
inline bool isDigitField(const std::string& s, size_t maxLen) {
    if (s.empty() || s.length() > maxLen) return false;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

// Reads a whole number made of digits only (no sign). maxLen 18 keeps it inside long long.
inline bool parseWholeNumber(const std::string& s, size_t maxLen, long long& out) {
    if (!isDigitField(s, maxLen)) return false;
    out = std::strtoll(s.c_str(), nullptr, 10);
    return true;
}

// Reads a money value such as "1500", "1500.5" or "1500.50".
// Rejected: empty, "-5", "+5", "1e9", "1,500", "12.345", ".", "5." and anything above maxValue.
inline bool parseMoneyField(const std::string& s, double maxValue, double& out) {
    if (s.empty()) return false;
    int intDigits = 0;
    int fracDigits = 0;
    bool seenDot = false;
    for (char c : s) {
        if (c == '.') {
            if (seenDot) return false;
            seenDot = true;
        }
        else if (c >= '0' && c <= '9') {
            if (seenDot) fracDigits++;
            else intDigits++;
        }
        else {
            return false; // sign, letter, 'e', comma, space ...
        }
    }
    if (intDigits == 0 || intDigits > 13) return false;
    if (seenDot && (fracDigits == 0 || fracDigits > 2)) return false;
    out = std::strtod(s.c_str(), nullptr);
    return out <= maxValue;
}

// A CNIC must be exactly 13 digits
inline bool isValidCnicField(const std::string& s) {
    return s.length() == 13 && isDigitField(s, 13);
}

// A bank code must be 2 to 8 letters/digits; it is returned in UPPERCASE
inline bool parseBankCodeField(const std::string& s, std::string& out) {
    if (s.length() < 2 || s.length() > 8) return false;
    out = "";
    for (char c : s) {
        if (c >= 'a' && c <= 'z') {
            out += static_cast<char>(c - 'a' + 'A');
        }
        else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            out += c;
        }
        else {
            return false;
        }
    }
    return true;
}

// Puts quotes around a field for error messages, e.g. 'abc' or '' for empty
inline std::string quoteField(const std::string& s) {
    return "'" + s + "'";
}

#endif // PARSE_UTILS_H
