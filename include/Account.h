#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <iostream>
#include <string>
#include "DoublyLinkedList.h"
#include "Transaction.h"

/**
 * @brief Represents a bank account with full personal details and transaction history.
 * @details Composes a DoublyLinkedList<Transaction> to maintain the full chronological log.
 * @note Complies with CS 216L constraints: No STL containers used.
 */
class Account {
private:
    long long accountNo;
    std::string cnic;       // 13-digit national identity card number
    std::string holderName;
    std::string bankCode;   // e.g. "HBL", "UBL", "MEBL", "AIR"
    double balance;
    int vertexId;           // Index in the DirectedGraph for fraud cycle tracking
    DoublyLinkedList<Transaction> history;

public:
    Account();
    Account(long long no, const std::string& c, const std::string& name,
            const std::string& bank, double openingBalance = 0.0, int vId = -1);

    ~Account();

    long long getAccountNo() const;
    std::string getCnic() const;
    std::string getHolderName() const;
    std::string getBankCode() const;
    double getBalance() const;
    int getVertexId() const;

    void setBalance(double b);
    void setVertexId(int vId);

    bool deposit(double amount);
    bool withdraw(double amount);
    void addTransaction(const Transaction& txn);

    DoublyLinkedList<Transaction>& getHistory();
    const DoublyLinkedList<Transaction>& getHistory() const;

    std::string toFileLine() const;
    // Returns nullptr if the line is invalid. The second version also says WHY in 'error'.
    static Account* fromFileLine(const std::string& line);
    static Account* fromFileLine(const std::string& line, std::string& error);
};

#endif // ACCOUNT_H
