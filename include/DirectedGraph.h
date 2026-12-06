#ifndef DIRECTED_GRAPH_H
#define DIRECTED_GRAPH_H

#include <iostream>
#include "Stack.h"

struct EdgeNode {
    int to;             // Target vertex ID
    double totalAmount; // Total money transferred
    int txnCount;       // Number of transactions on this edge
    EdgeNode* next;

    EdgeNode(int t, double amt, int cnt = 1)
        : to(t), totalAmount(amt), txnCount(cnt), next(nullptr) {}
};

struct CycleRecord {
    int* path;          // Array of vertex IDs forming the cycle (length + 1 elements, starts and ends at same vertex)
    int length;         // Number of edges in the cycle
    double totalAmount; // Sum of transfer amounts along the cycle
    CycleRecord* next;

    CycleRecord(const int* p, int len, double amt)
        : length(len), totalAmount(amt), next(nullptr) {
        path = new int[len + 1];
        for (int i = 0; i <= len; ++i) {
            path[i] = p[i];
        }
    }

    ~CycleRecord() {
        delete[] path;
        path = nullptr;
    }
};

/**
 * @brief Directed Graph with adjacency lists to represent money transfers between accounts.
 * @details Performs cycle detection via Iterative DFS with White/Grey/Black colors and Stack<T>.
 *          Detects cycles of length >= 3 (e.g., A -> B -> C -> A) as suspicious fraud loops.
 * @note Complies with CS 216L constraints: No STL containers used.
 */
class DirectedGraph {
private:
    EdgeNode** adj;
    int vertexCount;
    int capacity;

    enum VertexColor {
        WHITE = 0,
        GREY = 1,
        BLACK = 2
    };

    struct DFSFrame {
        int u;
        EdgeNode* currEdge;
    };

    void grow() {
        int newCap = capacity * 2;
        if (newCap < 16) newCap = 16;
        EdgeNode** newAdj = new EdgeNode*[newCap];
        for (int i = 0; i < vertexCount; ++i) {
            newAdj[i] = adj[i];
        }
        for (int i = vertexCount; i < newCap; ++i) {
            newAdj[i] = nullptr;
        }
        delete[] adj;
        adj = newAdj;
        capacity = newCap;
    }

public:
    explicit DirectedGraph(int initialCap = 1024) : vertexCount(0) {
        if (initialCap < 16) initialCap = 16;
        capacity = initialCap;
        adj = new EdgeNode*[capacity];
        for (int i = 0; i < capacity; ++i) {
            adj[i] = nullptr;
        }
    }

    ~DirectedGraph() {
        clear();
        delete[] adj;
        adj = nullptr;
    }

    DirectedGraph(const DirectedGraph&) = delete;
    DirectedGraph& operator=(const DirectedGraph&) = delete;

    int addVertex() {
        if (vertexCount >= capacity) {
            grow();
        }
        adj[vertexCount] = nullptr;
        return vertexCount++;
    }

    void addEdge(int from, int to, double amount) {
        if (from < 0 || from >= vertexCount || to < 0 || to >= vertexCount) {
            return;
        }
        // Check if edge already exists
        EdgeNode* curr = adj[from];
        while (curr != nullptr) {
            if (curr->to == to) {
                curr->totalAmount += amount;
                curr->txnCount++;
                return;
            }
            curr = curr->next;
        }

        // Add new edge node at head
        EdgeNode* newNode = new EdgeNode(to, amount, 1);
        newNode->next = adj[from];
        adj[from] = newNode;
    }

    void reduceEdge(int from, int to, double amount) {
        if (from < 0 || from >= vertexCount || to < 0 || to >= vertexCount) {
            return;
        }
        EdgeNode* curr = adj[from];
        EdgeNode* prev = nullptr;

        while (curr != nullptr) {
            if (curr->to == to) {
                curr->totalAmount -= amount;
                curr->txnCount--;
                if (curr->txnCount <= 0 || curr->totalAmount <= 0.000001) {
                    // Remove edge entirely
                    if (prev == nullptr) {
                        adj[from] = curr->next;
                    } else {
                        prev->next = curr->next;
                    }
                    delete curr;
                }
                return;
            }
            prev = curr;
            curr = curr->next;
        }
    }

    /**
     * @brief Deletes every edge leaving v and every edge entering v. O(V + E).
     *        Used when an account is closed so it can no longer appear in a fraud cycle.
     */
    void removeVertexEdges(int v) {
        if (v < 0 || v >= vertexCount) {
            return;
        }
        // 1. Outgoing edges: free v's whole adjacency list
        EdgeNode* curr = adj[v];
        while (curr != nullptr) {
            EdgeNode* temp = curr;
            curr = curr->next;
            delete temp;
        }
        adj[v] = nullptr;

        // 2. Incoming edges: remove the node pointing to v from every other list
        for (int u = 0; u < vertexCount; ++u) {
            EdgeNode* prev = nullptr;
            curr = adj[u];
            while (curr != nullptr) {
                if (curr->to == v) {
                    if (prev == nullptr) {
                        adj[u] = curr->next;
                    } else {
                        prev->next = curr->next;
                    }
                    delete curr;
                    break; // addEdge merges repeats, so there is at most one u -> v edge
                }
                prev = curr;
                curr = curr->next;
            }
        }
    }

    bool hasEdge(int from, int to) const {
        if (from < 0 || from >= vertexCount || to < 0 || to >= vertexCount) {
            return false;
        }
        EdgeNode* curr = adj[from];
        while (curr != nullptr) {
            if (curr->to == to) return true;
            curr = curr->next;
        }
        return false;
    }

    double getEdgeAmount(int from, int to) const {
        if (from < 0 || from >= vertexCount || to < 0 || to >= vertexCount) {
            return 0.0;
        }
        EdgeNode* curr = adj[from];
        while (curr != nullptr) {
            if (curr->to == to) return curr->totalAmount;
            curr = curr->next;
        }
        return 0.0;
    }

    int getVertexCount() const {
        return vertexCount;
    }

    EdgeNode* getAdjList(int u) const {
        if (u < 0 || u >= vertexCount) return nullptr;
        return adj[u];
    }

    /**
     * @brief Finds every simple money cycle (A -> B -> C -> A) using an iterative DFS with Stack<T>.
     *
     * Idea: for each start account s (in order 0, 1, 2, ...), walk every simple path that leaves s
     * and only uses accounts that have NOT been a start yet. If an edge leads back to s, the path
     * is a cycle. Because s is always the smallest vertex id in the cycles it finds, every cycle is
     * reported exactly once (no rotations / duplicates).
     *
     * Colors:
     *   WHITE = free (may be added to the current path)
     *   GREY  = on the current DFS path (so the path never repeats an account)
     *   BLACK = already used as a start; all of its cycles were reported, so skip it
     *
     * A grey vertex turns back to WHITE when we backtrack off it, which lets a different
     * path reuse it. This is what lets the search find overlapping rings that a single
     * back-edge DFS misses.
     *
     * @param minLen    Minimum cycle length in hops (3 = A->B->C->A; 2-way swaps A<->B are ignored).
     * @param maxLen    Longest cycle searched, in hops (bounds the work on dense graphs).
     * @param maxCycles Stop after this many cycles have been recorded.
     * @param truncated If not null, set to true when maxCycles or the work budget stopped the search.
     * @return Linked list of CycleRecord in discovery order (free with freeCycleRecords).
     */
    CycleRecord* detectCycles(int minLen = 3, int maxLen = 10, int maxCycles = 100,
                              bool* truncated = nullptr) const {
        if (truncated != nullptr) *truncated = false;
        if (vertexCount == 0 || maxLen < minLen) return nullptr;

        const long long WORK_BUDGET = 50000000LL; // max edge checks before giving up
        long long work = 0;
        int found = 0;
        bool stopped = false;

        int* color = new int[vertexCount];
        for (int i = 0; i < vertexCount; ++i) {
            color[i] = WHITE;
        }
        int* path = new int[maxLen + 1]; // path[i] = vertex at depth i of the current DFS path

        CycleRecord* headRecord = nullptr;
        CycleRecord* tailRecord = nullptr;

        for (int s = 0; s < vertexCount && !stopped; ++s) {
            if (adj[s] == nullptr) {
                color[s] = BLACK; // no outgoing money, cannot start a cycle
                continue;
            }

            Stack<DFSFrame> st(maxLen + 4);
            DFSFrame startFrame;
            startFrame.u = s;
            startFrame.currEdge = adj[s];
            st.push(startFrame);
            path[0] = s;
            color[s] = GREY;

            while (!st.isEmpty() && !stopped) {
                DFSFrame topFrame;
                st.peek(topFrame);
                int u = topFrame.u;

                if (topFrame.currEdge == nullptr) {
                    // Every edge out of u is explored: backtrack and free u for other paths
                    st.pop();
                    if (u != s) color[u] = WHITE;
                    continue;
                }

                // Take the next edge of u and advance u's edge pointer for the next visit
                EdgeNode* edge = topFrame.currEdge;
                topFrame.currEdge = edge->next;
                st.pop();
                st.push(topFrame);

                if (++work > WORK_BUDGET) {
                    stopped = true;
                    break;
                }

                int v = edge->to;
                int depth = st.size(); // number of vertices on the path = hops if we close at s

                if (v == s) {
                    if (depth >= minLen) {
                        // path[0..depth-1] followed by s is a cycle
                        path[depth] = s;
                        double cycleAmount = 0.0;
                        for (int i = 0; i < depth; ++i) {
                            cycleAmount += getEdgeAmount(path[i], path[i + 1]);
                        }
                        CycleRecord* rec = new CycleRecord(path, depth, cycleAmount);
                        if (headRecord == nullptr) {
                            headRecord = rec;
                        } else {
                            tailRecord->next = rec;
                        }
                        tailRecord = rec;
                        found++;
                        if (found >= maxCycles) {
                            stopped = true;
                        }
                    }
                } else if (color[v] == WHITE && depth < maxLen) {
                    // Extend the path with v
                    color[v] = GREY;
                    path[depth] = v;
                    DFSFrame nextFrame;
                    nextFrame.u = v;
                    nextFrame.currEdge = adj[v];
                    st.push(nextFrame);
                }
                // GREY v (already on path) or BLACK v (earlier start) -> skip the edge
            }

            // Reset any vertex left GREY if the search stopped early, then retire s
            DFSFrame leftover;
            while (st.pop(leftover)) {
                color[leftover.u] = WHITE;
            }
            color[s] = BLACK;
        }

        if (truncated != nullptr) *truncated = stopped;
        delete[] color;
        delete[] path;
        return headRecord;
    }

    static void freeCycleRecords(CycleRecord* head) {
        while (head != nullptr) {
            CycleRecord* temp = head;
            head = head->next;
            delete temp;
        }
    }

    void clear() {
        for (int i = 0; i < vertexCount; ++i) {
            EdgeNode* curr = adj[i];
            while (curr != nullptr) {
                EdgeNode* temp = curr;
                curr = curr->next;
                delete temp;
            }
            adj[i] = nullptr;
        }
        vertexCount = 0;
    }
};

#endif // DIRECTED_GRAPH_H
