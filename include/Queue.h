#ifndef QUEUE_H
#define QUEUE_H

#include <iostream>

template <typename T>
struct QNode {
    T data;
    QNode<T>* next;
    QNode(const T& d) : data(d), next(nullptr) {}
};

/**
 * @brief Generic Linked Queue implementation from scratch (FIFO).
 * @note Complies with CS 216L constraints: No STL containers used.
 */
template <typename T>
class Queue {
private:
    QNode<T>* frontNode;
    QNode<T>* rearNode;
    int count;

public:
    Queue() : frontNode(nullptr), rearNode(nullptr), count(0) {}

    ~Queue() {
        clear();
    }

    Queue(const Queue& other) : frontNode(nullptr), rearNode(nullptr), count(0) {
        QNode<T>* curr = other.frontNode;
        while (curr != nullptr) {
            enqueue(curr->data);
            curr = curr->next;
        }
    }

    Queue& operator=(const Queue& other) {
        if (this != &other) {
            clear();
            QNode<T>* curr = other.frontNode;
            while (curr != nullptr) {
                enqueue(curr->data);
                curr = curr->next;
            }
        }
        return *this;
    }

    void enqueue(const T& item) {
        QNode<T>* newNode = new QNode<T>(item);
        if (isEmpty()) {
            frontNode = rearNode = newNode;
        } else {
            rearNode->next = newNode;
            rearNode = newNode;
        }
        count++;
    }

    bool dequeue(T& out) {
        if (isEmpty()) {
            return false;
        }
        QNode<T>* temp = frontNode;
        out = temp->data;
        frontNode = frontNode->next;
        if (frontNode == nullptr) {
            rearNode = nullptr;
        }
        delete temp;
        count--;
        return true;
    }

    bool dequeue() {
        if (isEmpty()) {
            return false;
        }
        QNode<T>* temp = frontNode;
        frontNode = frontNode->next;
        if (frontNode == nullptr) {
            rearNode = nullptr;
        }
        delete temp;
        count--;
        return true;
    }

    bool peek(T& out) const {
        if (isEmpty()) {
            return false;
        }
        out = frontNode->data;
        return true;
    }

    bool isEmpty() const {
        return frontNode == nullptr;
    }

    int size() const {
        return count;
    }

    void clear() {
        while (frontNode != nullptr) {
            QNode<T>* temp = frontNode;
            frontNode = frontNode->next;
            delete temp;
        }
        rearNode = nullptr;
        count = 0;
    }
};

#endif // QUEUE_H
