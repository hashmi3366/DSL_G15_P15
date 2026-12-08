#if __has_include("TransferRequest.h")
#include "TransferRequest.h"
#elif __has_include("../include/TransferRequest.h")
#include "../include/TransferRequest.h"
#elif __has_include("include/TransferRequest.h")
#include "include/TransferRequest.h"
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

static std::string formatMoneyReq(double amount) {
    if (std::isnan(amount) || std::isinf(amount)) return "0.00";
    if (amount < 0.0) return "-" + formatMoneyReq(-amount);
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

TransferRequest::TransferRequest()
    : reqId(0), fromAcc(0), toAcc(0), fromBank(""), toBank(""), amount(0.0), createdAt(0), status(PENDING) {}

TransferRequest::TransferRequest(long long id, long long from, long long to,
                                 const std::string& fBank, const std::string& tBank,
                                 double amt, time_t created, TransferStatus st)
    : reqId(id), fromAcc(from), toAcc(to), fromBank(fBank), toBank(tBank), amount(amt), status(st) {
    if (created == 0) {
        createdAt = std::time(nullptr);
    } else {
        createdAt = created;
    }
}

long long TransferRequest::getReqId() const {
    return reqId;
}

long long TransferRequest::getFromAcc() const {
    return fromAcc;
}

long long TransferRequest::getToAcc() const {
    return toAcc;
}

std::string TransferRequest::getFromBank() const {
    return fromBank;
}

std::string TransferRequest::getToBank() const {
    return toBank;
}

double TransferRequest::getAmount() const {
    return amount;
}

time_t TransferRequest::getCreatedAt() const {
    return createdAt;
}

TransferStatus TransferRequest::getStatus() const {
    return status;
}

void TransferRequest::setStatus(TransferStatus st) {
    status = st;
}

std::string TransferRequest::statusToString() const {
    switch (status) {
        case PENDING: return "PENDING";
        case COMPLETED: return "COMPLETED";
        case FAILED: return "FAILED";
        default: return "UNKNOWN";
    }
}

TransferStatus TransferRequest::stringToStatus(const std::string& str) {
    if (str == "PENDING") return PENDING;
    if (str == "COMPLETED") return COMPLETED;
    if (str == "FAILED") return FAILED;
    return PENDING;
}

std::string TransferRequest::toFileLine() const {
    // Format: reqId|fromAcc|toAcc|fromBank|toBank|amount|createdAt|status
    return std::to_string(reqId) + "|" +
           std::to_string(fromAcc) + "|" +
           std::to_string(toAcc) + "|" +
           fromBank + "|" +
           toBank + "|" +
           formatMoneyReq(amount) + "|" +
           std::to_string(createdAt) + "|" +
           statusToString();
}

TransferRequest TransferRequest::fromFileLine(const std::string& line) {
    TransferRequest req;
    std::string ignored;
    if (!fromFileLine(line, req, ignored)) {
        return TransferRequest(0, 0, 0, "", "", 0.0, 0, FAILED);
    }
    return req;
}

// Strict reader for: reqId|fromAcc|toAcc|fromBank|toBank|amount|createdAt|status
bool TransferRequest::fromFileLine(const std::string& line, TransferRequest& out, std::string& error) {
    std::string f[8];
    int n = splitFields(line, f, 8);
    if (n != 8) {
        error = "expected 8 fields (reqId|from|to|fromBank|toBank|amount|time|status) but found " +
                std::to_string(n);
        return false;
    }

    long long id = 0;
    long long from = 0;
    long long to = 0;
    if (!parseWholeNumber(f[0], 18, id) || id <= 0) {
        error = "invalid request id " + quoteField(f[0]);
        return false;
    }
    if (!parseWholeNumber(f[1], 18, from) || from <= 0) {
        error = "invalid sender account " + quoteField(f[1]);
        return false;
    }
    if (!parseWholeNumber(f[2], 18, to) || to <= 0) {
        error = "invalid receiver account " + quoteField(f[2]);
        return false;
    }
    std::string fBank;
    std::string tBank;
    if (!parseBankCodeField(f[3], fBank)) {
        error = "invalid sender bank code " + quoteField(f[3]);
        return false;
    }
    if (!parseBankCodeField(f[4], tBank)) {
        error = "invalid receiver bank code " + quoteField(f[4]);
        return false;
    }
    double amt = 0.0;
    if (!parseMoneyField(f[5], FILE_MAX_AMOUNT, amt) || amt <= 0.0) {
        error = "invalid amount " + quoteField(f[5]) +
                " (must be more than 0 and at most 999999999999.99, max 2 decimals)";
        return false;
    }
    long long created = 0;
    if (!parseWholeNumber(f[6], 12, created)) {
        error = "invalid timestamp " + quoteField(f[6]);
        return false;
    }
    if (f[7] != "PENDING" && f[7] != "COMPLETED" && f[7] != "FAILED") {
        error = "unknown status " + quoteField(f[7]) + " (must be PENDING, COMPLETED or FAILED)";
        return false;
    }

    out = TransferRequest(id, from, to, fBank, tBank, amt,
                          static_cast<time_t>(created == 0 ? 1 : created), stringToStatus(f[7]));
    error = "";
    return true;
}
