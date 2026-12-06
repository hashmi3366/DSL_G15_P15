#if __has_include("BankSystem.h")
#include "BankSystem.h"
#elif __has_include("../include/BankSystem.h")
#include "../include/BankSystem.h"
#elif __has_include("include/BankSystem.h")
#include "include/BankSystem.h"
#endif

#if __has_include("ParseUtils.h")
#include "ParseUtils.h"
#elif __has_include("../include/ParseUtils.h")
#include "../include/ParseUtils.h"
#elif __has_include("include/ParseUtils.h")
#include "include/ParseUtils.h"
#endif

#include <fstream>
#include <cmath>

// Data-file warnings: only the first MAX_WARNINGS_SHOWN bad lines of each file are printed,
// so a very broken file cannot flood the screen. The rest are still counted and skipped.
static const int MAX_WARNINGS_SHOWN = 20;

static void warnSkippedLine(const std::string& filePath, int lineNo, const std::string& reason, int& skipped) {
    if (skipped < MAX_WARNINGS_SHOWN) {
        std::cout << "[WARN] " << filePath << " line " << lineNo << " skipped: " << reason << "\n";
    }
    skipped++;
}

static void reportHiddenWarnings(const std::string& filePath, int skipped) {
    if (skipped > MAX_WARNINGS_SHOWN) {
        std::cout << "[WARN] ... and " << (skipped - MAX_WARNINGS_SHOWN) << " more invalid line(s) in "
                  << filePath << " (not shown).\n";
    }
}

// Utility Validator and Formatting Functions (Strictly uses only allowed headers)
bool BankSystem::isAllDigits(const std::string& str) {
    if (str.empty()) return false;
    for (char c : str) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}

bool BankSystem::isValidInteger(const std::string& str, long long& outVal) {
    if (str.empty()) return false;
    size_t start = 0;
    if (str[0] == '+') {
        start = 1;
        if (str.length() == 1) return false;
    }
    for (size_t i = start; i < str.length(); ++i) {
        if (str[i] < '0' || str[i] > '9') return false;
    }
    try {
        outVal = std::stoll(str);
        return true;
    } catch (...) {
        return false;
    }
}

bool BankSystem::isValidAmount(const std::string& str, double& outVal) {
    if (str.empty()) return false;
    size_t start = 0;
    if (str[0] == '+') {
        start = 1;
        if (str.length() == 1) return false;
    }
    int dotCount = 0;
    int intDigits = 0;
    int fracDigits = 0;
    bool inFrac = false;

    for (size_t i = start; i < str.length(); ++i) {
        if (str[i] == '.') {
            dotCount++;
            if (dotCount > 1) return false;
            inFrac = true;
        } else if (str[i] >= '0' && str[i] <= '9') {
            if (inFrac) {
                fracDigits++;
                if (fracDigits > 6) return false; // At most 6 decimal places
            } else {
                intDigits++;
                // Cap amounts: at most 12 digits before decimal point to prevent 64-bit integer overflow!
                if (intDigits > 12) return false;
            }
        } else {
            return false; // Reject any non-digit/letter (e.g., '500xyz')
        }
    }
    if (intDigits == 0 && fracDigits == 0) return false;

    try {
        outVal = std::stod(str);
        if (std::isnan(outVal) || std::isinf(outVal)) return false;
        if (outVal < 0.0 || outVal > MAX_AMOUNT) {
            return false;
        }
        return true;
    } catch (...) {
        return false;
    }
}

std::string BankSystem::formatMoney(double amount) {
    if (std::isnan(amount) || std::isinf(amount)) {
        return "0.00";
    }
    if (amount < 0.0) {
        return "-" + formatMoney(-amount);
    }
    // Cap to prevent 64-bit integer overflow (max long long is ~9.22e18 cents).
    // MAX_BALANCE (1 trillion) is the largest value we ever need to print.
    if (amount > MAX_BALANCE) {
        amount = MAX_BALANCE;
    }
    // Round to 2 decimal places (whole cents)
    long long totalCents = static_cast<long long>(std::round(amount * 100.0));
    if (totalCents < 0) totalCents = 0; // double safety against sign flip
    long long whole = totalCents / 100;
    long long cents = totalCents % 100;
    std::string s = std::to_string(whole) + ".";
    if (cents < 10) s += "0";
    s += std::to_string(cents);
    return s;
}

// Removes leading/trailing spaces, tabs and carriage returns
std::string BankSystem::trim(const std::string& str) {
    size_t start = 0;
    size_t end = str.length();
    while (start < end && (str[start] == ' ' || str[start] == '\t' || str[start] == '\r')) start++;
    while (end > start && (str[end - 1] == ' ' || str[end - 1] == '\t' || str[end - 1] == '\r')) end--;
    return str.substr(start, end - start);
}

// A holder name may only contain letters, spaces, '.', '-' and '\'' (1 to 50 characters).
// This also blocks '|', which is the field separator in our .dat files.
bool BankSystem::isValidHolderName(const std::string& name) {
    if (name.empty() || name.length() > 50) return false;
    bool hasLetter = false;
    for (char c : name) {
        bool isLetter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        if (isLetter) {
            hasLetter = true;
        } else if (c != ' ' && c != '.' && c != '-' && c != '\'') {
            return false;
        }
    }
    return hasLetter;
}

// A bank code must be 2 to 8 letters/digits. It is stored in uppercase so that
// "hbl" and "HBL" count as the same bank when deciding intra-bank vs inter-bank.
bool BankSystem::normalizeBankCode(const std::string& input, std::string& outCode) {
    std::string code = trim(input);
    if (code.length() < 2 || code.length() > 8) return false;
    outCode = "";
    for (char c : code) {
        if (c >= 'a' && c <= 'z') {
            outCode += static_cast<char>(c - 'a' + 'A');
        } else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            outCode += c;
        } else {
            return false;
        }
    }
    return true;
}

BankSystem::BankSystem(const std::string& dataDirectory)
    : accounts(true),
      cnicIndex(2003, 0.75),
      pendingTransfers(),
      transferGraph(1024),
      nextAccountNo(1000000001LL),
      nextTxnId(5000000001LL),
      nextReqId(7000000001LL),
      dataDir(resolveDataPath(dataDirectory)) {
    vertexCapacity = 1024;
    vertexToAccount = new Account*[vertexCapacity];
    for (int i = 0; i < vertexCapacity; ++i) {
        vertexToAccount[i] = nullptr;
    }
}

BankSystem::~BankSystem() {
    delete[] vertexToAccount;
    vertexToAccount = nullptr;
}

void BankSystem::ensureVertexCapacity(int needed) {
    if (needed <= vertexCapacity) return;
    int newCap = vertexCapacity * 2;
    if (newCap < needed) newCap = needed + 256;
    Account** newArr = new Account*[newCap];
    for (int i = 0; i < vertexCapacity; ++i) {
        newArr[i] = vertexToAccount[i];
    }
    for (int i = vertexCapacity; i < newCap; ++i) {
        newArr[i] = nullptr;
    }
    delete[] vertexToAccount;
    vertexToAccount = newArr;
    vertexCapacity = newCap;
}

bool BankSystem::createAccount(const std::string& cnic, const std::string& rawName,
                               const std::string& rawBank, double initialDeposit) {
    // Input validation: CNIC must be exactly 13 digits
    if (cnic.length() != 13 || !isAllDigits(cnic)) {
        std::cout << "[ERROR] Invalid CNIC: Must be exactly 13 digits without dashes.\n";
        return false;
    }
    std::string name = trim(rawName);
    if (!isValidHolderName(name)) {
        std::cout << "[ERROR] Invalid name: Use 1-50 letters, spaces, '.', '-' or ' only.\n";
        return false;
    }
    std::string bank;
    if (!normalizeBankCode(rawBank, bank)) {
        std::cout << "[ERROR] Invalid bank code: Use 2-8 letters or digits (e.g. HBL, UBL, MEBL).\n";
        return false;
    }
    if (initialDeposit < 0.0 || initialDeposit > MAX_AMOUNT) {
        std::cout << "[ERROR] Opening deposit must be between PKR 0.00 and PKR " << formatMoney(MAX_AMOUNT) << ".\n";
        return false;
    }

    // Check CNIC uniqueness through Hash Table
    if (cnicIndex.find(cnic) != nullptr) {
        std::cout << "[ERROR] Duplicate CNIC: An account with CNIC " << cnic << " already exists!\n";
        return false;
    }

    long long accNo = nextAccountNo++;
    int vId = transferGraph.addVertex();
    ensureVertexCapacity(vId + 1);

    Account* newAcc = new Account(accNo, cnic, name, bank, initialDeposit, vId);
    vertexToAccount[vId] = newAcc;

    // Insert into AVL Tree (primary store, owns newAcc)
    bool treeInserted = accounts.insert(accNo, newAcc);
    if (!treeInserted) {
        std::cout << "[ERROR] Failed to insert into AVL tree (duplicate account number).\n";
        delete newAcc;
        return false;
    }

    // Insert into Hash Table (non-owning index)
    cnicIndex.insert(cnic, newAcc);

    // If opening deposit > 0, log transaction in account's doubly linked list
    if (initialDeposit > 0.0) {
        Transaction initTxn(nextTxnId++, DEPOSIT, 0, accNo, initialDeposit);
        newAcc->addTransaction(initTxn);
    }

    std::cout << "[SUCCESS] Account created successfully!\n";
    std::cout << "          Account Number: " << accNo << "\n";
    std::cout << "          Account Holder: " << name << "\n";
    std::cout << "          CNIC:           " << cnic << "\n";
    std::cout << "          Bank:           " << bank << "\n";
    std::cout << "          Balance:        PKR " << formatMoney(initialDeposit) << "\n";
    return true;
}

bool BankSystem::deleteAccount(long long accountNo) {
    Account* acc = findByAccountNo(accountNo);
    if (acc == nullptr) {
        std::cout << "[ERROR] Account #" << accountNo << " not found in AVL Tree.\n";
        return false;
    }

    if (acc->getBalance() > 0.0) {
        std::cout << "[ERROR] Cannot close Account #" << accountNo << ": Account has an active balance of PKR "
                  << formatMoney(acc->getBalance()) << ".\n";
        std::cout << "        Please withdraw or transfer all funds to zero the balance before closing the account.\n";
        return false;
    }

    std::string cnic = acc->getCnic();
    std::string name = acc->getHolderName();
    int vId = acc->getVertexId();

    // 1. Remove from CNIC Hash Table index
    cnicIndex.remove(cnic);

    // 2. Remove every transfer edge into or out of this account, then clear the vertex reference,
    //    so a closed account can never appear in a fraud cycle report.
    transferGraph.removeVertexEdges(vId);
    if (vId >= 0 && vId < vertexCapacity) {
        vertexToAccount[vId] = nullptr;
    }

    // 3. Remove from AVL Tree (also frees Account memory since AVLTree owns it)
    bool removed = accounts.remove(accountNo);
    if (removed) {
        std::cout << "[SUCCESS] Account #" << accountNo << " (" << name << ", CNIC: " << cnic
                  << ") has been successfully closed and removed from AVL Tree and Hash Table.\n";
        return true;
    } else {
        std::cout << "[ERROR] Failed to remove Account #" << accountNo << " from AVL Tree.\n";
        return false;
    }
}

Account* BankSystem::findByAccountNo(long long no) {
    return accounts.find(no);
}

Account* BankSystem::findByCnic(const std::string& cnic) {
    return cnicIndex.find(cnic);
}

bool BankSystem::deposit(long long no, double amount) {
    if (amount <= 0.0 || amount > MAX_AMOUNT) {
        std::cout << "[ERROR] Deposit amount must be positive and at most PKR " << formatMoney(MAX_AMOUNT) << ".\n";
        return false;
    }
    Account* acc = findByAccountNo(no);
    if (acc == nullptr) {
        std::cout << "[ERROR] Account #" << no << " not found in AVL tree.\n";
        return false;
    }
    if (acc->getBalance() + amount > MAX_BALANCE) {
        std::cout << "[ERROR] Deposit rejected: Account balance cannot exceed maximum limit (PKR "
                  << formatMoney(MAX_BALANCE) << "). Current balance: PKR "
                  << formatMoney(acc->getBalance()) << "\n";
        return false;
    }

    acc->deposit(amount);
    Transaction txn(nextTxnId++, DEPOSIT, 0, no, amount);
    acc->addTransaction(txn);

    std::cout << "[SUCCESS] Deposited PKR " << formatMoney(amount)
              << " into Account #" << no << ". New Balance: PKR "
              << formatMoney(acc->getBalance()) << "\n";
    return true;
}

bool BankSystem::withdraw(long long no, double amount) {
    if (amount <= 0.0) {
        std::cout << "[ERROR] Withdrawal amount must be positive.\n";
        return false;
    }
    Account* acc = findByAccountNo(no);
    if (acc == nullptr) {
        std::cout << "[ERROR] Account #" << no << " not found in AVL tree.\n";
        return false;
    }
    if (acc->getBalance() < amount) {
        std::cout << "[ERROR] Insufficient funds! Current balance: PKR "
                  << formatMoney(acc->getBalance()) << ", Requested: PKR "
                  << formatMoney(amount) << "\n";
        return false;
    }

    acc->withdraw(amount);
    Transaction txn(nextTxnId++, WITHDRAW, no, 0, amount);
    acc->addTransaction(txn);

    std::cout << "[SUCCESS] Withdrew PKR " << formatMoney(amount)
              << " from Account #" << no << ". New Balance: PKR "
              << formatMoney(acc->getBalance()) << "\n";
    return true;
}

bool BankSystem::transfer(long long fromNo, long long toNo, double amount) {
    if (fromNo == toNo) {
        std::cout << "[ERROR] Cannot transfer funds to the same account.\n";
        return false;
    }
    if (amount <= 0.0 || amount > MAX_AMOUNT) {
        std::cout << "[ERROR] Transfer amount must be positive and at most PKR " << formatMoney(MAX_AMOUNT) << ".\n";
        return false;
    }

    Account* sender = findByAccountNo(fromNo);
    if (sender == nullptr) {
        std::cout << "[ERROR] Sender Account #" << fromNo << " not found.\n";
        return false;
    }
    Account* receiver = findByAccountNo(toNo);
    if (receiver == nullptr) {
        std::cout << "[ERROR] Receiver Account #" << toNo << " not found.\n";
        return false;
    }

    if (sender->getBalance() < amount) {
        std::cout << "[ERROR] Insufficient balance for transfer. Available: PKR "
                  << formatMoney(sender->getBalance()) << "\n";
        return false;
    }

    if (receiver->getBalance() + amount > MAX_BALANCE) {
        std::cout << "[ERROR] Transfer rejected: Receiver account balance cannot exceed maximum limit (PKR "
                  << formatMoney(MAX_BALANCE) << ").\n";
        return false;
    }

    // Branch logic: Same-Bank vs Inter-Bank
    if (sender->getBankCode() == receiver->getBankCode()) {
        // Same bank: immediate execution
        sender->withdraw(amount);
        receiver->deposit(amount);

        long long tOutId = nextTxnId++;
        long long tInId = nextTxnId++;
        Transaction tOut(tOutId, TRANSFER_OUT, fromNo, toNo, amount);
        Transaction tIn(tInId, TRANSFER_IN, fromNo, toNo, amount);

        sender->addTransaction(tOut);
        receiver->addTransaction(tIn);

        // Add edge in DirectedGraph
        transferGraph.addEdge(sender->getVertexId(), receiver->getVertexId(), amount);

        std::cout << "[SUCCESS] Intra-Bank Transfer Completed Immediately!\n";
        std::cout << "          From: Account #" << fromNo << " (" << sender->getHolderName() << ")\n";
        std::cout << "          To:   Account #" << toNo << " (" << receiver->getHolderName() << ")\n";
        std::cout << "          Amount: PKR " << formatMoney(amount) << " | Bank: " << sender->getBankCode() << "\n";
        return true;
    } else {
        // Inter-bank transfer: Enqueue into Queue<TransferRequest> (FIFO)
        long long reqId = nextReqId++;
        TransferRequest req(reqId, fromNo, toNo, sender->getBankCode(), receiver->getBankCode(), amount);
        pendingTransfers.enqueue(req);

        std::cout << "[QUEUED] Inter-Bank Transfer enqueued into FIFO Queue!\n";
        std::cout << "         Request ID:     #" << reqId << "\n";
        std::cout << "         Sender Bank:    " << sender->getBankCode() << " (Acc #" << fromNo << ")\n";
        std::cout << "         Receiver Bank:  " << receiver->getBankCode() << " (Acc #" << toNo << ")\n";
        std::cout << "         Amount:         PKR " << formatMoney(amount) << "\n";
        std::cout << "         Current Queue Length: " << pendingTransfers.size() << "\n";
        return true;
    }
}

int BankSystem::processPendingTransfers() {
    int processedCount = 0;
    int successCount = 0;
    int failCount = 0;

    std::cout << "\n======================================================\n";
    std::cout << "   PROCESSING INTER-BANK TRANSFER QUEUE (FIFO)        \n";
    std::cout << "======================================================\n";

    if (pendingTransfers.isEmpty()) {
        std::cout << "[INFO] Pending transfer queue is currently empty.\n";
        return 0;
    }

    while (!pendingTransfers.isEmpty()) {
        TransferRequest req;
        pendingTransfers.dequeue(req);
        processedCount++;

        Account* sender = findByAccountNo(req.getFromAcc());
        Account* receiver = findByAccountNo(req.getToAcc());

        if (sender == nullptr || receiver == nullptr) {
            std::cout << "[FAILED] Request #" << req.getReqId() << ": Account not found. Dropped.\n";
            failCount++;
            continue;
        }

        if (receiver->getBalance() + req.getAmount() > MAX_BALANCE) {
            std::cout << "[FAILED] Req #" << req.getReqId() << ": Receiver Acc #" << req.getToAcc()
                      << " would exceed the maximum balance limit.\n";
            failCount++;
            continue;
        }

        if (sender->getBalance() >= req.getAmount()) {
            sender->withdraw(req.getAmount());
            receiver->deposit(req.getAmount());

            long long tOutId = nextTxnId++;
            long long tInId = nextTxnId++;
            Transaction tOut(tOutId, TRANSFER_OUT, req.getFromAcc(), req.getToAcc(), req.getAmount());
            Transaction tIn(tInId, TRANSFER_IN, req.getFromAcc(), req.getToAcc(), req.getAmount());

            sender->addTransaction(tOut);
            receiver->addTransaction(tIn);

            transferGraph.addEdge(sender->getVertexId(), receiver->getVertexId(), req.getAmount());

            std::cout << "[COMPLETED] Req #" << req.getReqId() << ": Transferred PKR "
                      << formatMoney(req.getAmount()) << " from Acc #" << req.getFromAcc()
                      << " (" << req.getFromBank() << ") to Acc #" << req.getToAcc()
                      << " (" << req.getToBank() << ")\n";
            successCount++;
        } else {
            std::cout << "[FAILED] Req #" << req.getReqId() << ": Insufficient balance in Acc #"
                      << req.getFromAcc() << " (Available: PKR " << formatMoney(sender->getBalance())
                      << ", Needed: PKR " << formatMoney(req.getAmount()) << ")\n";
            failCount++;
        }
    }

    std::cout << "------------------------------------------------------\n";
    std::cout << "Queue Batch Summary: Processed: " << processedCount
              << " | Successful: " << successCount
              << " | Failed: " << failCount << "\n";
    std::cout << "======================================================\n";
    return successCount;
}

int BankSystem::reverseLastN(long long accNo, int n) {
    if (n <= 0) {
        std::cout << "[ERROR] Number of transactions to reverse must be positive.\n";
        return 0;
    }

    Account* acc = findByAccountNo(accNo);
    if (acc == nullptr) {
        std::cout << "[ERROR] Account #" << accNo << " not found.\n";
        return 0;
    }

    // Step 1: Walk the DoublyLinkedList backwards from the tail to find the OLDEST of the
    //         last N reversible transactions (a reversible txn is not reversed and not a REVERSAL entry).
    DoublyLinkedList<Transaction>& hist = acc->getHistory();
    DLNode<Transaction>* curr = hist.getTail();
    DLNode<Transaction>* oldest = nullptr;
    int collected = 0;

    while (curr != nullptr && collected < n) {
        if (!curr->data.isReversed() && curr->data.getType() != REVERSAL) {
            oldest = curr;
            collected++;
        }
        curr = curr->prev;
    }

    if (collected == 0) {
        std::cout << "[INFO] No reversible transactions found for Account #" << accNo << ".\n";
        return 0;
    }

    // Step 2: Walk FORWARD from that oldest one to the tail and push each reversible txn.
    //         The newest transaction is pushed last, so it sits on TOP of the stack.
    Stack<DLNode<Transaction>*> reversalStack(collected + 4);
    curr = oldest;
    while (curr != nullptr) {
        if (!curr->data.isReversed() && curr->data.getType() != REVERSAL) {
            reversalStack.push(curr);
        }
        curr = curr->next;
    }

    std::cout << "\n[ACTION] Found " << collected << " transactions to reverse using Stack (LIFO order):\n";

    // Step 3: Pop from Stack (LIFO: newest first!) and apply inverse operation
    int reversedCount = 0;
    while (!reversalStack.isEmpty()) {
        DLNode<Transaction>* node = nullptr;
        reversalStack.pop(node);
        Transaction& txn = node->data;

        bool success = false;
        if (txn.getType() == DEPOSIT) {
            if (acc->getBalance() >= txn.getAmount()) {
                acc->withdraw(txn.getAmount());
                txn.setReversed(true);
                acc->addTransaction(Transaction(nextTxnId++, REVERSAL, accNo, 0, txn.getAmount()));
                std::cout << "  - [REVERSED DEPOSIT] Txn #" << txn.getTxnId()
                          << " of PKR " << formatMoney(txn.getAmount()) << " deducted.\n";
                success = true;
            } else {
                std::cout << "  - [SKIPPED] Cannot reverse deposit Txn #" << txn.getTxnId()
                          << ": Insufficient balance.\n";
            }
        } else if (txn.getType() == WITHDRAW) {
            acc->deposit(txn.getAmount());
            txn.setReversed(true);
            acc->addTransaction(Transaction(nextTxnId++, REVERSAL, 0, accNo, txn.getAmount()));
            std::cout << "  - [REVERSED WITHDRAW] Txn #" << txn.getTxnId()
                      << " of PKR " << formatMoney(txn.getAmount()) << " refunded.\n";
            success = true;
        } else if (txn.getType() == TRANSFER_OUT) {
            Account* counterpart = findByAccountNo(txn.getToAcc());
            if (counterpart != nullptr && counterpart->getBalance() >= txn.getAmount()) {
                counterpart->withdraw(txn.getAmount());
                acc->deposit(txn.getAmount());
                txn.setReversed(true);

                // Mark corresponding transaction in counterpart's history
                DLNode<Transaction>* cNode = counterpart->getHistory().getTail();
                while (cNode != nullptr) {
                    if (cNode->data.getType() == TRANSFER_IN &&
                        cNode->data.getFromAcc() == accNo &&
                        !cNode->data.isReversed() &&
                        std::abs(cNode->data.getAmount() - txn.getAmount()) < 0.001) {
                        cNode->data.setReversed(true);
                        break;
                    }
                    cNode = cNode->prev;
                }

                transferGraph.reduceEdge(acc->getVertexId(), counterpart->getVertexId(), txn.getAmount());
                acc->addTransaction(Transaction(nextTxnId++, REVERSAL, txn.getToAcc(), accNo, txn.getAmount()));
                counterpart->addTransaction(Transaction(nextTxnId++, REVERSAL, txn.getToAcc(), accNo, txn.getAmount()));

                std::cout << "  - [REVERSED TRANSFER_OUT] Txn #" << txn.getTxnId()
                          << " of PKR " << formatMoney(txn.getAmount()) << " refunded from Acc #"
                          << txn.getToAcc() << ".\n";
                success = true;
            } else {
                std::cout << "  - [SKIPPED] Cannot reverse Transfer #" << txn.getTxnId()
                          << ": Counterpart account unavailable or has insufficient balance.\n";
            }
        } else if (txn.getType() == TRANSFER_IN) {
            Account* counterpart = findByAccountNo(txn.getFromAcc());
            if (acc->getBalance() >= txn.getAmount()) {
                acc->withdraw(txn.getAmount());
                if (counterpart != nullptr) counterpart->deposit(txn.getAmount());
                txn.setReversed(true);

                if (counterpart != nullptr) {
                    DLNode<Transaction>* cNode = counterpart->getHistory().getTail();
                    while (cNode != nullptr) {
                        if (cNode->data.getType() == TRANSFER_OUT &&
                            cNode->data.getToAcc() == accNo &&
                            !cNode->data.isReversed() &&
                            std::abs(cNode->data.getAmount() - txn.getAmount()) < 0.001) {
                            cNode->data.setReversed(true);
                            break;
                        }
                        cNode = cNode->prev;
                    }
                    transferGraph.reduceEdge(counterpart->getVertexId(), acc->getVertexId(), txn.getAmount());
                    counterpart->addTransaction(Transaction(nextTxnId++, REVERSAL, accNo, txn.getFromAcc(), txn.getAmount()));
                }
                acc->addTransaction(Transaction(nextTxnId++, REVERSAL, accNo, txn.getFromAcc(), txn.getAmount()));
                std::cout << "  - [REVERSED TRANSFER_IN] Txn #" << txn.getTxnId()
                          << " of PKR " << formatMoney(txn.getAmount()) << " returned to Acc #"
                          << txn.getFromAcc() << ".\n";
                success = true;
            } else {
                std::cout << "  - [SKIPPED] Cannot reverse Transfer #" << txn.getTxnId()
                          << ": Insufficient balance in Account #" << accNo << ".\n";
            }
        }

        if (success) reversedCount++;
    }

    std::cout << "[SUMMARY] Successfully reversed " << reversedCount << " of " << collected
              << " targeted transactions. New Balance: PKR " << formatMoney(acc->getBalance()) << "\n";
    return reversedCount;
}

int BankSystem::detectFraudCycles() {
    std::cout << "\n======================================================\n";
    std::cout << "   RUNNING FRAUD DETECTION (ITERATIVE DFS ON GRAPH)   \n";
    std::cout << "======================================================\n";
    std::cout << "[ALGORITHM] White / Grey / Black color tracking using Stack<DFSFrame> (No recursion)\n";
    std::cout << "[CRITERIA]  Flagging circular transfer loops of length 3 to " << MAX_CYCLE_LENGTH
              << " (e.g. A -> B -> C -> A)\n";
    std::cout << "------------------------------------------------------\n";

    bool truncated = false;
    CycleRecord* records = transferGraph.detectCycles(3, MAX_CYCLE_LENGTH, MAX_CYCLES_REPORTED, &truncated);

    if (records == nullptr) {
        std::cout << "[RESULT] No suspicious circular money transfer cycles detected.\n";
        std::cout << "         The system transfer network is clean.\n";
        std::cout << "======================================================\n";
        return 0;
    }

    int cycleIndex = 1;
    CycleRecord* curr = records;
    while (curr != nullptr) {
        std::cout << "\n>>> [ALERT - FRAUD CYCLE #" << cycleIndex << " DETECTED!]\n";
        std::cout << "    Cycle Length:  " << curr->length << " hops\n";
        std::cout << "    Total Volume:  PKR " << formatMoney(curr->totalAmount) << "\n";
        std::cout << "    Circular Path of Accounts:\n";

        for (int i = 0; i <= curr->length; ++i) {
            int vId = curr->path[i];
            Account* acc = (vId >= 0 && vId < vertexCapacity) ? vertexToAccount[vId] : nullptr;
            if (acc != nullptr) {
                std::cout << "      [" << i << "] Acc #" << acc->getAccountNo()
                          << " (" << acc->getHolderName() << " | " << acc->getBankCode()
                          << " | CNIC: " << acc->getCnic() << ")";
            } else {
                std::cout << "      [" << i << "] Vertex " << vId;
            }
            if (i < curr->length) {
                std::cout << "\n             |\n             v (PKR "
                          << formatMoney(transferGraph.getEdgeAmount(curr->path[i], curr->path[i + 1]))
                          << ")\n";
            }
        }
        std::cout << "\n    Action Recommended: Freeze involved accounts and request AML verification.\n";
        curr = curr->next;
        cycleIndex++;
    }

    int found = cycleIndex - 1;
    std::cout << "\n[RESULT] " << found << " suspicious money cycle(s) found.\n";
    if (truncated) {
        std::cout << "[NOTE]   Search stopped early (limit of " << MAX_CYCLES_REPORTED
                  << " cycles or work budget reached); more cycles may exist.\n";
    }

    DirectedGraph::freeCycleRecords(records);
    std::cout << "======================================================\n";
    return found;
}

int BankSystem::getTopAccounts(int k, HeapItem* out) {
    int totalAcc = accounts.size();
    if (totalAcc == 0 || k <= 0) {
        return 0;
    }

    // Collect all accounts from AVL tree
    Account** allAccounts = new Account*[totalAcc];
    int collected = 0;
    accounts.collectInorder(allAccounts, collected);

    // Build array of HeapItem
    HeapItem* heapItems = new HeapItem[collected];
    for (int i = 0; i < collected; ++i) {
        heapItems[i] = HeapItem(allAccounts[i]->getAccountNo(), allAccounts[i]->getBalance());
    }

    // Build Max-Heap in O(n), then extract the top k in O(k log n)
    MaxHeap maxHeap(collected + 16);
    maxHeap.buildHeap(heapItems, collected);

    int actualCount = 0;
    maxHeap.topK(k, out, actualCount);

    delete[] allAccounts;
    delete[] heapItems;
    return actualCount;
}

void BankSystem::showTop10() {
    std::cout << "\n======================================================\n";
    std::cout << "   TOP 10 ACCOUNTS BY BALANCE (MAX-HEAP EXTRACTION)   \n";
    std::cout << "======================================================\n";

    HeapItem topList[10];
    int actualCount = getTopAccounts(10, topList);
    if (actualCount == 0) {
        std::cout << "[INFO] No accounts currently in the system.\n";
        return;
    }

    std::cout << "Rank | Account No  | Holder Name          | Bank | Balance (PKR)\n";
    std::cout << "-----+-------------+----------------------+------+--------------------\n";

    for (int i = 0; i < actualCount; ++i) {
        Account* acc = findByAccountNo(topList[i].accountNo);
        std::string name = (acc != nullptr) ? acc->getHolderName() : "Unknown";
        std::string bank = (acc != nullptr) ? acc->getBankCode() : "N/A";

        // Simple formatting
        if (name.length() > 20) name = name.substr(0, 17) + "...";
        while (name.length() < 20) name += " ";
        while (bank.length() < 4) bank += " ";
        std::string rank = "#" + std::to_string(i + 1);
        while (rank.length() < 4) rank += " ";

        std::cout << " " << rank << "| "
                  << topList[i].accountNo << " | "
                  << name << " | "
                  << bank << " | "
                  << formatMoney(topList[i].balance) << "\n";
    }

    std::cout << "======================================================\n";
}

bool BankSystem::saveAll(const std::string& customDir) {
    std::string dir = customDir.empty() ? resolveDataPath(dataDir) : resolveDataPath(customDir);
    std::string accPath = dir + "/accounts.dat";
    std::string txnPath = dir + "/transactions.dat";
    std::string reqPath = dir + "/pending.dat";

    std::ofstream accFile(accPath);
    if (!accFile.is_open()) {
        std::cout << "[ERROR] Could not open file for writing: " << accPath << "\n";
        return false;
    }

    std::ofstream txnFile(txnPath);
    if (!txnFile.is_open()) {
        std::cout << "[ERROR] Could not open file for writing: " << txnPath << "\n";
        accFile.close();
        return false;
    }

    int totalAcc = accounts.size();
    if (totalAcc > 0) {
        Account** allAcc = new Account*[totalAcc];
        int count = 0;
        accounts.collectInorder(allAcc, count);

        for (int i = 0; i < count; ++i) {
            accFile << allAcc[i]->toFileLine() << "\n";

            // Save transactions of this account
            DLNode<Transaction>* curr = allAcc[i]->getHistory().getHead();
            while (curr != nullptr) {
                txnFile << allAcc[i]->getAccountNo() << "|" << curr->data.toFileLine() << "\n";
                curr = curr->next;
            }
        }
        delete[] allAcc;
    }
    accFile.close();
    txnFile.close();

    // Save pending queue
    std::ofstream reqFile(reqPath);
    if (reqFile.is_open()) {
        Queue<TransferRequest> tempQueue = pendingTransfers; // uses copy constructor
        while (!tempQueue.isEmpty()) {
            TransferRequest req;
            tempQueue.dequeue(req);
            reqFile << req.toFileLine() << "\n";
        }
        reqFile.close();
    }

    std::cout << "[SUCCESS] Saved " << totalAcc << " accounts and persistence state to " << dir << "\n";
    return true;
}

bool BankSystem::loadAll(const std::string& customDir) {
    std::string dir = customDir.empty() ? resolveDataPath(dataDir) : resolveDataPath(customDir);
    std::string accPath = dir + "/accounts.dat";
    std::string txnPath = dir + "/transactions.dat";
    std::string reqPath = dir + "/pending.dat";

    std::ifstream accFile(accPath);
    if (!accFile.is_open()) {
        std::cout << "[WARN] No existing accounts file found at " << accPath << ". Starting clean.\n";
        return false;
    }

    // Clear existing data structures
    accounts.clear();
    cnicIndex.clear();
    pendingTransfers.clear();
    transferGraph.clear();
    for (int i = 0; i < vertexCapacity; ++i) {
        vertexToAccount[i] = nullptr;
    }

    // Reset ID counters so IDs continue from the newly loaded data, not from the old data
    nextAccountNo = 1000000001LL;
    nextTxnId = 5000000001LL;
    nextReqId = 7000000001LL;

    std::string line;
    int lineNo = 0;
    int accCount = 0;
    int accSkipped = 0;
    long long maxAccNo = nextAccountNo;

    // 1. accounts.dat: every field is checked strictly; a bad line is skipped with a warning
    while (std::getline(accFile, line)) {
        lineNo++;
        line = trim(line); // also removes '\r' from files saved with Windows line endings
        if (line.empty()) continue;

        std::string error;
        Account* acc = Account::fromFileLine(line, error);
        if (acc == nullptr) {
            warnSkippedLine(accPath, lineNo, error, accSkipped);
            continue;
        }
        if (findByAccountNo(acc->getAccountNo()) != nullptr) {
            warnSkippedLine(accPath, lineNo, "duplicate account number " + std::to_string(acc->getAccountNo()), accSkipped);
            delete acc;
            continue;
        }
        if (cnicIndex.find(acc->getCnic()) != nullptr) {
            warnSkippedLine(accPath, lineNo, "duplicate CNIC " + acc->getCnic(), accSkipped);
            delete acc;
            continue;
        }

        // Allocate vertex in graph
        int vId = transferGraph.addVertex();
        acc->setVertexId(vId);
        ensureVertexCapacity(vId + 1);
        vertexToAccount[vId] = acc;

        accounts.insert(acc->getAccountNo(), acc);
        cnicIndex.insert(acc->getCnic(), acc);

        if (acc->getAccountNo() >= maxAccNo) {
            maxAccNo = acc->getAccountNo() + 1;
        }
        accCount++;
    }
    accFile.close();
    reportHiddenWarnings(accPath, accSkipped);
    nextAccountNo = maxAccNo;

    // 2. transactions.dat: ownerAccNo|txnId|type|from|to|amount|time|reversed
    std::ifstream txnFile(txnPath);
    int txnCount = 0;
    int txnSkipped = 0;
    long long maxTxnId = nextTxnId;

    if (txnFile.is_open()) {
        lineNo = 0;
        while (std::getline(txnFile, line)) {
            lineNo++;
            line = trim(line);
            if (line.empty()) continue;

            size_t barPos = line.find('|');
            long long ownerAccNo = 0;
            if (barPos == std::string::npos || !parseWholeNumber(trimField(line.substr(0, barPos)), 18, ownerAccNo)) {
                warnSkippedLine(txnPath, lineNo, "invalid owner account number", txnSkipped);
                continue;
            }
            Account* owner = findByAccountNo(ownerAccNo);
            if (owner == nullptr) {
                warnSkippedLine(txnPath, lineNo, "owner account " + std::to_string(ownerAccNo) +
                                " is not in accounts.dat", txnSkipped);
                continue;
            }
            Transaction txn;
            std::string error;
            if (!Transaction::fromFileLine(line.substr(barPos + 1), txn, error)) {
                warnSkippedLine(txnPath, lineNo, error, txnSkipped);
                continue;
            }

            owner->addTransaction(txn);

            // If it's a TRANSFER_OUT and not reversed, rebuild graph edge!
            if (txn.getType() == TRANSFER_OUT && !txn.isReversed()) {
                Account* receiver = findByAccountNo(txn.getToAcc());
                if (receiver != nullptr) {
                    transferGraph.addEdge(owner->getVertexId(), receiver->getVertexId(), txn.getAmount());
                }
            }

            if (txn.getTxnId() >= maxTxnId) {
                maxTxnId = txn.getTxnId() + 1;
            }
            txnCount++;
        }
        txnFile.close();
        reportHiddenWarnings(txnPath, txnSkipped);
        nextTxnId = maxTxnId;
    }

    // 3. pending.dat: only PENDING requests go into the queue (COMPLETED / FAILED are history)
    std::ifstream reqFile(reqPath);
    int reqCount = 0;
    int reqSkipped = 0;
    long long maxReqId = nextReqId;

    if (reqFile.is_open()) {
        lineNo = 0;
        while (std::getline(reqFile, line)) {
            lineNo++;
            line = trim(line);
            if (line.empty()) continue;

            TransferRequest req;
            std::string error;
            if (!TransferRequest::fromFileLine(line, req, error)) {
                warnSkippedLine(reqPath, lineNo, error, reqSkipped);
                continue;
            }
            if (req.getStatus() == PENDING) {
                pendingTransfers.enqueue(req);
                reqCount++;
            }
            if (req.getReqId() >= maxReqId) {
                maxReqId = req.getReqId() + 1;
            }
        }
        reqFile.close();
        reportHiddenWarnings(reqPath, reqSkipped);
        nextReqId = maxReqId;
    }

    dataDir = dir; // later saves go back to the folder we loaded from
    std::cout << "[SUCCESS] Loaded " << accCount << " accounts, "
              << txnCount << " transactions, and "
              << reqCount << " pending queue requests from " << dir << "\n";
    int totalSkipped = accSkipped + txnSkipped + reqSkipped;
    if (totalSkipped > 0) {
        std::cout << "[WARN] " << totalSkipped << " invalid line(s) were skipped ("
                  << accSkipped << " account, " << txnSkipped << " transaction, "
                  << reqSkipped << " pending). The data in those lines was NOT loaded.\n";
    }
    return true;
}

std::string BankSystem::getDataDir() const {
    return dataDir;
}

int BankSystem::getAccountCount() const {
    return accounts.size();
}

int BankSystem::getPendingQueueSize() const {
    return pendingTransfers.size();
}

int BankSystem::getGraphVertexCount() const {
    return transferGraph.getVertexCount();
}

void BankSystem::printSystemDiagnostics() {
    std::cout << "\n======================================================\n";
    std::cout << "         DATA STRUCTURE DIAGNOSTICS & STATUS         \n";
    std::cout << "======================================================\n";
    std::cout << " 1. AVL Tree (Accounts Store):\n";
    std::cout << "    - Total Nodes (Accounts): " << accounts.size() << "\n";
    std::cout << "    - Tree Height:            " << accounts.getHeight() << "\n";
    std::cout << "    - Complexity:             O(log n) balanced search & insert\n";
    std::cout << " 2. Hash Table (CNIC Index):\n";
    std::cout << "    - Total Entries Indexed:  " << cnicIndex.size() << "\n";
    std::cout << "    - Table Capacity (Prime): " << cnicIndex.getCapacity() << "\n";
    std::cout << "    - Current Load Factor:    " << cnicIndex.loadFactor() << " (rehash at > 0.75)\n";
    std::cout << "    - Complexity:             O(1) average lookup\n";
    std::cout << " 3. Pending Queue (Inter-Bank Clearing):\n";
    std::cout << "    - Queued Requests:        " << pendingTransfers.size() << "\n";
    std::cout << "    - Complexity:             O(1) FIFO enqueue/dequeue\n";
    std::cout << " 4. Directed Graph (Money Transfer Network):\n";
    std::cout << "    - Vertices (Accounts):    " << transferGraph.getVertexCount() << "\n";
    std::cout << "    - Cycle Detection:        Iterative DFS (White/Grey/Black, Stack)\n";
    std::cout << " 5. Max-Heap:\n";
    std::cout << "    - Used for:               O(n) build, O(k log n) Top 10 balances\n";
    std::cout << " 6. Doubly Linked List:\n";
    std::cout << "    - Used for:               Per-account audit history & tail-first reversal\n";
    std::cout << " 7. Stack:\n";
    std::cout << "    - Used for:               LIFO reversal of last N transactions & DFS\n";
    std::cout << "======================================================\n";
}

void BankSystem::runMenu() {
    bool running = true;
    while (running) {
        std::cout << "\n";
        std::cout << "=================================================================\n";
        std::cout << "   AIR UNIVERSITY - CS 216L DATA STRUCTURES LAB SEMESTER PROJECT \n";
        std::cout << "   P15: BANK TRANSACTION SYSTEM WITH FRAUD DETECTION (GROUP 15)   \n";
        std::cout << "=================================================================\n";
        std::cout << " [1]  Create New Bank Account\n";
        std::cout << " [2]  Deposit Funds into Account\n";
        std::cout << " [3]  Withdraw Funds from Account\n";
        std::cout << " [4]  Transfer Funds (Intra-Bank or Queued Inter-Bank)\n";
        std::cout << " [5]  Process Pending Inter-Bank Transfers (Queue FIFO)\n";
        std::cout << " [6]  Lookup Account by Account Number (AVL Tree O(log n))\n";
        std::cout << " [7]  Lookup Account by CNIC (Hash Table O(1))\n";
        std::cout << " [8]  View Account Transaction History (Doubly Linked List)\n";
        std::cout << " [9]  Reverse Last N Transactions of Account (Stack LIFO)\n";
        std::cout << " [10] Run Fraud Detection (Graph Cycle Detection via Iterative DFS)\n";
        std::cout << " [11] Display Top 10 Accounts by Balance (Max-Heap)\n";
        std::cout << " [12] Delete / Close Account (AVL Tree & Hash Table Removal)\n";
        std::cout << " [13] View System Architecture & Data Structure Diagnostics\n";
        std::cout << " [14] Save Data to Files (accounts.dat, transactions.dat, pending.dat)\n";
        std::cout << " [15] Load Data from Files (default or another dataset folder)\n";
        std::cout << " [0]  Exit System\n";
        std::cout << "=================================================================\n";
        std::cout << "Enter your choice [0-15]: ";

        std::string inputChoice;
        if (!std::getline(std::cin, inputChoice)) {
            break;
        }
        if (inputChoice.empty()) continue;

        // Strict numeric check (Fix for C2: no "1abc" accepted)
        if (!isAllDigits(inputChoice)) {
            std::cout << "[ERROR] Invalid choice: Please enter digits only between 0 and 15.\n";
            continue;
        }

        long long choiceVal = -1;
        if (!isValidInteger(inputChoice, choiceVal) || choiceVal < 0 || choiceVal > 15) {
            std::cout << "[ERROR] Invalid choice: Number must be between 0 and 15.\n";
            continue;
        }
        int choice = static_cast<int>(choiceVal);

        switch (choice) {
            case 1: { // Create Account
                std::string cnic, name, bank;
                std::string balStr;
                double initDeposit = 0.0;

                std::cout << "\n--- CREATE NEW ACCOUNT ---\n";
                std::cout << "Enter 13-digit CNIC (no dashes): ";
                std::getline(std::cin, cnic);
                if (cnic.length() != 13 || !isAllDigits(cnic)) {
                    std::cout << "[ERROR] Invalid CNIC: Must be exactly 13 digits without dashes or letters.\n";
                    break;
                }

                std::cout << "Enter Account Holder Full Name: ";
                std::getline(std::cin, name);
                if (!isValidHolderName(trim(name))) {
                    std::cout << "[ERROR] Invalid name: Use 1-50 letters, spaces, '.', '-' or ' only.\n";
                    break;
                }

                std::cout << "Enter Bank Code (e.g. HBL, UBL, MEBL, MCB, BAFL, AIR): ";
                std::getline(std::cin, bank);
                std::string normalizedBank;
                if (!normalizeBankCode(bank, normalizedBank)) {
                    std::cout << "[ERROR] Invalid bank code: Use 2-8 letters or digits (e.g. HBL, UBL, MEBL).\n";
                    break;
                }

                std::cout << "Enter Initial Opening Deposit (PKR): ";
                std::getline(std::cin, balStr);
                if (!balStr.empty()) {
                    if (!isValidAmount(balStr, initDeposit)) {
                        std::cout << "[ERROR] Invalid opening deposit: Must be a non-negative number.\n";
                        break;
                    }
                }
                createAccount(cnic, name, bank, initDeposit);
                break;
            }
            case 2: { // Deposit
                std::string accStr, amtStr;
                std::cout << "\n--- DEPOSIT FUNDS ---\n";
                std::cout << "Enter Account Number: ";
                std::getline(std::cin, accStr);
                long long accNo = 0;
                if (!isValidInteger(accStr, accNo)) {
                    std::cout << "[ERROR] Invalid account number: Must be digits only.\n";
                    break;
                }

                std::cout << "Enter Deposit Amount (PKR): ";
                std::getline(std::cin, amtStr);
                double amt = 0.0;
                if (!isValidAmount(amtStr, amt) || amt <= 0.0) {
                    std::cout << "[ERROR] Invalid deposit amount: Must be a positive number.\n";
                    break;
                }
                deposit(accNo, amt);
                break;
            }
            case 3: { // Withdraw
                std::string accStr, amtStr;
                std::cout << "\n--- WITHDRAW FUNDS ---\n";
                std::cout << "Enter Account Number: ";
                std::getline(std::cin, accStr);
                long long accNo = 0;
                if (!isValidInteger(accStr, accNo)) {
                    std::cout << "[ERROR] Invalid account number: Must be digits only.\n";
                    break;
                }

                std::cout << "Enter Withdrawal Amount (PKR): ";
                std::getline(std::cin, amtStr);
                double amt = 0.0;
                if (!isValidAmount(amtStr, amt) || amt <= 0.0) {
                    std::cout << "[ERROR] Invalid withdrawal amount: Must be a positive number.\n";
                    break;
                }
                withdraw(accNo, amt);
                break;
            }
            case 4: { // Transfer
                std::string fromStr, toStr, amtStr;
                std::cout << "\n--- TRANSFER FUNDS ---\n";
                std::cout << "Enter Sender Account Number: ";
                std::getline(std::cin, fromStr);
                std::cout << "Enter Receiver Account Number: ";
                std::getline(std::cin, toStr);
                long long fromNo = 0, toNo = 0;
                if (!isValidInteger(fromStr, fromNo) || !isValidInteger(toStr, toNo)) {
                    std::cout << "[ERROR] Invalid account number: Sender and receiver must contain digits only.\n";
                    break;
                }

                std::cout << "Enter Transfer Amount (PKR): ";
                std::getline(std::cin, amtStr);
                double amt = 0.0;
                if (!isValidAmount(amtStr, amt) || amt <= 0.0) {
                    std::cout << "[ERROR] Invalid transfer amount: Must be a positive number.\n";
                    break;
                }
                transfer(fromNo, toNo, amt);
                break;
            }
            case 5: { // Process Pending Queue
                processPendingTransfers();
                break;
            }
            case 6: { // Lookup by Acc No (AVL Tree)
                std::string accStr;
                std::cout << "\n--- LOOKUP ACCOUNT BY NUMBER (AVL TREE) ---\n";
                std::cout << "Enter Account Number: ";
                std::getline(std::cin, accStr);
                long long accNo = 0;
                if (!isValidInteger(accStr, accNo)) {
                    std::cout << "[ERROR] Invalid account number format: Must contain digits only.\n";
                    break;
                }
                Account* acc = findByAccountNo(accNo);
                if (acc != nullptr) {
                    std::cout << "\n>>> ACCOUNT DETAILS FOUND (via AVL Tree O(log n)):\n";
                    std::cout << "    Account Number: " << acc->getAccountNo() << "\n";
                    std::cout << "    Holder Name:    " << acc->getHolderName() << "\n";
                    std::cout << "    CNIC:           " << acc->getCnic() << "\n";
                    std::cout << "    Bank Code:      " << acc->getBankCode() << "\n";
                    std::cout << "    Current Balance: PKR " << formatMoney(acc->getBalance()) << "\n";
                    std::cout << "    Graph Vertex ID: " << acc->getVertexId() << "\n";
                    std::cout << "    Total Recorded Txns: " << acc->getHistory().getSize() << "\n";
                } else {
                    std::cout << "[ERROR] Account #" << accNo << " not found in the AVL tree.\n";
                }
                break;
            }
            case 7: { // Lookup by CNIC (Hash Table)
                std::string cnic;
                std::cout << "\n--- LOOKUP ACCOUNT BY CNIC (HASH TABLE) ---\n";
                std::cout << "Enter 13-digit CNIC: ";
                std::getline(std::cin, cnic);
                if (cnic.length() != 13 || !isAllDigits(cnic)) {
                    std::cout << "[ERROR] Invalid CNIC: Must be exactly 13 digits without dashes or letters.\n";
                    break;
                }
                Account* acc = findByCnic(cnic);
                if (acc != nullptr) {
                    std::cout << "\n>>> ACCOUNT DETAILS FOUND (via Hash Table O(1) avg):\n";
                    std::cout << "    Account Number: " << acc->getAccountNo() << "\n";
                    std::cout << "    Holder Name:    " << acc->getHolderName() << "\n";
                    std::cout << "    CNIC:           " << acc->getCnic() << "\n";
                    std::cout << "    Bank Code:      " << acc->getBankCode() << "\n";
                    std::cout << "    Current Balance: PKR " << formatMoney(acc->getBalance()) << "\n";
                    std::cout << "    Graph Vertex ID: " << acc->getVertexId() << "\n";
                } else {
                    std::cout << "[ERROR] No account found with CNIC " << cnic << " in Hash Table.\n";
                }
                break;
            }
            case 8: { // View History (DLL)
                std::string accStr;
                std::cout << "\n--- VIEW TRANSACTION HISTORY (DOUBLY LINKED LIST) ---\n";
                std::cout << "Enter Account Number: ";
                std::getline(std::cin, accStr);
                long long accNo = 0;
                if (!isValidInteger(accStr, accNo)) {
                    std::cout << "[ERROR] Invalid account number format: Must contain digits only.\n";
                    break;
                }
                Account* acc = findByAccountNo(accNo);
                if (acc != nullptr) {
                    DoublyLinkedList<Transaction>& hist = acc->getHistory();
                    std::cout << "\nAccount #" << accNo << " (" << acc->getHolderName()
                              << ") Transaction History [Total: " << hist.getSize() << "]:\n";
                    std::cout << "Choose display order: [1] Forward (Oldest to Newest)  [2] Backward (Newest to Oldest): ";
                    std::string orderChoice;
                    std::getline(std::cin, orderChoice);

                    if (orderChoice == "2") {
                        std::cout << "\n--- History (Backward: Newest First) ---\n";
                        DLNode<Transaction>* curr = hist.getTail();
                        int idx = 1;
                        while (curr != nullptr) {
                            std::cout << "  " << idx++ << ". " << curr->data.describe() << "\n";
                            curr = curr->prev;
                        }
                    } else {
                        std::cout << "\n--- History (Forward: Chronological Order) ---\n";
                        DLNode<Transaction>* curr = hist.getHead();
                        int idx = 1;
                        while (curr != nullptr) {
                            std::cout << "  " << idx++ << ". " << curr->data.describe() << "\n";
                            curr = curr->next;
                        }
                    }
                } else {
                    std::cout << "[ERROR] Account #" << accNo << " not found.\n";
                }
                break;
            }
            case 9: { // Reverse Last N (Stack LIFO)
                std::string accStr, nStr;
                std::cout << "\n--- REVERSE LAST N TRANSACTIONS (STACK LIFO) ---\n";
                std::cout << "Enter Account Number: ";
                std::getline(std::cin, accStr);
                long long accNo = 0;
                if (!isValidInteger(accStr, accNo)) {
                    std::cout << "[ERROR] Invalid account number format: Must contain digits only.\n";
                    break;
                }

                std::cout << "Enter number of transactions to reverse (N): ";
                std::getline(std::cin, nStr);
                long long nVal = 0;
                if (!isValidInteger(nStr, nVal) || nVal <= 0 || nVal > 1000000) {
                    std::cout << "[ERROR] Invalid count (N): Must be a positive integer.\n";
                    break;
                }
                reverseLastN(accNo, static_cast<int>(nVal));
                break;
            }
            case 10: { // Detect Fraud Cycles
                detectFraudCycles();
                break;
            }
            case 11: { // Show Top 10 (Max-Heap)
                showTop10();
                break;
            }
            case 12: { // Delete / Close Account
                std::string accStr;
                std::cout << "\n--- DELETE / CLOSE ACCOUNT (AVL TREE & HASH TABLE REMOVAL) ---\n";
                std::cout << "Enter Account Number to close: ";
                std::getline(std::cin, accStr);
                long long accNo = 0;
                if (!isValidInteger(accStr, accNo)) {
                    std::cout << "[ERROR] Invalid account number format: Must contain digits only.\n";
                    break;
                }
                deleteAccount(accNo);
                break;
            }
            case 13: { // Diagnostics
                printSystemDiagnostics();
                break;
            }
            case 14: { // Save
                saveAll();
                break;
            }
            case 15: { // Load (default folder, or any folder e.g. an instructor-supplied dataset)
                std::string folder;
                std::cout << "\n--- LOAD DATA FROM FILES ---\n";
                std::cout << "Folder must contain accounts.dat (transactions.dat and pending.dat are optional).\n";
                std::cout << "Enter data folder path (press Enter for current: " << dataDir << "): ";
                std::getline(std::cin, folder);
                folder = trim(folder);
                if (folder.find('|') != std::string::npos) {
                    std::cout << "[ERROR] Invalid folder path.\n";
                    break;
                }
                loadAll(folder);
                break;
            }
            case 0: { // Exit
                std::cout << "\nSaving all system data before exit...\n";
                saveAll();
                std::cout << "Exiting Bank Transaction System. Goodbye!\n";
                running = false;
                break;
            }
            default: {
                std::cout << "[ERROR] Unknown option. Please choose between 0 and 15.\n";
                break;
            }
        }
    }
}
