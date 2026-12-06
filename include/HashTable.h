#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <iostream>
#include <string>
#include <cmath>

class Account; // Forward declaration (HashTable stores non-owning Account* pointers)

struct HashEntry {
    std::string key; // 13-digit CNIC
    Account* value;  // Non-owning pointer to Account
    HashEntry* next;

    HashEntry(const std::string& k, Account* v) : key(k), value(v), next(nullptr) {}
};

/**
 * @brief Hash Table using Separate Chaining for O(1) average lookup by CNIC.
 * @details Starts with prime capacity 2003 and automatically rehashes when load factor > 0.75.
 *          Stores non-owning pointers to Account objects (AVL tree owns the Account objects).
 * @note Complies with CS 216L constraints: No STL containers used.
 */
class HashTable {
private:
    HashEntry** table;
    int capacity;
    int count;
    double maxLoad;

    static bool isPrime(int n) {
        if (n <= 1) return false;
        if (n <= 3) return true;
        if (n % 2 == 0 || n % 3 == 0) return false;
        for (int i = 5; i * i <= n; i += 6) {
            if (n % i == 0 || n % (i + 2) == 0) return false;
        }
        return true;
    }

    static int nextPrime(int n) {
        if (n <= 2) return 2;
        int prime = n;
        if (prime % 2 == 0) prime++;
        while (!isPrime(prime)) {
            prime += 2;
        }
        return prime;
    }

    int hashCode(const std::string& key, int cap) const {
        unsigned long long h = 0;
        for (size_t i = 0; i < key.length(); ++i) {
            h = (h * 31 + static_cast<unsigned char>(key[i])) % cap;
        }
        return static_cast<int>(h);
    }

    void rehash() {
        int oldCap = capacity;
        HashEntry** oldTable = table;

        capacity = nextPrime(oldCap * 2 + 1);
        table = new HashEntry*[capacity];
        for (int i = 0; i < capacity; ++i) {
            table[i] = nullptr;
        }

        // Re-insert all entries into the new table
        for (int i = 0; i < oldCap; ++i) {
            HashEntry* curr = oldTable[i];
            while (curr != nullptr) {
                HashEntry* next = curr->next;
                int newIdx = hashCode(curr->key, capacity);
                curr->next = table[newIdx];
                table[newIdx] = curr;
                curr = next;
            }
        }
        delete[] oldTable;
    }

public:
    explicit HashTable(int initialCap = 2003, double maxL = 0.75)
        : capacity(initialCap), count(0), maxLoad(maxL) {
        if (!isPrime(capacity)) {
            capacity = nextPrime(capacity);
        }
        table = new HashEntry*[capacity];
        for (int i = 0; i < capacity; ++i) {
            table[i] = nullptr;
        }
    }

    ~HashTable() {
        clear();
        delete[] table;
        table = nullptr;
    }

    // Disable copy constructor and copy assignment to avoid double-free of chain nodes
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    bool insert(const std::string& cnic, Account* acc) {
        int idx = hashCode(cnic, capacity);
        HashEntry* curr = table[idx];
        while (curr != nullptr) {
            if (curr->key == cnic) {
                return false; // Duplicate CNIC rejected
            }
            curr = curr->next;
        }

        HashEntry* newEntry = new HashEntry(cnic, acc);
        newEntry->next = table[idx];
        table[idx] = newEntry;
        count++;

        if (loadFactor() > maxLoad) {
            rehash();
        }
        return true;
    }

    Account* find(const std::string& cnic) const {
        int idx = hashCode(cnic, capacity);
        HashEntry* curr = table[idx];
        while (curr != nullptr) {
            if (curr->key == cnic) {
                return curr->value;
            }
            curr = curr->next;
        }
        return nullptr;
    }

    bool remove(const std::string& cnic) {
        int idx = hashCode(cnic, capacity);
        HashEntry* curr = table[idx];
        HashEntry* prev = nullptr;

        while (curr != nullptr) {
            if (curr->key == cnic) {
                if (prev == nullptr) {
                    table[idx] = curr->next;
                } else {
                    prev->next = curr->next;
                }
                delete curr;
                count--;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    double loadFactor() const {
        return static_cast<double>(count) / capacity;
    }

    int size() const {
        return count;
    }

    int getCapacity() const {
        return capacity;
    }

    void clear() {
        for (int i = 0; i < capacity; ++i) {
            HashEntry* curr = table[i];
            while (curr != nullptr) {
                HashEntry* temp = curr;
                curr = curr->next;
                delete temp;
            }
            table[i] = nullptr;
        }
        count = 0;
    }
};

#endif // HASH_TABLE_H
