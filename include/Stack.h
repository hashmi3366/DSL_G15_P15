#ifndef STACK_H
#define STACK_H

#include <iostream>
#include <cstdlib>

/**
 * @brief Generic Dynamic Array Stack implementation from scratch.
 * @note Complies with CS 216L constraints: No STL containers used.
 */
template <typename T>
class Stack {
private:
    T* data;
    int capacity;
    int topIndex;

    void grow() {
        int newCapacity = capacity * 2;
        if (newCapacity < 16) newCapacity = 16;
        T* newData = new T[newCapacity];
        for (int i = 0; i <= topIndex; ++i) {
            newData[i] = data[i];
        }
        delete[] data;
        data = newData;
        capacity = newCapacity;
    }

public:
    explicit Stack(int initialCapacity = 16) {
        if (initialCapacity < 4) initialCapacity = 4;
        capacity = initialCapacity;
        data = new T[capacity];
        topIndex = -1;
    }

    ~Stack() {
        delete[] data;
        data = nullptr;
    }

    // Copy constructor (deep copy)
    Stack(const Stack& other) {
        capacity = other.capacity;
        topIndex = other.topIndex;
        data = new T[capacity];
        for (int i = 0; i <= topIndex; ++i) {
            data[i] = other.data[i];
        }
    }

    // Assignment operator (deep copy)
    Stack& operator=(const Stack& other) {
        if (this != &other) {
            delete[] data;
            capacity = other.capacity;
            topIndex = other.topIndex;
            data = new T[capacity];
            for (int i = 0; i <= topIndex; ++i) {
                data[i] = other.data[i];
            }
        }
        return *this;
    }

    void push(const T& item) {
        if (topIndex + 1 >= capacity) {
            grow();
        }
        data[++topIndex] = item;
    }

    bool pop(T& out) {
        if (isEmpty()) {
            return false;
        }
        out = data[topIndex--];
        return true;
    }

    bool pop() {
        if (isEmpty()) {
            return false;
        }
        topIndex--;
        return true;
    }

    bool peek(T& out) const {
        if (isEmpty()) {
            return false;
        }
        out = data[topIndex];
        return true;
    }

    bool isEmpty() const {
        return topIndex < 0;
    }

    int size() const {
        return topIndex + 1;
    }

    void clear() {
        topIndex = -1;
    }
};

#endif // STACK_H
