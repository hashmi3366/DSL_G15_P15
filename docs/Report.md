# CS 216L Data Structures Lab — Semester Project Report

## P15: Bank Transaction System with Fraud Detection

**Air University, Islamabad** · Department of Computer Science · BSCS-3-B (F-26 Data Structures Lab-1969)
**Instructor:** Mr. Shakir Hussain · **Group:** 15 · **Submission:** 8 December 2026

| Member | Registration ID | Role |
| --- | --- | --- |
| Abdul Rehman Hashmi | 2504763 | Group Leader / Core Architect |
| Muhammad Abdullah Siddiqui | 2501233 | Systems Engineer |
| Meerab Yaseen | 2501372 | Algorithm Engineer |

- **GitHub repository (private):** &lt;ADD GITHUB REPOSITORY LINK HERE&gt;
- **Demo video (unlisted):** &lt;ADD DEMO VIDEO LINK HERE&gt;
- **Archive:** `DSL_G15_P15_2504763_2501233_2501372.rar`

---

## 1. Problem Statement

A bank keeps thousands of accounts and records every deposit, withdrawal and transfer. The system has to:

1. find an account instantly by its **account number**, even though account numbers are issued in increasing order (which makes a plain binary search tree degrade into a linked list);
2. find an account by the owner's **13-digit CNIC** and stop one person from opening two accounts with the same CNIC;
3. keep the **complete history** of every account in time order, readable forwards and backwards;
4. move money **immediately inside the same bank**, but hold **transfers to another bank** in a first-come, first-served clearing queue;
5. **undo the last N transactions** of an account in the correct order (newest first);
6. spot **money laundering rings**, where money travels A → B → C → … → A to hide where it came from;
7. list the **10 richest accounts** without sorting every account;
8. keep everything in **files** so no data is lost when the program closes, and survive wrong input without crashing.

Our program is a menu-driven C++17 console application that solves these with seven data structures written from scratch.

---

## 2. Requirements Coverage

| Requirement (P15 + general rules) | How we meet it | Where |
| --- | --- | --- |
| Accounts in an AVL tree by account number | `AVLTree<Account>` owns every account | `include/AVLTree.h` |
| Lookup by CNIC through a hash table | `HashTable` (separate chaining, rehash at load > 0.75) | `include/HashTable.h` |
| Deposit, withdraw, transfer | `BankSystem::deposit / withdraw / transfer` | `src/BankSystem.cpp` |
| Full history per account in a doubly linked list | `DoublyLinkedList<Transaction>` inside each `Account` | `include/DoublyLinkedList.h` |
| Pending inter-bank transfers from a queue | `Queue<TransferRequest>`, processed with menu option 5 | `include/Queue.h` |
| **Advanced:** reverse last N transactions with a stack | `BankSystem::reverseLastN` using `Stack<DLNode<Transaction>*>` | `src/BankSystem.cpp` |
| **Advanced:** transfer graph and money-cycle detection | `DirectedGraph::detectCycles` (iterative DFS with `Stack<DFSFrame>`) | `include/DirectedGraph.h` |
| **Advanced:** Top 10 accounts by balance with a max-heap | `MaxHeap::buildHeap` + `topK` | `include/MaxHeap.h` |
| C++17, compiles with g++ | Zero warnings with `-std=c++17 -Wall -Wextra -pedantic` | all files |
| No STL containers or `sort()` | Only `<iostream> <fstream> <string> <cmath> <ctime> <cstdlib>` | all files |
| Destructors, every `new` has a `delete` | 57,852 allocations / 57,852 frees in a counted full run (including a broken dataset) | all structures |
| Bad data files never load silently | Every field is checked; invalid lines are skipped with a warning (Section 8) | `include/ParseUtils.h`, `loadAll` |
| File persistence | `accounts.dat`, `transactions.dat`, `pending.dat` | `data/` |
| 1,000+ record dataset from our own program | 1,200 accounts from `generate_dataset.cpp` | `data/` |
| Input validation | See Section 8 | `src/BankSystem.cpp` |

---

## 3. System Architecture

`BankSystem` is the controller. It owns the structures and every menu option calls one of its methods. Ownership is strict so that each object is deleted exactly once.

```
                         +-----------------------------+
                         |         BankSystem          |
                         +-----------------------------+
          owns |             owns |           owns |            owns |
               v                  v                v                 v
      +----------------+  +--------------+  +-------------+  +------------------+
      | AVLTree        |  | HashTable    |  | Queue       |  | DirectedGraph    |
      | <Account>      |  | CNIC -> Acc* |  | <Transfer   |  | vertex = account |
      | key = acc. no. |  | (no owning)  |  |  Request>   |  | edge = money     |
      +----------------+  +--------------+  +-------------+  +------------------+
               | owns            :  points to (not owned)
               v                 :
      +----------------+ <.......:
      | Account        |
      +----------------+          Temporary helpers created inside methods:
               | owns              - Stack<DLNode*>   (reverseLastN)
               v                   - Stack<DFSFrame>  (detectCycles)
      +-------------------------+  - MaxHeap          (Top 10)
      | DoublyLinkedList        |
      | <Transaction>           |
      +-------------------------+
```

- The AVL tree **owns** the `Account` objects; its destructor deletes them.
- The hash table and `vertexToAccount[]` only **point** at accounts. They free their own nodes, never the accounts.
- Each `Account` owns its history list, which frees its nodes when the account is destroyed.
- Copying is disabled (`= delete`) for the AVL tree, hash table, graph and `BankSystem`, so a shallow copy can never cause a double delete.

**Flow of a transfer:** both accounts are found in the AVL tree → if they use the same bank, money moves at once, a `TRANSFER_OUT` and a `TRANSFER_IN` are appended to the two history lists and the graph edge sender → receiver is added or increased → if the banks differ, a `TransferRequest` is put in the queue instead and the same steps run later when the queue is processed.

---

## 4. Data Structures

### 4.1 AVL Tree — `include/AVLTree.h`

**Role:** main store of accounts, keyed by the 10-digit account number.

**Why:** account numbers are issued in order (1000000001, 1000000002, …). A normal BST would become a chain of height n. The AVL tree keeps the height difference of every node's subtrees at most 1, so search, insert and delete stay O(log n). With 1,200 accounts inserted in order, our tree height is **11** (a chain would be 1,200).

**Operations:** `insert`, `remove` (leaf, one child, two children using the in-order successor), `find`, `collectInorder`, plus `isValidAVL` used by the tests.

```
  LL case: rotate right at y          RR case: rotate left at x
        y                 x               x                    y
       / \               / \             / \                  / \
      x   T3   ---->    T1  y           T1  y       ---->    x   T3
     / \                   / \             / \              / \
    T1  T2                T2  T3          T2  T3           T1  T2

  LR case = rotate left at the left child, then rotate right at the node
  RL case = rotate right at the right child, then rotate left at the node
```

### 4.2 Hash Table — `include/HashTable.h`

**Role:** index from CNIC (13-character string) to the account.

**Why:** a CNIC lookup should not depend on the number of accounts. Hashing gives O(1) on average, and the same table rejects duplicate CNICs when an account is opened.

**Design:** array of buckets, each bucket a singly linked chain (separate chaining). Hash: `h = (h * 31 + character) mod capacity`. Start capacity is the prime 2003. When `count / capacity > 0.75` the table grows to the next prime above `2 × capacity + 1` and every entry is re-inserted.

```
 bucket   chain
 [0]   -> null
 [1]   -> [3520100013746 | Acc*] -> [3520100027485 | Acc*] -> null
 [2]   -> null
  ...
 [2002]-> [3520100000770 | Acc*] -> null
```

### 4.3 Doubly Linked List — `include/DoublyLinkedList.h`

**Role:** the history of one account, oldest at the head, newest at the tail.

**Why:** new transactions are always added at the end (O(1) with a tail pointer). The `prev` links let us read the history newest-first (menu option 8) and walk back from the tail to find the last N transactions to reverse, without copying anything.

```
 null <- [Txn 5000000007] <-> [Txn 5000001433] <-> [Txn 5000003055] -> null
           ^ head (oldest)                            ^ tail (newest)
```

### 4.4 Queue — `include/Queue.h`

**Role:** pending inter-bank transfers.

**Why:** transfers to another bank are cleared in batches, and fairness requires first-come, first-served. A linked queue gives O(1) `enqueue` at the rear and O(1) `dequeue` at the front, with no size limit.

```
 dequeue <- [Req 7000000001] -> [Req 7000000002] -> [Req 7000000003] <- enqueue
             ^ front                                   ^ rear
```

### 4.5 Stack — `include/Stack.h`

**Role:** (1) holds the transactions to undo so the newest is undone first; (2) replaces recursion in the fraud-cycle DFS.

**Why:** both jobs are last-in, first-out. A dynamic array stack doubles its capacity when full, so `push` and `pop` are O(1) (amortised).

```
 top ->  [ Txn 5000003060  (newest) ]   popped first
         [ Txn 5000003055           ]
         [ Txn 5000001433  (oldest) ]   popped last
```

### 4.6 Directed Graph — `include/DirectedGraph.h`

**Role:** the money network. Each account is a vertex; an edge u → v means u has sent money to v. Each edge stores the total amount and the number of transfers.

**Why:** a laundering ring is exactly a directed cycle, so a graph is the natural model. Adjacency lists (an array of linked lists of `EdgeNode`) use O(V + E) memory, which suits a sparse network where each account pays only a few others.

**Operations:** `addVertex`, `addEdge` (adds a new edge or increases an existing one), `reduceEdge` (used when a transfer is reversed), `removeVertexEdges` (used when an account is closed), `detectCycles` (Section 5.1).

```
   Acc 1000000006 --PKR 850,000--> Acc 1000000013
          ^                               |
          |                         PKR 850,000
     PKR 850,000                          |
          |                               v
          +-------------------------- Acc 1000000026
```

### 4.7 Max-Heap — `include/MaxHeap.h`

**Role:** Top 10 accounts by balance.

**Why:** sorting all n accounts costs O(n log n). Building a heap bottom-up costs only O(n), and taking out the 10 largest costs 10 × O(log n). The heap is an array where the children of index i are at 2i + 1 and 2i + 2, and every parent is ≥ its children.

```
                   [1,527,500]
                  /           \
          [1,517,800]       [1,496,600]
           /      \           /      \
   [1,496,300] [1,495,000] [...]     [...]
```

To turn it into a min-heap (a common viva change), only the two `>` comparisons in `siftUp` and `siftDown` need to become `<`.

---

## 5. Algorithms for the Advanced Requirement

### 5.1 Fraud Ring Detection (iterative DFS with our own Stack)

**Goal:** report every ring A → B → C → … → A of length 3 to 10, each ring exactly once. A two-way swap A ↔ B is not reported.

**Colors:** WHITE = free, GREY = on the current path, BLACK = already used as a start vertex.

```
for each vertex s (0, 1, 2, ...):
    push frame (s, first edge of s);  path[0] = s;  color[s] = GREY
    while stack not empty:
        look at top frame (u, edge)
        if edge is null:                  // all edges of u done
            pop;  if u != s: color[u] = WHITE   (u may be used by another path)
            continue
        move the frame's edge pointer to the next edge
        v = edge.to
        if v == s and path length >= 3:   report path[0..len-1] -> s as a ring
        else if color[v] == WHITE and path length < 10:
            color[v] = GREY;  path[len] = v;  push frame (v, first edge of v)
    color[s] = BLACK                      // every ring through s is now reported
```

**Why each ring is reported once:** a ring is only reported from its *smallest* vertex, because every vertex smaller than s is already BLACK and cannot be entered. So rotations such as B → C → A → B are never reported again.

**Why we do not use the simpler "back-edge" DFS:** a single DFS that only reports GREY back edges can miss rings. Example: R → B → A → R is a ring, and R also pays A directly (R → A, A → R is a swap). If DFS goes R → A first, it sees the swap (length 2, ignored) and marks A finished. Later B → A hits a finished vertex and nothing is reported, so the ring is missed entirely. Our generator plants exactly this pattern (ring 4: 1000000301 → 1000000311 → 1000000321 → 1000000301 plus a direct 1000000301 → 1000000321), and the test suite checks it is found.

**Limits:** rings longer than 10 hops are not searched, and the search stops after 100 rings or 50 million edge checks so a very dense unknown dataset cannot freeze the program. A note is printed when this happens. On a random graph with 5,000 accounts and 25,000 edges it finishes in about 0.6 s; on our dataset it takes under 1 ms.

### 5.2 Reverse the Last N Transactions (Stack)

1. Start at the **tail** of the account's history and walk backwards over transactions that are not already reversed (and are not `REVERSAL` entries) until N are counted. Remember the oldest of them.
2. Walk **forwards** from that oldest one to the tail, pushing each reversible transaction. The newest is pushed last, so it is on **top**.
3. Pop until empty. Each pop undoes the newest remaining transaction:
   - `DEPOSIT` → take the amount back (skipped if the balance is too low);
   - `WITHDRAW` → give the amount back;
   - `TRANSFER_OUT` to B → take it back from B, mark B's matching `TRANSFER_IN` reversed, reduce graph edge (A → B);
   - `TRANSFER_IN` from B → return it to B, mark B's `TRANSFER_OUT` reversed, reduce edge (B → A).
4. Mark the original as reversed and append a `REVERSAL` entry so the audit trail is never deleted.

**Why order matters:** deposit 100, then withdraw 100, on an empty account. Undoing newest first gives +100 (undo withdraw) and then −100 (undo deposit), ending at 0. Undoing oldest first would try to remove 100 from a balance of 0 and fail.

### 5.3 Top 10 by Balance (Max-Heap)

Collect all accounts from the AVL tree (in-order, O(n)), copy (account number, balance) pairs into an array, run `buildHeap` (sift down from index n/2 − 1 to 0, O(n)), then `extractMax` 10 times (O(10 log n)). Total O(n + k log n) with k = 10.

### 5.4 Inter-Bank Clearing (Queue)

`transfer` between different banks checks both accounts and the sender's balance, then enqueues a `TransferRequest`. Menu option 5 dequeues requests one by one in arrival order. Each request is re-checked at that moment (the account may have been closed or emptied meanwhile). It is either completed (balances, both histories and the graph are updated) or reported as failed with a reason.

---

## 6. AVL Dry Run: Inserting 30, 20, 10, 25, 28

| Step | Insert | Tree after insert (before fix) | Imbalance | Fix | Tree after fix |
| --- | --- | --- | --- | --- | --- |
| 1 | 30 | 30 | none | — | 30 |
| 2 | 20 | 30(20, –) | none (balance +1) | — | 30(20, –) |
| 3 | 10 | 30(20(10, –), –) | 30 has balance +2, 10 < 20 → **LL** | rotate right at 30 | 20(10, 30) |
| 4 | 25 | 20(10, 30(25, –)) | none (20: −1, 30: +1) | — | 20(10, 30(25, –)) |
| 5 | 28 | 20(10, 30(25(–, 28), –)) | 30 has balance +2, 28 > 25 → **LR** | rotate left at 25, then right at 30 | 20(10, 28(25, 30)) |

Notation: `node(left, right)`. Final tree: root 20; left child 10; right child 28 with children 25 and 30. Height 3.

---

## 7. Time and Space Complexity

| Operation | Structure | Time | Extra space | Notes |
| --- | --- | --- | --- | --- |
| Create account | AVL + Hash | O(log n) + O(1) avg | O(1) | at most 2 rotations on insert |
| Find by account number | AVL | O(log n) | O(1) | iterative search |
| Find by CNIC | Hash table | O(1) avg, O(n) worst | O(1) | load factor kept ≤ 0.75 |
| Rehash | Hash table | O(n) | O(n) | rare; amortised O(1) per insert |
| Close account | AVL + Hash + Graph | O(log n) + O(V + E) | O(log n) recursion | also removes graph edges |
| Deposit / withdraw | AVL + DLL | O(log n) | O(1) | append at tail is O(1) |
| Same-bank transfer | AVL + DLL + Graph | O(log n + deg(u)) | O(1) | edge lookup in u's list |
| Inter-bank transfer (enqueue) | Queue | O(log n) | O(1) | |
| Process queue of q requests | Queue | O(q (log n + deg)) | O(1) | |
| Show history (h transactions) | DLL | O(h) | O(1) | forwards or backwards |
| Reverse last N | DLL + Stack | O(N + h_c) | O(N) | h_c = scan of counterpart's history |
| Fraud ring search | Graph + Stack | O(V + E) per start in sparse graphs, bounded by length 10 and work budget | O(V) | exponential only in the length limit |
| Top 10 by balance | Max-heap | O(n + 10 log n) | O(n) | no full sort |
| Save / load | Files | O(n + m + q) | O(n) | m = transactions, q = pending |

---

## 8. Input Validation and Error Handling

| Wrong input | Behaviour |
| --- | --- |
| Letters, symbols or empty text where a number is expected (`abc`, `1abc`, ` 1`) | Rejected with a message; menu shows again |
| Menu choice out of range (`99`, `-1`) | Rejected |
| CNIC not exactly 13 digits (`35201-0000736`) | Rejected |
| Duplicate CNIC | Rejected by the hash table |
| Name with a pipe `\|`, digits, or only spaces | Rejected (the pipe is the file separator, so it would corrupt the file) |
| Bank code not 2–8 letters/digits | Rejected; lowercase is stored as uppercase so `hbl` = `HBL` |
| Negative, zero, more than 12 digits, more than 6 decimals, `1e5`, `12.34.56` | Rejected (prevents overflow when converting to cents) |
| Balance would exceed PKR 1 trillion | Deposit / transfer rejected |
| Account number that does not exist | "not found" message |
| Withdrawal or transfer larger than the balance | Rejected, balance unchanged |
| Transfer to the same account | Rejected |
| Closing an account that still has money | Rejected |
| Blank line or Windows line ending in a data file | Handled (blank lines ignored, `\r` removed) |
| Invalid value in a data file: balance negative / above 1 trillion / `1e9` / empty, CNIC not 13 digits, non-numeric count, empty bank code, wrong field count, duplicate account or CNIC, unknown transaction type, amount ≤ 0, unknown pending status, transaction for a missing account | Whole line skipped with `[WARN] <file> line <n> skipped: <reason>`; never clamped or "fixed" silently. Only the first 20 warnings per file are printed, then a total |
| Missing data folder | Warning; the program starts empty |
| End of input (Ctrl+Z / Ctrl+D) | Program exits cleanly |

---

## 9. Testing

### 9.1 Automated test suite

`tests/test_suite.cpp` runs **154 assertions** with **0 failures**. It covers every structure on its own (including the rubric's edge cases: empty, single node, deletion of the root and resizing), then the whole system:

| Section | Assertions | Main edge cases covered |
| --- | --- | --- |
| 1. Stack | 11 | pop/peek on empty, growth from capacity 4 to 20, exact LIFO order, deep copy |
| 2. Queue | 9 | dequeue on empty, single item, reuse after empty, FIFO order |
| 3. Doubly linked list | 11 | pops on empty, removing the only node, backward walk, middle removal |
| 4. AVL tree | 14 | empty tree, deleting the single root, 14 root deletions in a row, 1,000 scrambled inserts, full BST + balance check |
| 5. Hash table | 11 | empty table, duplicate CNIC, rehash 11 → 23 → 47, all keys found after rehash, remove |
| 6. Max-heap | 6 | extract from empty, growth from 16 to 100 items, single item |
| 7. Directed graph | 12 | empty graph, swap not reported, hidden ring, overlapping rings, edge removal |
| 8. Bank system | 40 | validation, transfers, queue, reversal order, closing accounts, rings |
| 9. Persistence | 10 | save → reload, cents, history, queue, ID continuation, CRLF and corrupt lines, missing folder |
| 10. Invalid data files | 20 | bad balance (negative, huge, `1e9`, empty), bad CNIC, non-numeric count, empty bank code, bad transaction/pending lines: skipped with a warning, good lines still load, warning cap of 20 |
| 11. Full dataset | 10 | 1,200 accounts, 4 rings, Top 10 vs linear scan, queue emptied, reversal |

### 9.2 Documented test cases (expected vs actual)

| ID | Test | Input / steps | Expected output | Actual output | Result |
| --- | --- | --- | --- | --- | --- |
| TC-01 | AVL balance on sorted input | insert keys 1…15 in order | tree valid, height 4 | height 4, `isValidAVL()` true | PASS |
| TC-02 | AVL delete root repeatedly | delete the current root 14 times | valid after every delete, then empty | 14 deletions, valid each time, empty | PASS |
| TC-03 | AVL duplicate key | insert key 5 again | rejected (`false`) | `false`, size unchanged (15) | PASS |
| TC-04 | Hash rehash | 18 CNICs into capacity 11 | capacity grows, all found | capacity 11 → 23 → 47, load 0.38, 18/18 found | PASS |
| TC-05 | Duplicate CNIC at account opening | create account with existing CNIC 3520188888881 | "[ERROR] Duplicate CNIC" | "[ERROR] Duplicate CNIC: An account with CNIC 3520188888881 already exists!" | PASS |
| TC-06 | Invalid inputs in menu | `abc`, `1abc`, `99`, `-50`, `1e5`, `12.34.56` | each rejected, no crash | 19 error messages, clean exit | PASS |
| TC-07 | Name containing a pipe | create account "Ali\|Khan" | rejected | "[ERROR] Invalid name: Use 1-50 letters…" | PASS |
| TC-08 | Same-bank transfer | 15,000 from HBL acc to `hbl` acc | immediate, queue unchanged | balances 55,000 → 40,000 and 30,000 → 45,000, queue size unchanged | PASS |
| TC-09 | Inter-bank transfer via queue | 10,000 HBL → UBL, then option 5 | queued (+1), completed on processing | queue +1; "Processed: 1 \| Successful: 1"; 40,000 → 30,000 and 20,000 → 30,000 | PASS |
| TC-10 | Reversal order (newest first) | empty acc: deposit 100, withdraw 100, reverse 2 | 2 of 2 reversed, balance 0 | "Successfully reversed 2 of 2", balance 0.00 | PASS |
| TC-11 | Reversal of a transfer | reverse last 1 of sender | both sides refunded, graph edge reduced | sender 30,000 → 40,000, receiver 30,000 → 20,000 | PASS |
| TC-12 | Hidden ring next to a swap | edges R→B, R→A, A→R, B→A | 1 ring of length 3 | 1 ring R → B → A → R | PASS |
| TC-13 | Overlapping rings | A→B→C→D→A and A→C→D→A | 2 rings, each once | 2 rings (lengths 4 and 3) | PASS |
| TC-14 | Close a ring member | ring r1 → r2 → r3 → r1, close r3 (balance 0) | ring disappears | 1 ring before, 0 after | PASS |
| TC-15 | Persistence round trip | save 2 accounts + 1 pending, reload | same data back | 2 accounts, balance 1250.50, 2 history entries, 1 pending, next acc no. continues | PASS |
| TC-16 | Full dataset fraud scan | load data/, option 10 | 4 planted rings | 4 rings: lengths 3, 4, 5, 3; volumes 2,550,000 / 5,000,000 / 2,250,000 / 1,800,000 | PASS |
| TC-17 | Top 10 correctness | option 11 on 1,200 accounts | descending; #1 = true maximum | #1 = 1000000651 with 1,527,500.00, equals linear scan | PASS |
| TC-18 | Pending queue on dataset | option 5 with 60 requests | queue empties | "Processed: 60 \| Successful: 60 \| Failed: 0" | PASS |
| TC-19 | Invalid data file | accounts.dat with 2 good lines and 8 bad ones (balance `-500.00`, `99999999999999.00`, `1e9`, empty; CNIC `35201ABCDEFGH`, `352`; count `abc`; empty bank) | 2 accounts loaded, one warning per bad line, nothing clamped | 2 loaded; e.g. "[WARN] tests/tmp_data/accounts.dat line 2 skipped: invalid balance '-500.00' …"; summary "11 invalid line(s) were skipped (8 account, 2 transaction, 1 pending)" | PASS |

To reproduce: build and run `run_tests` from the project root (TC-01 to TC-05 and TC-07 to TC-19). TC-06 is the menu run with the inputs listed.

---

## 10. Dataset and Persistence

`data/generate_dataset.cpp` (our own program) creates the dataset. Default: **1,200 accounts** with Pakistani names, unique 13-digit CNICs and 7 bank codes (HBL, UBL, MEBL, MCB, BAFL, NBP, AIR).

| File | Records | Content |
| --- | --- | --- |
| `accounts.dat` | 1,200 | `accountNo\|cnic\|name\|bank\|balance\|vertexId` |
| `transactions.dat` | 3,089 | 1,994 deposits, 805 withdrawals, 145 transfers (each written as a TRANSFER_OUT and a TRANSFER_IN line) |
| `pending.dat` | 60 | inter-bank requests waiting in the queue |

**Planted fraud rings:**

1. 1000000006 → 1000000013 → 1000000026 → 1000000006 (3 hops, PKR 850,000 each)
2. 1000000101 → 1000000106 → 1000000111 → 1000000116 → 1000000101 (4 hops, PKR 1,250,000 each)
3. 1000000201 → 1000000211 → 1000000221 → 1000000231 → 1000000241 → 1000000201 (5 hops, PKR 450,000 each)
4. 1000000301 → 1000000311 → 1000000321 → 1000000301 (3 hops, PKR 600,000 each), plus a direct 1000000301 → 1000000321 transfer that hides it from a simple back-edge DFS

**Consistency:** `accounts.dat` is written last, after all transactions, so every balance equals the sum of that account's history. We checked all 1,200 accounts: 0 mismatches, 0 negative balances, 0 duplicate CNICs.

**Reproducible:** the seed is fixed (2026), so the same compiler produces the same files. Usage: `generate_dataset [numAccounts] [outputFolder] [seed]`, for example `generate_dataset 5000 mydata 42`.

**Instructor datasets:** `bank_system --data <folder>` or menu option 15 loads any folder in the same format. Only `accounts.dat` is required. Account numbers, transaction IDs and request IDs then continue after the highest loaded value.

**Strict loading:** every field of every line is checked (`include/ParseUtils.h`). A line with any invalid value, such as a negative or `1e9` balance, a CNIC that is not 13 digits, a non-numeric last field or an empty bank code, is skipped with a warning that names the file, line number and reason. Bad values are never clamped or replaced silently, so bad data cannot hide inside the system.

---

## 11. Screenshots

Every menu option is captured in `docs/screenshots/`: 21 images (startup menu, options 0–15, invalid input, loading a dataset with invalid lines, demo mode and the test run), plus `menu_option_walkthrough.txt` with the same console text. Three are shown here.

![Option 10: fraud detection finds all 4 planted rings](screenshots/11_option10_fraud_detection.png)

![Option 11: Top 10 accounts by balance from the max-heap](screenshots/12_option11_top10_maxheap.png)

![Option 9: the last 2 transactions are undone newest first](screenshots/10_option09_reverse_last_n.png)

---

## 12. Member Contribution Table

| Member | Files | Functions written |
| --- | --- | --- |
| **Abdul Rehman Hashmi** (2504763, leader) | `include/AVLTree.h`, `include/DirectedGraph.h`, `include/BankSystem.h`, `src/BankSystem.cpp`, `src/main.cpp` | `AVLTree`: `rotateLeft`, `rotateRight`, `insertInternal`, `removeInternal`, `find`, `collectInorder`, `isValidAVL`, `getRootKey` · `DirectedGraph`: `addEdge`, `reduceEdge`, `removeVertexEdges`, `detectCycles` · `BankSystem`: `createAccount`, `deleteAccount`, `deposit`, `withdraw`, `transfer`, `processPendingTransfers`, `reverseLastN`, `detectFraudCycles`, `getTopAccounts`, `showTop10`, `runMenu`, validators (`isValidAmount`, `isValidHolderName`, `normalizeBankCode`) · `main` (`--demo`, `--data`) |
| **Muhammad Abdullah Siddiqui** (2501233) | `include/HashTable.h`, `include/DoublyLinkedList.h`, `include/Account.h`, `src/Account.cpp`, `include/Transaction.h`, `src/Transaction.cpp`, `include/DataPath.h`, `include/ParseUtils.h`, `data/generate_dataset.cpp` | `HashTable`: `hashCode`, `insert`, `find`, `remove`, `rehash`, `nextPrime` · `DoublyLinkedList`: `pushBack`, `pushFront`, `popBack`, `popFront`, `removeNode` · `Account`: `deposit`, `withdraw`, `toFileLine`, `fromFileLine` (strict) · `Transaction`: `describe`, `toFileLine`, `fromFileLine` (strict) · `ParseUtils`: `splitFields`, `parseMoneyField`, `isValidCnicField`, `parseBankCodeField` · `BankSystem::saveAll`, `loadAll` (warn and skip) · `resolveDataPath` · dataset generator |
| **Meerab Yaseen** (2501372) | `include/Queue.h`, `include/Stack.h`, `include/MaxHeap.h`, `include/TransferRequest.h`, `src/TransferRequest.cpp`, `tests/test_suite.cpp` | `Queue`: `enqueue`, `dequeue`, `peek` · `Stack`: `push`, `pop`, `peek`, `grow` · `MaxHeap`: `siftUp`, `siftDown`, `buildHeap`, `extractMax`, `topK` · `TransferRequest`: `toFileLine`, `fromFileLine` (strict) · all 154 test assertions |

Commit history is on GitHub (`git shortlog -sn` lists commits per member).

---

## 13. Limitations and Future Work

1. **Fraud search limits:** only rings of 3 to 10 hops are searched, and the search stops after 100 rings or 50 million edge checks. A warning is printed when this happens.
2. **Graph only grows during a session:** a closed account keeps its vertex number (with no edges). Vertex numbers are compacted the next time the data is loaded.
3. **Reversal depends on balances:** a reversal is skipped (with a message) if the other account no longer has enough money. Real banks would create a debt instead.
4. **Inter-bank transfers do not reserve money:** the balance is checked again when the queue is processed, so a request can fail if the sender spent the money in between.
5. **Money uses `double`:** amounts are rounded to cents for display and files, and inputs are capped at 12 digits, but a production system would store whole cents as integers.
6. **Saving rewrites all three files:** fine for thousands of records; a very large bank would append to a log instead.
7. **Bank codes are not checked against a list:** any 2–8 letter/digit code is accepted.

**Future work:** automatic fraud scan after every transfer, freezing accounts in a detected ring, and a min-heap for "lowest balances" alerts.

---

## Appendix: Build and Run

```
g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp -o bank_system
g++ -std=c++17 -Wall -Wextra -Iinclude tests/test_suite.cpp src/Transaction.cpp src/TransferRequest.cpp src/Account.cpp src/BankSystem.cpp -o run_tests
g++ -std=c++17 -Wall -Wextra data/generate_dataset.cpp -o data/generate_dataset

./bank_system            ./bank_system --demo            ./bank_system --data <folder>
./run_tests              ./data/generate_dataset [numAccounts] [outputFolder] [seed]
```
