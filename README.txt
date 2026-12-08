================================================================================
 AIR UNIVERSITY, ISLAMABAD
 Department of Computer Science | CS 216L Data Structures Lab
 Semester Project (Fall 2026 / Lab-1969)
 Project P15: Bank Transaction System with Fraud Detection
 Group 15 (Section BSCS-3-B)
 Instructor: Mr. Shakir Hussain
================================================================================

1. GROUP MEMBERS & ROLES
--------------------------------------------------------------------------------
1. Abdul Rehman Hashmi         (Reg ID: 2504763) - Group Leader / Core Architect
   Email: 2504763@students.au.edu.pk
   Contribution: AVL Tree, Hash Table (separate chaining & auto-rehash), Account class,
                 strict field parsing (ParseUtils.h), dataset generator and dataset,
                 build/run scripts, README.

2. Muhammad Abdullah Siddiqui  (Reg ID: 2501233) - Member / Systems Engineer
   Email: 2501233@students.au.edu.pk
   Contribution: Directed Graph & iterative DFS fraud-cycle search, BankSystem
                 controller (transfers, reversal, delete, save/load, menu), main.cpp,
                 DataPath.h, report and screenshots.

3. Meerab Yaseen               (Reg ID: 2501372) - Member / Algorithm Engineer
   Email: 2501372@students.au.edu.pk
   Contribution: Transaction class, Doubly Linked List, linked FIFO Queue (inter-bank
                 clearing), TransferRequest class, dynamic-array Stack, Max-Heap
                 (buildHeap, extractMax, topK), automated test suite (154 assertions).

The full "who wrote which file and function" table is in docs/Report.pdf (Section 12).


2. LINKS
--------------------------------------------------------------------------------
- GitHub repository (private, instructor added as collaborator):
   https://github.com/hashmi3366/DSL_G15_P15.git
- Demo video (5-7 minutes, every member speaks, unlisted YouTube / Google Drive):
    https://drive.google.com/file/d/1OLe3lk7d4oBDCnVWFkF0KEzpWCCYjUY4/view?usp=drive_link


3. SUBMISSION
--------------------------------------------------------------------------------
- Archive name (RAR only - ZIP/7z are not accepted):
    DSL_G15_P15_2504763_2501233_2501372.rar
- Submitted to BOTH Google Classroom ("DS Lab Project") and the instructor's
  portfolio website. The two uploads must be the identical file.
- SHA-256 of the RAR (post it as a PRIVATE comment on the GCR assignment):
    certutil -hashfile DSL_G15_P15_2504763_2501233_2501372.rar SHA256


4. COMPILE COMMANDS (g++, C++17)
--------------------------------------------------------------------------------
Run every command from the project root (the folder that contains src/ and data/).

  Main program:
    g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp -o bank_system

  Test suite:
    g++ -std=c++17 -Wall -Wextra -Iinclude tests/test_suite.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp -o run_tests

  Dataset generator:
    g++ -std=c++17 -Wall -Wextra data/generate_dataset.cpp -o data/generate_dataset

  Shortcuts: "make" (Makefile), "./build.sh" (Linux/macOS) or "build.bat" (Windows).
  On Windows the outputs are bank_system.exe, run_tests.exe, data/generate_dataset.exe.


5. RUN STEPS
--------------------------------------------------------------------------------
  ./bank_system                    Interactive menu (loads data/ automatically)
  ./bank_system --demo             Automated walkthrough of every feature, no input needed
  ./bank_system --data <folder>    Load a different dataset folder (e.g. one from the instructor)
  ./run_tests                      Runs 154 automated test assertions (needs data/ and tests/tmp_data/)
  ./data/generate_dataset          Rebuild data/ with 1,200 accounts (fixed seed 2026)
  ./data/generate_dataset 5000 mydata 42
                                   5,000 accounts into the existing folder mydata/ with seed 42

  Windows: double-click build.bat, then run.bat / run_demo.bat / run_tests.bat.

  Menu options:
    [1] Create account            [9]  Reverse last N transactions (Stack)
    [2] Deposit                   [10] Fraud detection (Graph cycle search)
    [3] Withdraw                  [11] Top 10 accounts by balance (Max-Heap)
    [4] Transfer (same bank =     [12] Delete / close account
        immediate, other bank =   [13] Data structure diagnostics
        queued)                   [14] Save data to files
    [5] Process inter-bank queue  [15] Load data (default or another folder)
    [6] Find by account number    [0]  Save and exit
        (AVL)
    [7] Find by CNIC (Hash Table)
    [8] Transaction history (DLL, forward or backward)

  Note: option 0 saves to the current data folder. To restore the original
  dataset afterwards, run ./data/generate_dataset again.


6. DATA FILE FORMAT (for loading any dataset with --data or option 15)
--------------------------------------------------------------------------------
  accounts.dat      accountNo|cnic(13 digits)|holderName|bankCode|balance|vertexId
  transactions.dat  ownerAccountNo|txnId|type|fromAcc|toAcc|amount|unixTime|reversed(0/1)
                    type = DEPOSIT, WITHDRAW, TRANSFER_OUT, TRANSFER_IN or REVERSAL
  pending.dat       reqId|fromAcc|toAcc|fromBank|toBank|amount|unixTime|PENDING

  Only accounts.dat is required. Blank lines and Windows (CRLF) line endings are
  fine. Every field is checked strictly; a line with ANY invalid value is skipped
  with a warning that names the file, the line number and the reason. Bad values
  are never "fixed" silently. For example, these are all skipped:
    - balance that is negative, above 1000000000000.00, written as 1e9, or empty
    - CNIC that is not exactly 13 digits (letters, 3 digits, ...)
    - non-numeric last field (vertexId / count), empty or invalid bank code
    - wrong number of fields, duplicate account number or CNIC
    - unknown transaction type, amount <= 0, reversed flag other than 0/1
    - transaction whose owner account is not in accounts.dat
    - pending request with an unknown status or invalid amount/bank code
  Only the first 20 warnings per file are printed; a summary line gives the total.


7. PROJECT COMPLIANCE
--------------------------------------------------------------------------------
- C++17, compiles with g++ -std=c++17 -Wall -Wextra -pedantic with zero warnings.
- No STL containers or algorithms (no vector, list, stack, queue, deque,
  priority_queue, map, set, unordered_map, unordered_set or sort). Only
  <iostream>, <fstream>, <string>, <cmath>, <ctime> and <cstdlib> are used.
- 7 data structures built from scratch with classes, pointers and new/delete:
  AVL Tree, Hash Table, Doubly Linked List, Queue, Stack, Directed Graph, Max-Heap.
- Every new has a matching delete; all structures have destructors. A counted
  run over the full workload (including loading a broken dataset) made 57,852
  allocations and 57,852 frees (0 leaks).
- All data is saved to and loaded from files in data/.
- Dataset: 1,200 accounts, 3,089 transactions, 60 pending inter-bank transfers and
  4 planted fraud rings, produced by data/generate_dataset.cpp. Every balance in
  accounts.dat equals the sum of that account's transaction history.
- Input validation: letters instead of numbers, empty input, negative or huge
  amounts, duplicate CNICs, missing accounts, '|' in names and bad bank codes are
  all rejected with a message and never crash the program. Invalid lines in data
  files are skipped with a warning (see section 6).


8. FOLDER STRUCTURE
--------------------------------------------------------------------------------
DSL_G15_P15_2504763_2501233_2501372/
|-- src/              Account.cpp, Transaction.cpp, TransferRequest.cpp, BankSystem.cpp, main.cpp
|-- include/          One header per data structure: AVLTree.h, HashTable.h,
|                     DoublyLinkedList.h, Queue.h, Stack.h, DirectedGraph.h, MaxHeap.h
|                     plus Account.h, Transaction.h, TransferRequest.h, BankSystem.h, DataPath.h,
|                     ParseUtils.h (strict field checks for reading the .dat files)
|-- data/             accounts.dat, transactions.dat, pending.dat, generate_dataset.cpp
|-- docs/             Report.pdf (final report), Report.md / Report.html (report source)
|   |-- screenshots/  One screenshot per menu option, demo mode and the test run
|-- tests/            test_suite.cpp, tmp_data/ (scratch folder used by save/load tests)
|-- Makefile, build.sh, run.sh, build.bat, run.bat, run_demo.bat, run_tests.bat, build_and_run.bat
|-- README.txt        This file
================================================================================
