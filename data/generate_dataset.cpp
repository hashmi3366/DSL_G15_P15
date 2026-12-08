// ==============================================================================
//  CS 216L P15 - Dataset Generator (1,000+ records)
//  Writes accounts.dat, transactions.dat and pending.dat in the format that
//  BankSystem::loadAll() reads.
//
//  Usage (run from the project root):
//    data/generate_dataset                      -> 1200 accounts into data/ (seed 2026)
//    data/generate_dataset 5000                 -> 5000 accounts into data/
//    data/generate_dataset 5000 mydata 42       -> 5000 accounts into mydata/ with seed 42
//  The output folder must already exist.
//
//  Every balance in accounts.dat equals the sum of that account's history in
//  transactions.dat, because accounts.dat is written LAST (after all transactions).
// ==============================================================================
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>

// Lists for realistic Pakistani test data generation
const char* firstNames[] = {
    "Abdul", "Muhammad", "Ali", "Hassan", "Hussain", "Ahmed", "Hamza", "Bilal",
    "Usman", "Saad", "Zain", "Omer", "Tariq", "Fatima", "Ayesha", "Zainab",
    "Maryam", "Meerab", "Romaisa", "Jaweria", "Maham", "Alishba", "Eman", "Hafsah"
};
const int firstNameCount = sizeof(firstNames) / sizeof(firstNames[0]);

const char* lastNames[] = {
    "Hashmi", "Siddiqui", "Yaseen", "Khan", "Malik", "Riaz", "Shahid", "Kazmi",
    "Ahmed", "Tahir", "Abbas", "Iqbal", "Farooqi", "Ameer", "Sheikh", "Somra"
};
const int lastNameCount = sizeof(lastNames) / sizeof(lastNames[0]);

const char* bankCodes[] = {
    "HBL", "UBL", "MEBL", "MCB", "BAFL", "NBP", "AIR"
};
const int bankCount = sizeof(bankCodes) / sizeof(bankCodes[0]);

static std::string formatMoneyGen(double amount) {
    if (amount < 0.0) return "-" + formatMoneyGen(-amount);
    long long totalCents = static_cast<long long>(amount * 100.0 + 0.5);
    long long whole = totalCents / 100;
    long long cents = totalCents % 100;
    std::string s = std::to_string(whole) + ".";
    if (cents < 10) s += "0";
    s += std::to_string(cents);
    return s;
}

// ---- Shared generator state (kept simple: plain arrays, no STL) ----
static long long* accNos = nullptr;
static double* balances = nullptr;
static long long txnIdCounter = 5000000001LL;
static long long clockTime = 0;        // strictly increasing timestamp for every transaction
static std::ofstream txnFile;

static long long nextTime() {
    clockTime += 60 + std::rand() % 600; // 1 to 11 minutes after the previous transaction
    return clockTime;
}

// Line format: ownerAccNo|txnId|type|fromAcc|toAcc|amount|timestamp|reversed
static void writeDeposit(int idx, double amt) {
    balances[idx] += amt;
    txnFile << accNos[idx] << "|" << (txnIdCounter++) << "|DEPOSIT|0|"
            << accNos[idx] << "|" << formatMoneyGen(amt) << "|" << nextTime() << "|0\n";
}

static void writeWithdraw(int idx, double amt) {
    balances[idx] -= amt;
    txnFile << accNos[idx] << "|" << (txnIdCounter++) << "|WITHDRAW|"
            << accNos[idx] << "|0|" << formatMoneyGen(amt) << "|" << nextTime() << "|0\n";
}

// A completed transfer writes TRANSFER_OUT in the sender's history and TRANSFER_IN in the receiver's
static void writeTransfer(int from, int to, double amt) {
    balances[from] -= amt;
    balances[to] += amt;
    long long t = nextTime();
    long long outId = txnIdCounter++;
    long long inId = txnIdCounter++;
    txnFile << accNos[from] << "|" << outId << "|TRANSFER_OUT|"
            << accNos[from] << "|" << accNos[to] << "|" << formatMoneyGen(amt) << "|" << t << "|0\n";
    txnFile << accNos[to] << "|" << inId << "|TRANSFER_IN|"
            << accNos[from] << "|" << accNos[to] << "|" << formatMoneyGen(amt) << "|" << t << "|0\n";
}

// Plants a fraud ring nodes[0] -> nodes[1] -> ... -> nodes[len-1] -> nodes[0].
// If a sender cannot afford the hop, a cash deposit is made first (this is how layering starts).
static bool plantRing(const int* nodes, int len, double amt, int totalAccounts, const char* label) {
    for (int i = 0; i < len; ++i) {
        if (nodes[i] >= totalAccounts) {
            std::cout << "[SKIP] " << label << ": needs more accounts than generated.\n";
            return false;
        }
    }
    std::cout << "[EMBEDDING " << label << " (" << len << " hops)]: ";
    for (int i = 0; i < len; ++i) {
        int from = nodes[i];
        int to = nodes[(i + 1) % len];
        if (balances[from] < amt) {
            writeDeposit(from, (amt - balances[from]) + 5000.0);
        }
        writeTransfer(from, to, amt);
        std::cout << "#" << accNos[from] << " -> ";
    }
    std::cout << "#" << accNos[nodes[0]] << " (PKR " << formatMoneyGen(amt) << " per hop)\n";
    return true;
}

int main(int argc, char* argv[]) {
    std::cout << "=========================================================\n";
    std::cout << "  AIR UNIVERSITY CS 216L - DATASET GENERATOR (1,000+ RECORDS) \n";
    std::cout << "  Generates accounts.dat, transactions.dat, and pending.dat  \n";
    std::cout << "=========================================================\n";

    // ---- Read optional arguments: [numAccounts] [outputDir] [seed] ----
    int totalAccounts = 1200; // Exceeds the 1,000 record requirement
    std::string outDir = "data";
    unsigned int seed = 2026;  // fixed seed -> same dataset every run (on the same compiler)

    if (argc > 1) {
        std::string countArg = argv[1];
        bool digitsOnly = !countArg.empty() && countArg.length() <= 7;
        for (char c : countArg) {
            if (c < '0' || c > '9') digitsOnly = false;
        }
        if (!digitsOnly || std::atoi(countArg.c_str()) < 10) {
            std::cerr << "[ERROR] numAccounts must be a whole number between 10 and 9999999.\n";
            std::cerr << "Usage: generate_dataset [numAccounts] [outputDir] [seed]\n";
            return 1;
        }
        totalAccounts = std::atoi(countArg.c_str());
    }
    if (argc > 2) {
        outDir = argv[2];
    }
    if (argc > 3) {
        seed = static_cast<unsigned int>(std::strtoul(argv[3], nullptr, 10));
    }
    std::srand(seed);

    std::string accPath = outDir + "/accounts.dat";
    std::string txnPath = outDir + "/transactions.dat";
    std::string reqPath = outDir + "/pending.dat";

    txnFile.open(txnPath.c_str());
    std::ofstream reqFile(reqPath.c_str());
    if (!txnFile.is_open() || !reqFile.is_open()) {
        std::cerr << "[ERROR] Could not open output files in '" << outDir
                  << "/'. Run from the project root and make sure the folder exists.\n";
        return 1;
    }

    // Arrays to hold generated account details in memory during dataset creation
    accNos = new long long[totalAccounts];
    balances = new double[totalAccounts];
    std::string* cnics = new std::string[totalAccounts];
    std::string* names = new std::string[totalAccounts];
    std::string* banks = new std::string[totalAccounts];

    long long baseAccountNo = 1000000001LL;
    long long reqIdCounter = 7000000001LL;
    // History starts at a fixed date (1 Oct 2026, 00:00 PKT) so the same seed always gives the same files
    clockTime = 1790794800LL;

    // Step 1: Create accounts in memory, each with an opening deposit
    for (int i = 0; i < totalAccounts; ++i) {
        accNos[i] = baseAccountNo + i;
        balances[i] = 0.0;

        // Distinct 13-digit CNIC: 35201 prefix + (i * 137 + random 1..99). Since the random part is
        // always smaller than 137, two accounts can never get the same CNIC.
        long long cnicNum = 3520100000000LL + (i * 137LL + (std::rand() % 99 + 1));
        cnics[i] = std::to_string(cnicNum);

        std::string fname = firstNames[std::rand() % firstNameCount];
        std::string lname = lastNames[std::rand() % lastNameCount];
        names[i] = fname + " " + lname;
        banks[i] = bankCodes[std::rand() % bankCount];

        // Realistic opening balances: PKR 20,000 to PKR 1,500,000
        writeDeposit(i, 20000.0 + (std::rand() % 14800) * 100.0);
    }
    std::cout << "[DONE] Created " << totalAccounts << " accounts with opening deposits\n";

    // Step 2: Random deposits, withdrawals and same-bank transfers
    const int RANDOM_TXNS = totalAccounts * 2;
    int written = 0;
    for (int t = 0; t < RANDOM_TXNS; ++t) {
        int accIdx = std::rand() % totalAccounts;
        int action = std::rand() % 3; // 0 = Deposit, 1 = Withdraw, 2 = Intra-bank Transfer

        if (action == 0) {
            writeDeposit(accIdx, 1000.0 + (std::rand() % 50) * 500.0);
            written++;
        } else if (action == 1) {
            double amt = 500.0 + (std::rand() % 30) * 500.0;
            if (balances[accIdx] >= amt + 2000.0) {
                writeWithdraw(accIdx, amt);
                written++;
            }
        } else {
            int targetIdx = std::rand() % totalAccounts;
            double amt = 2000.0 + (std::rand() % 40) * 500.0;
            if (targetIdx != accIdx && banks[accIdx] == banks[targetIdx] &&
                balances[accIdx] >= amt + 2000.0) {
                writeTransfer(accIdx, targetIdx, amt);
                written++;
            }
        }
    }
    std::cout << "[DONE] Generated " << written << " random deposits, withdrawals and transfers\n";

    // Step 3: Embed known fraud rings (directed cycles of length >= 3)
    int ring1[] = {5, 12, 25};                 // Accounts 1000000006 -> ...013 -> ...026
    int ring2[] = {100, 105, 110, 115};
    int ring3[] = {200, 210, 220, 230, 240};
    int ring4[] = {300, 310, 320};             // plus a direct 300 -> 320 transfer below
    plantRing(ring1, 3, 850000.0, totalAccounts, "FRAUD RING 1");
    plantRing(ring2, 4, 1250000.0, totalAccounts, "FRAUD RING 2");
    plantRing(ring3, 5, 450000.0, totalAccounts, "FRAUD RING 3");
    if (plantRing(ring4, 3, 600000.0, totalAccounts, "FRAUD RING 4")) {
        // Extra direct transfer 300 -> 320 creates a 2-way swap 300 <-> 320 next to ring 4.
        // A plain back-edge DFS can miss ring 4 in this shape; our cycle search must still find it.
        if (balances[300] < 150000.0) writeDeposit(300, 155000.0 - balances[300]);
        writeTransfer(300, 320, 150000.0);
        std::cout << "[EMBEDDING] Direct transfer #" << accNos[300] << " -> #" << accNos[320]
                  << " (hides ring 4 from a simple back-edge search)\n";
    }

    // Step 4: Pending inter-bank transfers (different banks), processed later from the queue
    const int PENDING_TRANSFERS = 60;
    for (int p = 0; p < PENDING_TRANSFERS; ++p) {
        int fromIdx = std::rand() % totalAccounts;
        int toIdx = std::rand() % totalAccounts;
        while (toIdx == fromIdx || banks[fromIdx] == banks[toIdx]) {
            toIdx = std::rand() % totalAccounts;
        }

        double amt = 5000.0 + (std::rand() % 30) * 1000.0;
        long long reqTime = nextTime();

        // Format: reqId|fromAcc|toAcc|fromBank|toBank|amount|createdAt|status
        reqFile << (reqIdCounter++) << "|"
                << accNos[fromIdx] << "|"
                << accNos[toIdx] << "|"
                << banks[fromIdx] << "|"
                << banks[toIdx] << "|"
                << formatMoneyGen(amt) << "|"
                << reqTime << "|PENDING\n";
    }
    std::cout << "[DONE] Generated " << PENDING_TRANSFERS << " pending inter-bank transfers\n";

    txnFile.close();
    reqFile.close();

    // Step 5: Write accounts LAST so every balance matches its full transaction history
    // Format: accountNo|cnic|holderName|bankCode|balance|vertexId
    std::ofstream accFile(accPath.c_str());
    if (!accFile.is_open()) {
        std::cerr << "[ERROR] Could not write " << accPath << "\n";
    } else {
        for (int i = 0; i < totalAccounts; ++i) {
            accFile << accNos[i] << "|" << cnics[i] << "|" << names[i] << "|"
                    << banks[i] << "|" << formatMoneyGen(balances[i]) << "|" << i << "\n";
        }
        accFile.close();
        std::cout << "[DONE] Wrote " << totalAccounts << " accounts with final balances to " << accPath << "\n";
    }

    delete[] accNos;
    delete[] balances;
    delete[] cnics;
    delete[] names;
    delete[] banks;
    accNos = nullptr;
    balances = nullptr;

    std::cout << "=========================================================\n";
    std::cout << "  DATASET GENERATION COMPLETE (seed " << seed << ", folder " << outDir << ")\n";
    std::cout << "=========================================================\n";
    return 0;
}
