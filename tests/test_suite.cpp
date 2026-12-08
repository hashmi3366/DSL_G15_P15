#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <cstdlib>
#if __has_include("../include/BankSystem.h")
#include "../include/AVLTree.h"
#include "../include/HashTable.h"
#include "../include/DoublyLinkedList.h"
#include "../include/Queue.h"
#include "../include/Stack.h"
#include "../include/DirectedGraph.h"
#include "../include/MaxHeap.h"
#include "../include/Account.h"
#include "../include/Transaction.h"
#include "../include/TransferRequest.h"
#include "../include/BankSystem.h"
#elif __has_include("include/BankSystem.h")
#include "include/AVLTree.h"
#include "include/HashTable.h"
#include "include/DoublyLinkedList.h"
#include "include/Queue.h"
#include "include/Stack.h"
#include "include/DirectedGraph.h"
#include "include/MaxHeap.h"
#include "include/Account.h"
#include "include/Transaction.h"
#include "include/TransferRequest.h"
#include "include/BankSystem.h"
#else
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
#include "BankSystem.h"
#endif

// Run from the project root:  ./run_tests   (needs data/ and the empty folder tests/tmp_data/)
// The tests never modify data/*.dat; save/load tests write only into tests/tmp_data/.

// Simple testing assertions without third-party frameworks
static int testsPassed = 0;
static int testsFailed = 0;

void assertTest(const std::string& testName, bool condition) {
    if (condition) {
        std::cout << "  [PASS] " << testName << "\n";
        testsPassed++;
    } else {
        std::cout << "  [FAIL] " << testName << "\n";
        testsFailed++;
    }
}

static int countCycles(CycleRecord* head) {
    int n = 0;
    for (CycleRecord* c = head; c != nullptr; c = c->next) n++;
    return n;
}

// 1. Test Stack
void testStack() {
    std::cout << "\n=== 1. TESTING STACK DATA STRUCTURE ===\n";
    Stack<int> s(4);
    assertTest("New stack is empty", s.isEmpty());
    assertTest("New stack size is 0", s.size() == 0);

    int dummy = 0;
    assertTest("Edge: pop on empty stack returns false (no crash)", !s.pop(dummy));
    assertTest("Edge: peek on empty stack returns false (no crash)", !s.peek(dummy));

    for (int i = 1; i <= 20; ++i) {
        s.push(i);
    }
    assertTest("Stack dynamically resized from capacity 4 to hold 20 items", s.size() == 20);

    int topVal = 0;
    s.peek(topVal);
    assertTest("Stack peek returns newest item (20)", topVal == 20);

    int popped = 0;
    bool popOk = s.pop(popped);
    assertTest("Stack pop succeeds", popOk && popped == 20 && s.size() == 19);

    // Deep copy test
    Stack<int> s2 = s;
    assertTest("Stack copy constructor works", s2.size() == 19);

    // Pop everything that is left: must come out 19, 18, ..., 1 (LIFO)
    bool lifo = true;
    for (int expected = 19; expected >= 1; --expected) {
        if (!s.pop(popped) || popped != expected) lifo = false;
    }
    assertTest("Stack pops 19 down to 1 in exact LIFO order", lifo && s.isEmpty());
    assertTest("Copied stack remains unaffected after original emptied", s2.size() == 19);

    s2.clear();
    assertTest("Stack clear works", s2.isEmpty());
}

// 2. Test Queue
void testQueue() {
    std::cout << "\n=== 2. TESTING QUEUE DATA STRUCTURE (FIFO) ===\n";
    Queue<std::string> q;
    assertTest("New queue is empty", q.isEmpty());

    std::string frontItem;
    assertTest("Edge: dequeue on empty queue returns false (no crash)", !q.dequeue(frontItem));

    q.enqueue("Only");
    q.dequeue(frontItem);
    assertTest("Edge: single item enqueue/dequeue leaves queue empty", frontItem == "Only" && q.isEmpty());

    q.enqueue("Req1");
    q.enqueue("Req2");
    q.enqueue("Req3");
    assertTest("Queue reusable after emptying, size is 3", q.size() == 3);

    q.peek(frontItem);
    assertTest("Queue peek returns first enqueued item (Req1)", frontItem == "Req1");

    q.dequeue(frontItem);
    assertTest("Queue dequeue maintains FIFO (Req1 dequeued)", frontItem == "Req1");
    q.dequeue(frontItem);
    assertTest("Second dequeue is Req2", frontItem == "Req2");
    q.dequeue(frontItem);
    assertTest("Third dequeue is Req3", frontItem == "Req3");
    assertTest("Queue is now empty", q.isEmpty());
}

// 3. Test Doubly Linked List
void testDoublyLinkedList() {
    std::cout << "\n=== 3. TESTING DOUBLY LINKED LIST ===\n";
    DoublyLinkedList<int> dll;
    assertTest("New DLL is empty", dll.isEmpty());
    assertTest("Edge: popBack/popFront on empty list return false", !dll.popBack() && !dll.popFront());

    dll.pushBack(7);
    dll.popBack();
    assertTest("Edge: removing the only node empties the list (head = tail = null)",
               dll.isEmpty() && dll.getHead() == nullptr && dll.getTail() == nullptr);

    dll.pushBack(10);
    dll.pushBack(20);
    dll.pushBack(30);
    assertTest("DLL pushBack adds 3 elements in O(1)", dll.getSize() == 3);
    assertTest("DLL head is 10", dll.getHead()->data == 10);
    assertTest("DLL tail is 30", dll.getTail()->data == 30);

    dll.pushFront(5);
    assertTest("DLL pushFront adds 5 to head", dll.getHead()->data == 5 && dll.getSize() == 4);

    // Tail-first backward traversal check
    DLNode<int>* curr = dll.getTail();
    int backwardExpected[] = {30, 20, 10, 5};
    bool backwardMatch = true;
    for (int i = 0; i < 4; ++i) {
        if (curr == nullptr || curr->data != backwardExpected[i]) {
            backwardMatch = false;
            break;
        }
        curr = curr->prev;
    }
    assertTest("DLL backward tail-first traversal is correct", backwardMatch);

    dll.removeNode(dll.getHead()->next); // removes 10 from the middle
    assertTest("DLL removeNode unlinks a middle node", dll.getHead()->next->data == 20 &&
               dll.getHead()->next->prev == dll.getHead() && dll.getSize() == 3);

    dll.popBack();
    assertTest("DLL popBack removes 30, tail is now 20", dll.getTail()->data == 20);
    dll.popFront();
    assertTest("DLL popFront removes 5, head is now 20", dll.getHead()->data == 20);
}

// 4. Test AVL Tree
void testAVLTree() {
    std::cout << "\n=== 4. TESTING AVL TREE (SELF-BALANCING BST) ===\n";
    AVLTree<int> tree(true); // owns data

    assertTest("Edge: remove from empty AVL tree returns false", !tree.remove(42));
    assertTest("Edge: find in empty AVL tree returns nullptr", tree.find(42) == nullptr);

    tree.insert(1, new int(1));
    assertTest("Edge: delete the single (root) node leaves an empty tree",
               tree.remove(1) && tree.isEmpty() && tree.size() == 0);

    // Insert strictly ascending numbers to test RR rotations
    for (int i = 1; i <= 15; ++i) {
        int* val = new int(i * 100);
        tree.insert(i, val);
    }
    assertTest("AVL tree inserted 15 sequential elements", tree.size() == 15);
    // 15 nodes inserted in order form a perfect tree of height 4
    assertTest("AVL tree stays balanced under sequential inserts (height == 4)", tree.getHeight() == 4);
    assertTest("AVL tree passes full BST-order + balance check", tree.isValidAVL());

    // Duplicate rejection
    int* dupVal = new int(999);
    bool insertedDup = tree.insert(5, dupVal);
    if (!insertedDup) delete dupVal; // cleanup since rejected
    assertTest("AVL tree rejects duplicate key", !insertedDup);

    // Search
    int* found = tree.find(10);
    assertTest("AVL tree find returns correct pointer", found != nullptr && *found == 1000);
    assertTest("AVL tree contains key 14", tree.contains(14));
    assertTest("AVL tree does not contain nonexistent key 99", !tree.contains(99));

    // Deletion of a node with two children and rebalance
    bool removed = tree.remove(10);
    assertTest("AVL tree remove key 10 succeeds", removed && !tree.contains(10) && tree.size() == 14);
    assertTest("AVL tree still valid after removing an inner node", tree.isValidAVL());

    // Edge: repeatedly delete the ROOT until the tree is empty, checking balance each time
    bool rootDeletesOk = true;
    long long rootKey = 0;
    int deletedRoots = 0;
    while (tree.getRootKey(rootKey)) {
        if (!tree.remove(rootKey) || tree.contains(rootKey) || !tree.isValidAVL()) {
            rootDeletesOk = false;
            break;
        }
        deletedRoots++;
    }
    assertTest("Edge: deleting the root 14 times in a row keeps a valid AVL tree",
               rootDeletesOk && deletedRoots == 14 && tree.isEmpty());

    // Stress: 1,000 keys inserted in scrambled order (LR and RL rotations get used)
    for (int i = 1; i <= 1000; ++i) {
        tree.insert((i * 7919LL) % 1009, new int(i));
    }
    assertTest("1,000 scrambled inserts give a valid AVL tree of height <= 14",
               tree.size() == 1000 && tree.isValidAVL() && tree.getHeight() <= 14);
}

// 5. Test Hash Table
void testHashTable() {
    std::cout << "\n=== 5. TESTING HASH TABLE (SEPARATE CHAINING & REHASH) ===\n";
    HashTable ht(11, 0.75); // Small initial prime capacity to trigger rehash early

    assertTest("Edge: find in empty hash table returns nullptr", ht.find("3520100000000") == nullptr);
    assertTest("Edge: remove from empty hash table returns false", !ht.remove("3520100000000"));

    // Fake account wrappers to test pointers
    Account dummy1(1001, "3520111111111", "User A", "HBL", 5000);
    Account dummy2(1002, "3520122222222", "User B", "UBL", 7000);
    Account dummy3(1003, "3520133333333", "User C", "MEBL", 9000);

    assertTest("Hash table insert dummy1", ht.insert(dummy1.getCnic(), &dummy1));
    assertTest("Hash table insert dummy2", ht.insert(dummy2.getCnic(), &dummy2));
    assertTest("Hash table insert dummy3", ht.insert(dummy3.getCnic(), &dummy3));

    // Duplicate CNIC rejection
    assertTest("Hash table rejects duplicate CNIC", !ht.insert(dummy1.getCnic(), &dummy1));

    // Lookup
    Account* foundAcc = ht.find("3520122222222");
    assertTest("Hash table find returns correct account pointer", foundAcc != nullptr && foundAcc->getAccountNo() == 1002);

    // Force rehash by inserting multiple entries
    int initCap = ht.getCapacity();
    Account extras[15];
    for (int i = 0; i < 15; ++i) {
        std::string extraCnic = "35201999900" + (i < 10 ? "0" + std::to_string(i) : std::to_string(i));
        extras[i] = Account(2000 + i, extraCnic, "Extra User", "AIR", 1000);
        ht.insert(extraCnic, &extras[i]);
    }
    assertTest("Hash table automatically rehashes when load factor > 0.75 (11 -> 23 -> 47)",
               ht.getCapacity() > initCap && ht.loadFactor() <= 0.75);
    bool allFound = ht.find("3520111111111") != nullptr;
    for (int i = 0; i < 15; ++i) {
        std::string extraCnic = "35201999900" + (i < 10 ? "0" + std::to_string(i) : std::to_string(i));
        if (ht.find(extraCnic) != &extras[i]) allFound = false;
    }
    assertTest("All 18 entries still found after rehash", allFound && ht.size() == 18);

    assertTest("Hash table remove existing CNIC", ht.remove("3520122222222") && ht.find("3520122222222") == nullptr);
    assertTest("Hash table remove missing CNIC returns false", !ht.remove("3520122222222"));
}

// 6. Test Max-Heap
void testMaxHeap() {
    std::cout << "\n=== 6. TESTING MAX-HEAP ===\n";
    MaxHeap heap(16);
    HeapItem out;
    assertTest("Edge: extractMax on empty heap returns false", !heap.extractMax(out));

    HeapItem items[8] = {
        HeapItem(1, 500.0),
        HeapItem(2, 95000.0),
        HeapItem(3, 12000.0),
        HeapItem(4, 750000.0),
        HeapItem(5, 3000.0),
        HeapItem(6, 450000.0),
        HeapItem(7, 1000000.0),
        HeapItem(8, 25000.0)
    };

    heap.buildHeap(items, 8);
    assertTest("buildHeap constructed heap in O(n)", heap.size() == 8);

    HeapItem maxItem;
    heap.peekMax(maxItem);
    assertTest("peekMax returns highest balance (1,000,000)", maxItem.balance == 1000000.0);

    HeapItem top3[3];
    int actual = 0;
    heap.topK(3, top3, actual);
    assertTest("topK extracted 3 items in descending order", actual == 3 &&
               top3[0].balance == 1000000.0 &&
               top3[1].balance == 750000.0 &&
               top3[2].balance == 450000.0);

    // Edge: resizing by inserting far past the starting capacity of 16
    MaxHeap grow(16);
    for (int i = 0; i < 100; ++i) {
        grow.insert(HeapItem(i, static_cast<double>((i * 37) % 100)));
    }
    bool descending = grow.size() == 100;
    double last = 1e18;
    while (grow.extractMax(out)) {
        if (out.balance > last) descending = false;
        last = out.balance;
    }
    assertTest("Edge: heap grows past capacity 16 to 100 items and extracts in descending order", descending);

    MaxHeap single(16);
    single.insert(HeapItem(9, 42.0));
    assertTest("Edge: single-item heap extracts that item then is empty",
               single.extractMax(out) && out.accountNo == 9 && single.isEmpty());
}

// 7. Test Directed Graph & Iterative DFS Cycle Detection
void testDirectedGraph() {
    std::cout << "\n=== 7. TESTING DIRECTED GRAPH & ITERATIVE DFS FRAUD CYCLES ===\n";
    DirectedGraph graph(16);

    CycleRecord* none = graph.detectCycles(3);
    assertTest("Edge: cycle search on empty graph returns nothing", none == nullptr);

    int v0 = graph.addVertex(); // Acc 0
    int v1 = graph.addVertex(); // Acc 1
    int v2 = graph.addVertex(); // Acc 2
    int v3 = graph.addVertex(); // Acc 3

    // Create a 3-cycle: 0 -> 1 -> 2 -> 0
    graph.addEdge(v0, v1, 10000.0);
    graph.addEdge(v1, v2, 10000.0);
    graph.addEdge(v2, v0, 10000.0);

    // Non-cycle edge
    graph.addEdge(v2, v3, 5000.0);

    assertTest("Graph has edge 0 -> 1", graph.hasEdge(v0, v1));
    assertTest("Graph edge weight is 10,000", graph.getEdgeAmount(v0, v1) == 10000.0);

    // Detect cycle of length >= 3
    CycleRecord* cycles = graph.detectCycles(3);
    assertTest("Iterative DFS detected exactly one cycle (0 -> 1 -> 2 -> 0)", countCycles(cycles) == 1);
    if (cycles != nullptr) {
        assertTest("Cycle length is 3", cycles->length == 3);
        assertTest("Total cycle transfer volume is 30,000", cycles->totalAmount == 30000.0);
    }
    DirectedGraph::freeCycleRecords(cycles);

    // Break the cycle by reducing/removing edge 2 -> 0
    graph.reduceEdge(v2, v0, 10000.0);
    assertTest("Edge 2 -> 0 reduced/removed after reversal", !graph.hasEdge(v2, v0));

    CycleRecord* noCycles = graph.detectCycles(3);
    assertTest("Graph reports clean (no cycle) after edge removal", noCycles == nullptr);

    // A 2-way swap A <-> B is not a ring of length >= 3
    DirectedGraph swap(16);
    int a = swap.addVertex(), b = swap.addVertex();
    swap.addEdge(a, b, 100.0);
    swap.addEdge(b, a, 100.0);
    CycleRecord* swapCycles = swap.detectCycles(3);
    assertTest("2-account swap (A <-> B) is not reported as a 3+ ring", swapCycles == nullptr);
    DirectedGraph::freeCycleRecords(swapCycles);

    // Hidden ring: R -> B -> A -> R plus a direct R -> A transfer (forms the swap R <-> A).
    // A single back-edge DFS reports nothing here; our search must still find the ring.
    DirectedGraph hidden(16);
    int R = hidden.addVertex(), A = hidden.addVertex(), B = hidden.addVertex();
    hidden.addEdge(R, B, 1.0);
    hidden.addEdge(R, A, 1.0);
    hidden.addEdge(A, R, 1.0);
    hidden.addEdge(B, A, 1.0);
    CycleRecord* hiddenCycles = hidden.detectCycles(3);
    assertTest("Ring R -> B -> A -> R found even next to the swap R <-> A",
               countCycles(hiddenCycles) == 1 && hiddenCycles->length == 3);
    DirectedGraph::freeCycleRecords(hiddenCycles);

    // Overlapping rings sharing accounts: A->B->C->D->A and A->C->D->A
    DirectedGraph overlap(16);
    int oa = overlap.addVertex(), ob = overlap.addVertex(), oc = overlap.addVertex(), od = overlap.addVertex();
    overlap.addEdge(oa, oc, 1.0);
    overlap.addEdge(oa, ob, 1.0);
    overlap.addEdge(ob, oc, 1.0);
    overlap.addEdge(oc, od, 1.0);
    overlap.addEdge(od, oa, 1.0);
    CycleRecord* overlapCycles = overlap.detectCycles(3);
    assertTest("Both overlapping rings reported, each exactly once (2 cycles)", countCycles(overlapCycles) == 2);
    DirectedGraph::freeCycleRecords(overlapCycles);

    // Closing an account removes its incoming and outgoing edges
    overlap.removeVertexEdges(od);
    assertTest("removeVertexEdges deletes in/out edges of a closed account",
               !overlap.hasEdge(oc, od) && !overlap.hasEdge(od, oa) && overlap.detectCycles(3) == nullptr);
}

// 8. Test BankSystem Integration & Edge Cases
void testBankSystemIntegration() {
    std::cout << "\n=== 8. TESTING INTEGRATED BANK SYSTEM & ADVANCED FEATURES ===\n";
    BankSystem bank("tests/tmp_data");

    // Test account creation with valid and invalid inputs
    bool c1 = bank.createAccount("3520188888881", "Hamza Ali", "HBL", 50000.0);
    assertTest("Create Account 1 (HBL) succeeds", c1);

    bool cDup = bank.createAccount("3520188888881", "Duplicate Guy", "HBL", 10000.0);
    assertTest("Reject account creation with duplicate CNIC", !cDup);

    bool cBadCnic = bank.createAccount("35201ABC", "Bad CNIC", "HBL", 10000.0);
    assertTest("Reject invalid CNIC length/non-digits", !cBadCnic);

    assertTest("Reject name containing '|' (file separator)", !bank.createAccount("3520188888871", "Ali|Khan", "HBL", 100.0));
    assertTest("Reject name made only of spaces", !bank.createAccount("3520188888872", "    ", "HBL", 100.0));
    assertTest("Reject name with digits", !bank.createAccount("3520188888873", "Ali123", "HBL", 100.0));
    assertTest("Reject bank code with symbols", !bank.createAccount("3520188888874", "Ali Khan", "H|BL", 100.0));

    // C2 & Rule 8 Validation tests: strictly reject trailing non-digits & huge overflows
    double dummyAmt = 0.0;
    long long dummyInt = 0;
    assertTest("C2 Validation: '1abc' rejected as integer", !BankSystem::isValidInteger("1abc", dummyInt));
    assertTest("C2 Validation: empty string rejected as integer", !BankSystem::isValidInteger("", dummyInt));
    assertTest("C2 Validation: '500xyz' rejected as amount", !BankSystem::isValidAmount("500xyz", dummyAmt));
    assertTest("C2 Validation: '12.34.56' rejected as amount", !BankSystem::isValidAmount("12.34.56", dummyAmt));
    assertTest("C2 Validation: '-50' rejected as amount", !BankSystem::isValidAmount("-50", dummyAmt));
    assertTest("C2 Validation: '500.75' accepted as valid amount", BankSystem::isValidAmount("500.75", dummyAmt) && std::abs(dummyAmt - 500.75) < 0.001);
    assertTest("Rule 8 Cap: 20-digit amount rejected (prevents 64-bit overflow)", !BankSystem::isValidAmount("100000000000000000000", dummyAmt));
    assertTest("Rule 8 Cap: amount > 999 Billion rejected", !BankSystem::isValidAmount("10000000000000.00", dummyAmt));

    // C3 Money formatting test (2 decimal places without <iomanip>)
    assertTest("C3 Formatter: formatMoney(850000.0) == '850000.00'", BankSystem::formatMoney(850000.0) == "850000.00");
    assertTest("C3 Formatter: formatMoney(12.5) == '12.50'", BankSystem::formatMoney(12.5) == "12.50");

    // Corrupted record loader safety test
    Account* badAcc = Account::fromFileLine("corrupted|invalid|data");
    assertTest("Loader Guard: corrupted line returns nullptr safely without crash", badAcc == nullptr);

    bool c2 = bank.createAccount("3520188888882", "Fatima Tariq", "hbl", 30000.0);
    assertTest("Create Account 2 with lowercase bank 'hbl' succeeds", c2);

    bool c3 = bank.createAccount("3520188888883", "Bilal Khan", "UBL", 20000.0);
    assertTest("Create Account 3 (UBL - different bank) succeeds", c3);

    Account* a1 = bank.findByCnic("3520188888881");
    Account* a2 = bank.findByCnic("3520188888882");
    Account* a3 = bank.findByCnic("3520188888883");
    if (a1 == nullptr || a2 == nullptr || a3 == nullptr) {
        assertTest("Accounts 1-3 found by CNIC (cannot continue integration tests)", false);
        return;
    }
    assertTest("Bank code stored in uppercase ('hbl' -> 'HBL')", a2->getBankCode() == "HBL");

    long long no1 = a1->getAccountNo();
    long long no2 = a2->getAccountNo();
    long long no3 = a3->getAccountNo();

    // Test deposit and withdraw
    bank.deposit(no1, 10000.0);
    assertTest("Deposit 10,000 adds to balance", a1->getBalance() == 60000.0);

    bool dOverflow = bank.deposit(no1, 999999999999.0);
    assertTest("Reject deposit that would breach max balance cap (1 Trillion)", !dOverflow);

    bool wFail = bank.withdraw(no1, 100000.0);
    assertTest("Withdrawal with insufficient funds rejected", !wFail && a1->getBalance() == 60000.0);

    bool wOk = bank.withdraw(no1, 5000.0);
    assertTest("Valid withdrawal deducted", wOk && a1->getBalance() == 55000.0);

    assertTest("Operations on a missing account are rejected", !bank.deposit(1999999999LL, 10.0) &&
               !bank.withdraw(1999999999LL, 10.0) && !bank.transfer(no1, 1999999999LL, 10.0));

    // Test Intra-Bank Transfer (same bank: HBL to 'hbl' stored as HBL)
    int qBefore = bank.getPendingQueueSize();
    bool sameBankTx = bank.transfer(no1, no2, 15000.0);
    assertTest("Intra-bank transfer executes immediately (HBL to hbl counts as same bank)", sameBankTx &&
               bank.getPendingQueueSize() == qBefore && a1->getBalance() == 40000.0 && a2->getBalance() == 45000.0);

    // Test Inter-Bank Transfer (different bank: HBL to UBL) -> Queued
    int initQ = bank.getPendingQueueSize();
    bool interBankTx = bank.transfer(no1, no3, 10000.0);
    assertTest("Inter-bank transfer enqueued into FIFO Queue", interBankTx &&
               bank.getPendingQueueSize() == initQ + 1 && a1->getBalance() == 40000.0);

    // Process pending queue
    int processed = bank.processPendingTransfers();
    assertTest("Pending inter-bank transfer executed by processPendingTransfers", processed == 1 &&
               a1->getBalance() == 30000.0 && a3->getBalance() == 30000.0);

    // Test Reverse Last N Transactions using Stack: last txn of a1 is the 10,000 transfer to a3
    int reversed = bank.reverseLastN(no1, 1);
    assertTest("Reverse last 1 transaction (transfer) refunds both sides", reversed == 1 &&
               a1->getBalance() == 40000.0 && a3->getBalance() == 20000.0);

    // Reversal order must be NEWEST first: deposit 100, then withdraw 100, then reverse both.
    // Undoing the withdraw first (+100) makes it possible to undo the deposit (-100).
    bank.createAccount("3520188888884", "Order Test", "AIR", 0.0);
    Account* ord = bank.findByCnic("3520188888884");
    long long noOrd = ord->getAccountNo();
    bank.deposit(noOrd, 100.0);
    bank.withdraw(noOrd, 100.0);
    int revBoth = bank.reverseLastN(noOrd, 2);
    assertTest("Stack reversal undoes newest first: 2 of 2 reversed, balance back to 0",
               revBoth == 2 && ord->getBalance() == 0.0);

    bank.deposit(noOrd, 100.0);
    bank.deposit(noOrd, 50.0);
    bank.reverseLastN(noOrd, 1);
    assertTest("Reverse last 1 removes only the newest deposit (50)", ord->getBalance() == 100.0);
    assertTest("Already-reversed transactions are skipped on a later reversal",
               bank.reverseLastN(noOrd, 10) == 1 && ord->getBalance() == 0.0);

    // Test Delete Account (AVL Tree + Hash Table removal)
    bool delActiveFail = bank.deleteAccount(no1);
    assertTest("Reject closing account with positive balance", !delActiveFail);

    bool cDel = bank.createAccount("3520199999999", "Closing Temp", "AIR", 0.0);
    assertTest("Create zero-balance account for deletion test", cDel);
    Account* aDel = bank.findByCnic("3520199999999");
    long long noDel = aDel->getAccountNo();

    bool delSuccess = bank.deleteAccount(noDel);
    assertTest("Delete account with zero balance succeeds", delSuccess);
    assertTest("Deleted account not found in AVL Tree", bank.findByAccountNo(noDel) == nullptr);
    assertTest("Deleted account not found in Hash Table", bank.findByCnic("3520199999999") == nullptr);

    // Fraud ring inside BankSystem, then close one ring member -> ring disappears
    bank.createAccount("3520177777771", "Ring One", "MCB", 300.0);
    bank.createAccount("3520177777772", "Ring Two", "MCB", 300.0);
    bank.createAccount("3520177777773", "Ring Three", "MCB", 300.0);
    long long r1 = bank.findByCnic("3520177777771")->getAccountNo();
    long long r2 = bank.findByCnic("3520177777772")->getAccountNo();
    long long r3 = bank.findByCnic("3520177777773")->getAccountNo();
    bank.transfer(r1, r2, 100.0);
    bank.transfer(r2, r3, 100.0);
    bank.transfer(r3, r1, 400.0); // r3 now has 0 balance
    assertTest("BankSystem flags the ring r1 -> r2 -> r3 -> r1", bank.detectFraudCycles() == 1);
    assertTest("Closing ring member r3 also removes its graph edges (no cycle left)",
               bank.deleteAccount(r3) && bank.detectFraudCycles() == 0);
}

// 9. Test File Persistence (save -> reload into a fresh system)
void testPersistence() {
    std::cout << "\n=== 9. TESTING FILE PERSISTENCE (SAVE & RELOAD) ===\n";
    const std::string dir = "tests/tmp_data";

    long long noA = 0, noB = 0;
    {
        BankSystem bank(dir);
        bank.createAccount("3520166666661", "Saved Person", "HBL", 1000.0);
        bank.createAccount("3520166666662", "Other Person", "UBL", 2000.0);
        noA = bank.findByCnic("3520166666661")->getAccountNo();
        noB = bank.findByCnic("3520166666662")->getAccountNo();
        bank.deposit(noA, 250.50);
        bank.transfer(noA, noB, 300.0); // inter-bank -> stays in the pending queue
        assertTest("Save to tests/tmp_data succeeds", bank.saveAll(dir));
    }

    BankSystem reloaded(dir);
    assertTest("Reload from tests/tmp_data succeeds", reloaded.loadAll(dir));
    Account* a = reloaded.findByAccountNo(noA);
    Account* b = reloaded.findByCnic("3520166666662");
    assertTest("Both accounts restored with AVL and Hash Table indexes", a != nullptr && b != nullptr &&
               reloaded.getAccountCount() == 2);
    if (a != nullptr && b != nullptr) {
        assertTest("Balance with cents restored exactly (1250.50)", std::abs(a->getBalance() - 1250.50) < 0.001);
        assertTest("Transaction history restored (2 txns in DLL)", a->getHistory().getSize() == 2);
        assertTest("Pending inter-bank request restored in FIFO queue", reloaded.getPendingQueueSize() == 1);
        reloaded.createAccount("3520166666663", "Third Person", "HBL", 0.0);
        Account* c = reloaded.findByCnic("3520166666663");
        assertTest("New account numbers continue after the loaded ones",
                   c != nullptr && c->getAccountNo() == noB + 1);
    }

    // Files with Windows line endings (\r\n), a blank line and a corrupt line must still load
    {
        std::ofstream acc((dir + "/accounts.dat").c_str(), std::ios::binary);
        acc << "1000000001|3520155555551|Crlf Person|HBL|500.00|0\r\n"
            << "\r\n"
            << "garbage line without fields\r\n"
            << "1000000002|3520155555552|Crlf Two|HBL|700.00|1\r\n";
        std::ofstream txn((dir + "/transactions.dat").c_str(), std::ios::binary);
        txn << "1000000001|5000000001|DEPOSIT|0|1000000001|500.00|1700000000|1\r\n";
        std::ofstream req((dir + "/pending.dat").c_str(), std::ios::binary);
        req << "";
    }
    BankSystem crlf(dir);
    crlf.loadAll(dir);
    Account* c1 = crlf.findByAccountNo(1000000001LL);
    assertTest("CRLF file loads 2 good accounts and skips the corrupt line", crlf.getAccountCount() == 2);
    assertTest("CRLF 'reversed' flag (1\\r) read correctly",
               c1 != nullptr && c1->getHistory().getHead() != nullptr && c1->getHistory().getHead()->data.isReversed());

    BankSystem missing("tests/no_such_folder");
    assertTest("Loading from a missing folder fails safely (no crash)", !missing.loadAll("tests/no_such_folder"));
}

// Reads a whole text file into one string (used to check the warnings the loader printed)
static std::string readWholeFile(const std::string& path) {
    std::ifstream in(path.c_str());
    std::string all, line;
    while (std::getline(in, line)) {
        all += line + "\n";
    }
    return all;
}

static int countText(const std::string& text, const std::string& needle) {
    int n = 0;
    size_t pos = text.find(needle);
    while (pos != std::string::npos) {
        n++;
        pos = text.find(needle, pos + needle.length());
    }
    return n;
}

// Runs loadAll while sending everything it prints into a log file, and returns that text
static std::string loadAndCaptureOutput(BankSystem& bank, const std::string& dir) {
    const std::string logPath = dir + "/load_log.dat"; // .dat so .gitignore and the RAR command skip it
    {
        std::ofstream log(logPath.c_str());
        std::streambuf* original = std::cout.rdbuf(log.rdbuf());
        bank.loadAll(dir);
        std::cout.rdbuf(original);
    }
    return readWholeFile(logPath);
}

// 10. Invalid values in data files must be WARNED about and SKIPPED, never silently "fixed"
void testInvalidDataFiles() {
    std::cout << "\n=== 10. TESTING INVALID DATA FILES (WARN AND SKIP) ===\n";
    const std::string dir = "tests/tmp_data";

    // Parser level: each bad field gives nullptr and a reason
    std::string err;
    Account* good = Account::fromFileLine("1000000001|3520100000001|Good One|hbl|5000.50|0", err);
    assertTest("Parser: valid account line accepted (bank 'hbl' stored as 'HBL')",
               good != nullptr && good->getBankCode() == "HBL" && good->getBalance() == 5000.50);
    delete good;
    assertTest("Parser: negative balance rejected with a reason",
               Account::fromFileLine("1000000002|3520100000002|A B|HBL|-500.00|1", err) == nullptr &&
               err.find("invalid balance") != std::string::npos);
    assertTest("Parser: huge balance rejected",
               Account::fromFileLine("1000000003|3520100000003|A B|HBL|99999999999999.00|2", err) == nullptr);
    assertTest("Parser: balance '1e9' rejected",
               Account::fromFileLine("1000000004|3520100000004|A B|HBL|1e9|3", err) == nullptr);
    assertTest("Parser: empty balance rejected",
               Account::fromFileLine("1000000005|3520100000005|A B|HBL||4", err) == nullptr);
    assertTest("Parser: CNIC with letters rejected",
               Account::fromFileLine("1000000006|35201ABCDEFGH|A B|HBL|100.00|5", err) == nullptr &&
               err.find("invalid CNIC") != std::string::npos);
    assertTest("Parser: 3-digit CNIC rejected",
               Account::fromFileLine("1000000007|352|A B|HBL|100.00|6", err) == nullptr);
    assertTest("Parser: non-numeric count field rejected",
               Account::fromFileLine("1000000008|3520100000008|A B|HBL|100.00|abc", err) == nullptr &&
               err.find("count") != std::string::npos);
    assertTest("Parser: empty bank code rejected",
               Account::fromFileLine("1000000009|3520100000009|A B||100.00|8", err) == nullptr &&
               err == "empty bank code");

    Transaction t;
    assertTest("Parser: unknown transaction type rejected",
               !Transaction::fromFileLine("5000000002|DEPOSITT|0|1|10.00|1790795400|0", t, err));
    assertTest("Parser: negative transaction amount rejected",
               !Transaction::fromFileLine("5000000003|WITHDRAW|1|0|-10.00|1790795500|0", t, err));
    TransferRequest r;
    assertTest("Parser: unknown pending status rejected",
               !TransferRequest::fromFileLine("7000000004|1|2|HBL|UBL|100.00|1790796400|WAITING", r, err));

    // Loader level: a file mixing good and bad lines
    {
        std::ofstream acc((dir + "/accounts.dat").c_str());
        acc << "1000000001|3520100000001|Good One|HBL|5000.00|0\n"
            << "1000000002|3520100000002|Negative Balance|HBL|-500.00|1\n"
            << "1000000003|3520100000003|Huge Balance|HBL|99999999999999.00|2\n"
            << "1000000004|3520100000004|Exponent Balance|HBL|1e9|3\n"
            << "1000000005|3520100000005|Empty Balance|HBL||4\n"
            << "1000000006|35201ABCDEFGH|Letters In Cnic|HBL|100.00|5\n"
            << "1000000007|352|Short Cnic|HBL|100.00|6\n"
            << "1000000008|3520100000008|Bad Count|HBL|100.00|abc\n"
            << "1000000009|3520100000009|Empty Bank||100.00|8\n"
            << "1000000010|3520100000010|Good Two|UBL|7000.50|9\n";
        std::ofstream txn((dir + "/transactions.dat").c_str());
        txn << "1000000001|5000000001|DEPOSIT|0|1000000001|5000.00|1790795388|0\n"
            << "1000000001|5000000002|DEPOSITT|0|1000000001|10.00|1790795400|0\n"
            << "1000000002|5000000003|DEPOSIT|0|1000000002|100.00|1790795800|0\n";
        std::ofstream req((dir + "/pending.dat").c_str());
        req << "7000000001|1000000001|1000000010|HBL|UBL|100.00|1790796100|PENDING\n"
            << "7000000002|1000000001|1000000010|HBL|UBL|-5.00|1790796200|PENDING\n";
    }
    BankSystem bank(dir);
    std::string out = loadAndCaptureOutput(bank, dir);

    assertTest("Only the 2 valid accounts are loaded (8 bad lines skipped)", bank.getAccountCount() == 2);
    assertTest("Negative / huge / 1e9 / empty balance accounts are NOT loaded (not clamped)",
               bank.findByAccountNo(1000000002LL) == nullptr && bank.findByAccountNo(1000000003LL) == nullptr &&
               bank.findByAccountNo(1000000004LL) == nullptr && bank.findByAccountNo(1000000005LL) == nullptr);
    assertTest("Bad CNIC / count / bank code accounts are NOT loaded",
               bank.findByAccountNo(1000000006LL) == nullptr && bank.findByAccountNo(1000000007LL) == nullptr &&
               bank.findByAccountNo(1000000008LL) == nullptr && bank.findByAccountNo(1000000009LL) == nullptr);
    assertTest("A warning naming the file and line is printed for every skipped line (11)",
               countText(out, " skipped: ") == 11 && countText(out, "accounts.dat line ") == 8);
    assertTest("Warnings give the reason (balance, CNIC, count, bank code)",
               countText(out, "invalid balance") == 4 && countText(out, "invalid CNIC") == 2 &&
               countText(out, "invalid vertex id / count") == 1 && countText(out, "empty bank code") == 1);
    assertTest("Summary line reports 11 skipped lines",
               out.find("11 invalid line(s) were skipped (8 account, 2 transaction, 1 pending)") != std::string::npos);
    Account* g1 = bank.findByAccountNo(1000000001LL);
    assertTest("Good lines around the bad ones still load (1 txn, 1 pending)",
               g1 != nullptr && g1->getHistory().getSize() == 1 && bank.getPendingQueueSize() == 1);

    // A file with many bad lines: only the first 20 warnings are printed, the rest are counted
    {
        std::ofstream acc((dir + "/accounts.dat").c_str());
        for (int i = 1; i <= 25; ++i) {
            acc << (1000000000 + i) << "|BADCNIC|Name|HBL|100.00|0\n";
        }
        std::ofstream txn((dir + "/transactions.dat").c_str());
        std::ofstream req((dir + "/pending.dat").c_str());
    }
    BankSystem flood(dir);
    std::string out2 = loadAndCaptureOutput(flood, dir);
    assertTest("25 bad lines: 20 warnings shown, then '... and 5 more'",
               flood.getAccountCount() == 0 && countText(out2, " skipped: ") == 20 &&
               out2.find("... and 5 more invalid line(s)") != std::string::npos);
}

// 11. Test Full 1,200+ Dataset and Advanced Features
void testFullDatasetAndFeatures() {
    std::cout << "\n=== 11. TESTING FULL 1,200+ ACCOUNTS DATASET & ADVANCED FEATURES ===\n";
    BankSystem bank("data");

    bool loaded = bank.loadAll("data");
    assertTest("Successfully loaded dataset from data/", loaded);
    int total = bank.getAccountCount();
    assertTest("Dataset has at least 1,000 accounts in the AVL tree", total >= 1000);
    assertTest("Graph has one vertex per account", bank.getGraphVertexCount() == total);

    // Test Search: AVL Tree O(log n) vs Hash Table O(1)
    Account* accByNo = bank.findByAccountNo(1000000006LL);
    assertTest("AVL Tree finds Account #1000000006 in O(log n)", accByNo != nullptr);

    if (accByNo != nullptr) {
        Account* accByCnic = bank.findByCnic(accByNo->getCnic());
        assertTest("Hash Table finds same account by 13-digit CNIC in O(1) avg",
                   accByCnic != nullptr && accByCnic->getAccountNo() == accByNo->getAccountNo());
    }

    // Diagnostics check
    bank.printSystemDiagnostics();

    // Advanced Requirement: Fraud Detection on the full transfer graph (4 rings planted by the generator)
    std::cout << "\nExecuting Advanced Requirement: Fraud Cycle Detection (Iterative DFS):\n";
    int rings = bank.detectFraudCycles();
    assertTest("All 4 planted fraud rings detected in the dataset (>= 4 cycles)", rings >= 4);

    // Advanced Requirement: Top 10 Accounts by Balance using Max-Heap, checked against a linear scan
    std::cout << "\nExecuting Advanced Requirement: Top 10 by Balance (Max-Heap):\n";
    bank.showTop10();
    HeapItem top[10];
    int got = bank.getTopAccounts(10, top);
    bool ordered = (got == 10);
    for (int i = 1; i < got; ++i) {
        if (top[i].balance > top[i - 1].balance) ordered = false;
    }
    double maxSeen = 0.0;
    int scanned = 0;
    for (long long no = 1000000001LL; no < 1000000001LL + total; ++no) {
        Account* acc = bank.findByAccountNo(no);
        if (acc != nullptr) {
            scanned++;
            if (acc->getBalance() > maxSeen) maxSeen = acc->getBalance();
        }
    }
    assertTest("Top 10 is in descending order", ordered);
    assertTest("Heap #1 equals the true maximum balance from a linear scan",
               got > 0 && scanned > 0 && std::abs(top[0].balance - maxSeen) < 0.001);

    // Feature: Process Pending Inter-Bank Transfers (FIFO Queue)
    std::cout << "\nExecuting Feature: Process Pending Inter-Bank Transfer Queue:\n";
    bank.processPendingTransfers();
    assertTest("Queue is empty after processing every pending request", bank.getPendingQueueSize() == 0);

    // Advanced Requirement: Reverse Last N Transactions using Stack
    std::cout << "\nExecuting Advanced Requirement: Reverse Last 2 Transactions of Acc #1000000006:\n";
    int reversed = bank.reverseLastN(1000000006LL, 2);
    assertTest("Reversal on a dataset account reverses at least 1 transaction", reversed >= 1);
}

int main() {
    std::cout << "=================================================================\n";
    std::cout << "       AIR UNIVERSITY - CS 216L DATA STRUCTURES LAB             \n";
    std::cout << "            COMPREHENSIVE AUTOMATED TEST SUITE                   \n";
    std::cout << "=================================================================\n";

    testStack();
    testQueue();
    testDoublyLinkedList();
    testAVLTree();
    testHashTable();
    testMaxHeap();
    testDirectedGraph();
    testBankSystemIntegration();
    testPersistence();
    testInvalidDataFiles();
    testFullDatasetAndFeatures();

    std::cout << "\n=================================================================\n";
    std::cout << "  TOTAL TESTS PASSED: " << testsPassed << "\n";
    std::cout << "  TOTAL TESTS FAILED: " << testsFailed << "\n";
    std::cout << "=================================================================\n";

    return (testsFailed == 0) ? 0 : 1;
}
