#ifndef TRANSFER_REQUEST_H
#define TRANSFER_REQUEST_H

#include <iostream>
#include <string>
#include <ctime>

enum TransferStatus {
    PENDING = 0,
    COMPLETED = 1,
    FAILED = 2
};

/**
 * @brief Represents an inter-bank money transfer request queued for processing.
 * @details Processed in FIFO order from Queue<TransferRequest>.
 * @note Complies with CS 216L constraints: No STL containers used.
 */
class TransferRequest {
private:
    long long reqId;
    long long fromAcc;
    long long toAcc;
    std::string fromBank;
    std::string toBank;
    double amount;
    time_t createdAt;
    TransferStatus status;

public:
    TransferRequest();
    TransferRequest(long long id, long long from, long long to,
                    const std::string& fBank, const std::string& tBank,
                    double amt, time_t created = 0, TransferStatus st = PENDING);

    long long getReqId() const;
    long long getFromAcc() const;
    long long getToAcc() const;
    std::string getFromBank() const;
    std::string getToBank() const;
    double getAmount() const;
    time_t getCreatedAt() const;
    TransferStatus getStatus() const;

    void setStatus(TransferStatus st);

    std::string statusToString() const;
    static TransferStatus stringToStatus(const std::string& str);

    std::string toFileLine() const;
    // Returns a request with id 0 if the line is invalid.
    static TransferRequest fromFileLine(const std::string& line);
    // Strict version: returns false and says WHY in 'error' if any field is invalid.
    static bool fromFileLine(const std::string& line, TransferRequest& out, std::string& error);
};

#endif // TRANSFER_REQUEST_H
