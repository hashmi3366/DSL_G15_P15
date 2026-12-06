#ifndef BANK_SYSTEM_H
#define BANK_SYSTEM_H

#include <iostream>
#include <string>
#include "DataPath.h"
#include "AVLTree.h"
#include "HashTable.h"
#include "DoublyLinkedList.h"
#include "Queue.h"
#include "Stack.h"
#include "DirectedGraph.h"
#include "MaxHeap.h"
#include "Account.h"
#include "Transaction.h"
#include "TransferRequest.h"

/**
 * @brief Controller / Facade for the Bank Transaction System with Fraud Detection.
 * @details Integrates 7 custom data structures to deliver all mandatory and advanced features:
 *          1. AVL Tree: Primary account store keyed by Account Number O(log n).
 *          2. Hash Table: CNIC index with prime separate chaining O(1) avg.
 *          3. Doubly Linked List: Complete chronological audit history per account.
 *          4. Queue: FIFO clearing queue for pending inter-bank transactions.
 *          5. Stack: LIFO transaction reversal and iterative DFS cycle tracking.
 *          6. Directed Graph: Account transfer network with cycle fraud detection.
 *          7. Max-Heap: O(n) build and O(k log n) Top 10 balance extraction.
 * @note Complies with CS 216L constraints: No STL containers used.
 */
class BankSystem {
private:
    AVLTree<Account> accounts;
    HashTable cnicIndex;
    Queue<TransferRequest> pendingTransfers;
    DirectedGraph transferGraph;

    Account** vertexToAccount;
    int vertexCapacity;

    long long nextAccountNo;
    long long nextTxnId;
    long long nextReqId;
    std::string dataDir;

    void ensureVertexCapacity(int needed);

public:
    explicit BankSystem(const std::string& dataDirectory = "data");
    ~BankSystem();

    // Prevent copy/assignment to maintain strict single-ownership
    BankSystem(const BankSystem&) = delete;
    BankSystem& operator=(const BankSystem&) = delete;

    // Safety limits to prevent overflow & comply with Rule 8
    static constexpr double MAX_AMOUNT = 999999999999.99;    // Capped at 12 digits (PKR 999 Billion)
    static constexpr double MAX_BALANCE = 1000000000000.00;  // Maximum balance cap (PKR 1 Trillion)

    bool createAccount(const std::string& cnic, const std::string& name,
                       const std::string& bank, double initialDeposit = 0.0);
    bool deleteAccount(long long accountNo);

    Account* findByAccountNo(long long no);
    Account* findByCnic(const std::string& cnic);

    bool deposit(long long no, double amount);
    bool withdraw(long long no, double amount);
    bool transfer(long long fromNo, long long toNo, double amount);

    int processPendingTransfers();
    int reverseLastN(long long accNo, int n);

    int detectFraudCycles();                    // returns number of fraud cycles found
    void showTop10();
    int getTopAccounts(int k, HeapItem* out);   // fills out[] with top k by balance, returns count

    bool saveAll(const std::string& customDir = "");
    bool loadAll(const std::string& customDir = "");

    int getAccountCount() const;
    int getPendingQueueSize() const;
    int getGraphVertexCount() const;
    std::string getDataDir() const;

    void printSystemDiagnostics();
    void runMenu();

    // Fraud search limits (keeps the cycle search fast even on dense instructor datasets)
    static constexpr int MAX_CYCLE_LENGTH = 10;     // longest ring reported (in hops)
    static constexpr int MAX_CYCLES_REPORTED = 100; // stop after this many rings

    // Utility validators & formatters (Compliance with Rule 8 & strictly allowed headers)
    static bool isAllDigits(const std::string& str);
    static bool isValidInteger(const std::string& str, long long& outVal);
    static bool isValidAmount(const std::string& str, double& outVal);
    static std::string formatMoney(double amount);
    static std::string trim(const std::string& str);
    static bool isValidHolderName(const std::string& name);
    static bool normalizeBankCode(const std::string& input, std::string& outCode);
};

#endif // BANK_SYSTEM_H
