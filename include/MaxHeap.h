#ifndef MAX_HEAP_H
#define MAX_HEAP_H

#include <iostream>

struct HeapItem {
    long long accountNo;
    double balance;

    HeapItem() : accountNo(0), balance(0.0) {}
    HeapItem(long long no, double bal) : accountNo(no), balance(bal) {}
};

/**
 * @brief Array-based Binary Max-Heap implementation from scratch.
 * @details Supports O(n) buildHeap from an in-order traversal of the AVL tree
 *          and O(k log n) extraction of the Top 10 accounts without full sorting.
 * @note Complies with CS 216L constraints: No STL containers used.
 */
class MaxHeap {
private:
    HeapItem* items;
    int capacity;
    int count;

    void grow() {
        int newCap = capacity * 2;
        if (newCap < 16) newCap = 16;
        HeapItem* newItems = new HeapItem[newCap];
        for (int i = 0; i < count; ++i) {
            newItems[i] = items[i];
        }
        delete[] items;
        items = newItems;
        capacity = newCap;
    }

    void siftUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (items[i].balance > items[parent].balance) {
                HeapItem temp = items[i];
                items[i] = items[parent];
                items[parent] = temp;
                i = parent;
            } else {
                break;
            }
        }
    }

    void siftDown(int i) {
        while (true) {
            int left = 2 * i + 1;
            int right = 2 * i + 2;
            int largest = i;

            if (left < count && items[left].balance > items[largest].balance) {
                largest = left;
            }
            if (right < count && items[right].balance > items[largest].balance) {
                largest = right;
            }

            if (largest != i) {
                HeapItem temp = items[i];
                items[i] = items[largest];
                items[largest] = temp;
                i = largest;
            } else {
                break;
            }
        }
    }

public:
    explicit MaxHeap(int initialCap = 16) : count(0) {
        if (initialCap < 16) initialCap = 16;
        capacity = initialCap;
        items = new HeapItem[capacity];
    }

    ~MaxHeap() {
        delete[] items;
        items = nullptr;
    }

    MaxHeap(const MaxHeap& other) {
        capacity = other.capacity;
        count = other.count;
        items = new HeapItem[capacity];
        for (int i = 0; i < count; ++i) {
            items[i] = other.items[i];
        }
    }

    MaxHeap& operator=(const MaxHeap& other) {
        if (this != &other) {
            delete[] items;
            capacity = other.capacity;
            count = other.count;
            items = new HeapItem[capacity];
            for (int i = 0; i < count; ++i) {
                items[i] = other.items[i];
            }
        }
        return *this;
    }

    /**
     * @brief Builds max-heap in O(n) from an existing array of HeapItem.
     */
    void buildHeap(const HeapItem* arr, int n) {
        delete[] items;
        capacity = (n > 16) ? n + 16 : 16;
        items = new HeapItem[capacity];
        count = n;
        for (int i = 0; i < n; ++i) {
            items[i] = arr[i];
        }
        for (int i = (count / 2) - 1; i >= 0; --i) {
            siftDown(i);
        }
    }

    void insert(const HeapItem& item) {
        if (count >= capacity) {
            grow();
        }
        items[count] = item;
        siftUp(count);
        count++;
    }

    bool extractMax(HeapItem& out) {
        if (isEmpty()) {
            return false;
        }
        out = items[0];
        items[0] = items[count - 1];
        count--;
        if (count > 0) {
            siftDown(0);
        }
        return true;
    }

    bool peekMax(HeapItem& out) const {
        if (isEmpty()) {
            return false;
        }
        out = items[0];
        return true;
    }

    /**
     * @brief Extracts up to k items from the heap without full sorting.
     */
    void topK(int k, HeapItem* out, int& actualCount) {
        actualCount = 0;
        while (actualCount < k && !isEmpty()) {
            HeapItem maxItem;
            if (extractMax(maxItem)) {
                out[actualCount++] = maxItem;
            }
        }
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }

    void clear() {
        count = 0;
    }
};

#endif // MAX_HEAP_H
