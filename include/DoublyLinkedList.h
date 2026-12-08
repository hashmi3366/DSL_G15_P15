#ifndef DOUBLY_LINKED_LIST_H
#define DOUBLY_LINKED_LIST_H

#include <iostream>

template <typename T>
struct DLNode {
    T data;
    DLNode<T>* prev;
    DLNode<T>* next;
    DLNode(const T& d) : data(d), prev(nullptr), next(nullptr) {}
};

/**
 * @brief Generic Doubly Linked List implementation from scratch.
 * @details Tail pointer allows O(1) append for logging transactions in chronological order.
 *          Backward traversal enables tail-first scan for reversing the last N transactions.
 * @note Complies with CS 216L constraints: No STL containers used.
 */
template <typename T>
class DoublyLinkedList {
private:
    DLNode<T>* head;
    DLNode<T>* tail;
    int size;

public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), size(0) {}

    ~DoublyLinkedList() {
        clear();
    }

    DoublyLinkedList(const DoublyLinkedList& other) : head(nullptr), tail(nullptr), size(0) {
        DLNode<T>* curr = other.head;
        while (curr != nullptr) {
            pushBack(curr->data);
            curr = curr->next;
        }
    }

    DoublyLinkedList& operator=(const DoublyLinkedList& other) {
        if (this != &other) {
            clear();
            DLNode<T>* curr = other.head;
            while (curr != nullptr) {
                pushBack(curr->data);
                curr = curr->next;
            }
        }
        return *this;
    }

    void pushBack(const T& item) {
        DLNode<T>* newNode = new DLNode<T>(item);
        if (isEmpty()) {
            head = tail = newNode;
        } else {
            newNode->prev = tail;
            tail->next = newNode;
            tail = newNode;
        }
        size++;
    }

    void pushFront(const T& item) {
        DLNode<T>* newNode = new DLNode<T>(item);
        if (isEmpty()) {
            head = tail = newNode;
        } else {
            newNode->next = head;
            head->prev = newNode;
            head = newNode;
        }
        size++;
    }

    bool popBack() {
        if (isEmpty()) {
            return false;
        }
        DLNode<T>* temp = tail;
        if (head == tail) {
            head = tail = nullptr;
        } else {
            tail = tail->prev;
            tail->next = nullptr;
        }
        delete temp;
        size--;
        return true;
    }

    bool popFront() {
        if (isEmpty()) {
            return false;
        }
        DLNode<T>* temp = head;
        if (head == tail) {
            head = tail = nullptr;
        } else {
            head = head->next;
            head->prev = nullptr;
        }
        delete temp;
        size--;
        return true;
    }

    bool removeNode(DLNode<T>* node) {
        if (node == nullptr) {
            return false;
        }
        if (node == head) {
            return popFront();
        }
        if (node == tail) {
            return popBack();
        }
        node->prev->next = node->next;
        node->next->prev = node->prev;
        delete node;
        size--;
        return true;
    }

    DLNode<T>* getHead() const {
        return head;
    }

    DLNode<T>* getTail() const {
        return tail;
    }

    int getSize() const {
        return size;
    }

    bool isEmpty() const {
        return head == nullptr;
    }

    void clear() {
        DLNode<T>* curr = head;
        while (curr != nullptr) {
            DLNode<T>* next = curr->next;
            delete curr;
            curr = next;
        }
        head = tail = nullptr;
        size = 0;
    }
};

#endif // DOUBLY_LINKED_LIST_H
