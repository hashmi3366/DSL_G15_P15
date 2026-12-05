#if __has_include("Account.h")
#include "Account.h"
#elif __has_include("../include/Account.h")
#include "../include/Account.h"
#elif __has_include("include/Account.h")
#include "include/Account.h"
#endif

#if __has_include("ParseUtils.h")
#include "ParseUtils.h"
#elif __has_include("../include/ParseUtils.h")
#include "../include/ParseUtils.h"
#elif __has_include("include/ParseUtils.h")
#include "include/ParseUtils.h"
#endif

#include <cstdlib>
#include <cmath>

static std::string formatMoneyAcc(double amount) {
    if (std::isnan(amount) || std::isinf(amount)) return "0.00";
    if (amount < 0.0) return "-" + formatMoneyAcc(-amount);
    if (amount > 1000000000000.00) amount = 1000000000000.00; // largest allowed balance
    long long totalCents = static_cast<long long>(std::round(amount * 100.0));
    if (totalCents < 0) totalCents = 0;
    long long whole = totalCents / 100;
    long long cents = totalCents % 100;
    std::string s = std::to_string(whole) + ".";
    if (cents < 10) s += "0";
    s += std::to_string(cents);
    return s;
}

Account::Account()
    : accountNo(0), cnic(""), holderName(""), bankCode(""), balance(0.0), vertexId(-1) {}

Account::Account(long long no, const std::string& c, const std::string& name,
                 const std::string& bank, double openingBalance, int vId)
    : accountNo(no), cnic(c), holderName(name), bankCode(bank), balance(openingBalance), vertexId(vId) {}

Account::~Account() {
    // DoublyLinkedList destructor automatically cleans up history nodes
}

long long Account::getAccountNo() const {
    return accountNo;
}

std::string Account::getCnic() const {
    return cnic;
}

std::string Account::getHolderName() const {
    return holderName;
}

std::string Account::getBankCode() const {
    return bankCode;
}

double Account::getBalance() const {
    return balance;
}

int Account::getVertexId() const {
    return vertexId;
}

void Account::setBalance(double b) {
    balance = b;
}

void Account::setVertexId(int vId) {
    vertexId = vId;
}

bool Account::deposit(double amount) {
    if (amount <= 0.0) {
        return false;
    }
    balance += amount;
    return true;
}

bool Account::withdraw(double amount) {
    if (amount <= 0.0 || balance < amount) {
        return false;
    }
    balance -= amount;
    return true;
}

void Account::addTransaction(const Transaction& txn) {
    history.pushBack(txn);
}

DoublyLinkedList<Transaction>& Account::getHistory() {
    return history;
}

const DoublyLinkedList<Transaction>& Account::getHistory() const {
    return history;
}

std::string Account::toFileLine() const {
    // Format: accountNo|cnic|holderName|bankCode|balance|vertexId
    return std::to_string(accountNo) + "|" +
           cnic + "|" +
           holderName + "|" +
           bankCode + "|" +
           formatMoneyAcc(balance) + "|" +
           std::to_string(vertexId);
}

Account* Account::fromFileLine(const std::string& line) {
    std::string ignored;
    return fromFileLine(line, ignored);
}

// Strict reader for one accounts.dat line: accountNo|cnic|holderName|bankCode|balance|vertexId
// Nothing is "fixed" silently: any bad field makes the whole line invalid and 'error' says why.
Account* Account::fromFileLine(const std::string& line, std::string& error) {
    std::string f[6];
    int n = splitFields(line, f, 6);
    if (n != 6) {
        error = "expected 6 fields (accountNo|cnic|name|bank|balance|vertexId) but found " + std::to_string(n);
        return nullptr;
    }

    long long no = 0;
    if (!parseWholeNumber(f[0], 18, no) || no <= 0) {
        error = "invalid account number " + quoteField(f[0]) + " (must be digits only)";
        return nullptr;
    }
    if (!isValidCnicField(f[1])) {
        error = "invalid CNIC " + quoteField(f[1]) + " (must be exactly 13 digits)";
        return nullptr;
    }
    if (f[2].empty() || f[2].length() > 50) {
        error = "invalid holder name " + quoteField(f[2]) + " (must be 1-50 characters)";
        return nullptr;
    }
    std::string bank;
    if (f[3].empty()) {
        error = "empty bank code";
        return nullptr;
    }
    if (!parseBankCodeField(f[3], bank)) {
        error = "invalid bank code " + quoteField(f[3]) + " (must be 2-8 letters or digits)";
        return nullptr;
    }
    double bal = 0.0;
    if (!parseMoneyField(f[4], FILE_MAX_BALANCE, bal)) {
        error = "invalid balance " + quoteField(f[4]) +
                " (must be a number from 0 to 1000000000000.00 with at most 2 decimals)";
        return nullptr;
    }
    long long vId = 0;
    if (!parseWholeNumber(f[5], 9, vId)) {
        error = "invalid vertex id / count " + quoteField(f[5]) + " (must be a whole number)";
        return nullptr;
    }

    error = "";
    return new Account(no, f[1], f[2], bank, bal, static_cast<int>(vId));
}
