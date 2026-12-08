#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <iostream>
#include <string>
#include <ctime>

enum TxnType {
    DEPOSIT = 0,
    WITHDRAW = 1,
    TRANSFER_OUT = 2,
    TRANSFER_IN = 3,
    REVERSAL = 4
};

/**
 * @brief Represents an individual financial transaction on an account.
 * @details Stores transaction ID, type, parties, amount, timestamp, and reversal status.
 * @note Complies with CS 216L constraints: No STL containers used.
 */
class Transaction {
private:
    long long txnId;
    TxnType type;
    long long fromAcc;
    long long toAcc;
    double amount;
    time_t timestamp;
    bool reversed;

public:
    Transaction();
    Transaction(long long id, TxnType t, long long from, long long to, double amt, time_t ts = 0, bool rev = false);

    long long getTxnId() const;
    TxnType getType() const;
    long long getFromAcc() const;
    long long getToAcc() const;
    double getAmount() const;
    time_t getTimestamp() const;
    bool isReversed() const;

    void setReversed(bool r);

    std::string typeToString() const;
    static TxnType stringToType(const std::string& str);

    std::string describe() const;
    std::string toFileLine() const;
    // Returns a transaction with id 0 if the line is invalid.
    static Transaction fromFileLine(const std::string& line);
    // Strict version: returns false and says WHY in 'error' if any field is invalid.
    static bool fromFileLine(const std::string& line, Transaction& out, std::string& error);
};

#endif // TRANSACTION_H
