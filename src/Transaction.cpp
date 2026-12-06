#if __has_include("Transaction.h")
#include "Transaction.h"
#elif __has_include("../include/Transaction.h")
#include "../include/Transaction.h"
#elif __has_include("include/Transaction.h")
#include "include/Transaction.h"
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

static std::string formatMoneyTxn(double amount) {
    if (std::isnan(amount) || std::isinf(amount)) return "0.00";
    if (amount < 0.0) return "-" + formatMoneyTxn(-amount);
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

Transaction::Transaction()
    : txnId(0), type(DEPOSIT), fromAcc(0), toAcc(0), amount(0.0), timestamp(0), reversed(false) {}

Transaction::Transaction(long long id, TxnType t, long long from, long long to, double amt, time_t ts, bool rev)
    : txnId(id), type(t), fromAcc(from), toAcc(to), amount(amt), reversed(rev) {
    if (ts == 0) {
        timestamp = std::time(nullptr);
    } else {
        timestamp = ts;
    }
}

long long Transaction::getTxnId() const {
    return txnId;
}

TxnType Transaction::getType() const {
    return type;
}

long long Transaction::getFromAcc() const {
    return fromAcc;
}

long long Transaction::getToAcc() const {
    return toAcc;
}

double Transaction::getAmount() const {
    return amount;
}

time_t Transaction::getTimestamp() const {
    return timestamp;
}

bool Transaction::isReversed() const {
    return reversed;
}

void Transaction::setReversed(bool r) {
    reversed = r;
}

std::string Transaction::typeToString() const {
    switch (type) {
        case DEPOSIT: return "DEPOSIT";
        case WITHDRAW: return "WITHDRAW";
        case TRANSFER_OUT: return "TRANSFER_OUT";
        case TRANSFER_IN: return "TRANSFER_IN";
        case REVERSAL: return "REVERSAL";
        default: return "UNKNOWN";
    }
}

TxnType Transaction::stringToType(const std::string& str) {
    if (str == "DEPOSIT") return DEPOSIT;
    if (str == "WITHDRAW") return WITHDRAW;
    if (str == "TRANSFER_OUT") return TRANSFER_OUT;
    if (str == "TRANSFER_IN") return TRANSFER_IN;
    if (str == "REVERSAL") return REVERSAL;
    return DEPOSIT;
}

std::string Transaction::describe() const {
    std::string s = "[Txn #" + std::to_string(txnId) + "] " + typeToString() + " Amount: PKR " + formatMoneyTxn(amount);
    if (type == TRANSFER_OUT) {
        s += " (To: " + std::to_string(toAcc) + ")";
    } else if (type == TRANSFER_IN) {
        s += " (From: " + std::to_string(fromAcc) + ")";
    }
    if (reversed) {
        s += " [STATUS: REVERSED]";
    }
    return s;
}

std::string Transaction::toFileLine() const {
    // Format: txnId|type|fromAcc|toAcc|amount|timestamp|reversed
    return std::to_string(txnId) + "|" +
           typeToString() + "|" +
           std::to_string(fromAcc) + "|" +
           std::to_string(toAcc) + "|" +
           formatMoneyTxn(amount) + "|" +
           std::to_string(timestamp) + "|" +
           (reversed ? "1" : "0");
}

Transaction Transaction::fromFileLine(const std::string& line) {
    Transaction txn;
    std::string ignored;
    if (!fromFileLine(line, txn, ignored)) {
        return Transaction(0, DEPOSIT, 0, 0, 0.0, 0, false);
    }
    return txn;
}

// Strict reader for: txnId|type|fromAcc|toAcc|amount|timestamp|reversed
// (BankSystem::loadAll removes the owner account number in front of it first.)
bool Transaction::fromFileLine(const std::string& line, Transaction& out, std::string& error) {
    std::string f[7];
    int n = splitFields(line, f, 7);
    if (n != 7) {
        error = "expected 7 fields after the owner (txnId|type|from|to|amount|time|reversed) but found " +
                std::to_string(n);
        return false;
    }

    long long id = 0;
    if (!parseWholeNumber(f[0], 18, id) || id <= 0) {
        error = "invalid transaction id " + quoteField(f[0]);
        return false;
    }
    if (f[1] != "DEPOSIT" && f[1] != "WITHDRAW" && f[1] != "TRANSFER_OUT" &&
        f[1] != "TRANSFER_IN" && f[1] != "REVERSAL") {
        error = "unknown transaction type " + quoteField(f[1]);
        return false;
    }
    long long from = 0;
    long long to = 0;
    if (!parseWholeNumber(f[2], 18, from)) {
        error = "invalid 'from' account " + quoteField(f[2]);
        return false;
    }
    if (!parseWholeNumber(f[3], 18, to)) {
        error = "invalid 'to' account " + quoteField(f[3]);
        return false;
    }
    double amt = 0.0;
    if (!parseMoneyField(f[4], FILE_MAX_AMOUNT, amt) || amt <= 0.0) {
        error = "invalid amount " + quoteField(f[4]) +
                " (must be more than 0 and at most 999999999999.99, max 2 decimals)";
        return false;
    }
    long long ts = 0;
    if (!parseWholeNumber(f[5], 12, ts)) {
        error = "invalid timestamp " + quoteField(f[5]);
        return false;
    }
    if (f[6] != "0" && f[6] != "1") {
        error = "invalid reversed flag " + quoteField(f[6]) + " (must be 0 or 1)";
        return false;
    }

    // Use a non-zero time so the constructor does not replace it with the current time
    out = Transaction(id, stringToType(f[1]), from, to, amt,
                      static_cast<time_t>(ts == 0 ? 1 : ts), f[6] == "1");
    error = "";
    return true;
}
