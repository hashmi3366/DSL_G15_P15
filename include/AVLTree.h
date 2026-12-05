#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <iostream>

template <typename T>
struct AVLNode {
    long long key;
    T* data;
    AVLNode<T>* left;
    AVLNode<T>* right;
    int height;

    AVLNode(long long k, T* d)
        : key(k), data(d), left(nullptr), right(nullptr), height(1) {}
};

/**
 * @brief Self-balancing AVL Tree implementation from scratch.
 * @details Stores objects indexed by a long long key (e.g. Account Number).
 *          Guarantees O(log n) search, insertion, and deletion using LL, RR, LR, RL rotations.
 *          Owns the T* data objects and frees them in destructor.
 * @note Complies with CS 216L constraints: No STL containers used.
 */
template <typename T>
class AVLTree {
private:
    AVLNode<T>* root;
    int nodeCount;
    bool ownsData;

    int height(AVLNode<T>* n) const {
        return (n == nullptr) ? 0 : n->height;
    }

    int maxVal(int a, int b) const {
        return (a > b) ? a : b;
    }

    int getBalance(AVLNode<T>* n) const {
        return (n == nullptr) ? 0 : height(n->left) - height(n->right);
    }

    AVLNode<T>* rotateRight(AVLNode<T>* y) {
        AVLNode<T>* x = y->left;
        AVLNode<T>* T2 = x->right;

        x->right = y;
        y->left = T2;

        y->height = 1 + maxVal(height(y->left), height(y->right));
        x->height = 1 + maxVal(height(x->left), height(x->right));

        return x;
    }

    AVLNode<T>* rotateLeft(AVLNode<T>* x) {
        AVLNode<T>* y = x->right;
        AVLNode<T>* T2 = y->left;

        y->left = x;
        x->right = T2;

        x->height = 1 + maxVal(height(x->left), height(x->right));
        y->height = 1 + maxVal(height(y->left), height(y->right));

        return y;
    }

    AVLNode<T>* insertInternal(AVLNode<T>* node, long long key, T* item, bool& success) {
        if (node == nullptr) {
            success = true;
            nodeCount++;
            return new AVLNode<T>(key, item);
        }

        if (key < node->key) {
            node->left = insertInternal(node->left, key, item, success);
        } else if (key > node->key) {
            node->right = insertInternal(node->right, key, item, success);
        } else {
            // Duplicate key rejected
            success = false;
            return node;
        }

        node->height = 1 + maxVal(height(node->left), height(node->right));
        int balance = getBalance(node);

        // Left Left Case
        if (balance > 1 && key < node->left->key) {
            return rotateRight(node);
        }

        // Right Right Case
        if (balance < -1 && key > node->right->key) {
            return rotateLeft(node);
        }

        // Left Right Case
        if (balance > 1 && key > node->left->key) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }

        // Right Left Case
        if (balance < -1 && key < node->right->key) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    AVLNode<T>* minValueNode(AVLNode<T>* node) {
        AVLNode<T>* current = node;
        while (current->left != nullptr) {
            current = current->left;
        }
        return current;
    }

    AVLNode<T>* removeInternal(AVLNode<T>* node, long long key, bool& success) {
        if (node == nullptr) {
            success = false;
            return nullptr;
        }

        if (key < node->key) {
            node->left = removeInternal(node->left, key, success);
        } else if (key > node->key) {
            node->right = removeInternal(node->right, key, success);
        } else {
            // Node found
            success = true;
            nodeCount--;

            if (node->left == nullptr || node->right == nullptr) {
                AVLNode<T>* temp = node->left ? node->left : node->right;
                if (temp == nullptr) {
                    // No child case
                    if (ownsData && node->data != nullptr) {
                        delete node->data;
                    }
                    delete node;
                    node = nullptr;
                } else {
                    // One child case
                    if (ownsData && node->data != nullptr) {
                        delete node->data;
                    }
                    *node = *temp;
                    delete temp;
                }
            } else {
                // Two children case: get inorder successor
                AVLNode<T>* temp = minValueNode(node->right);
                if (ownsData && node->data != nullptr) {
                    delete node->data;
                }
                node->key = temp->key;
                node->data = temp->data;
                temp->data = nullptr; // prevent double deletion
                node->right = removeInternal(node->right, temp->key, success);
                nodeCount++; // compensation because recursive call reduced count
            }
        }

        if (node == nullptr) {
            return nullptr;
        }

        node->height = 1 + maxVal(height(node->left), height(node->right));
        int balance = getBalance(node);

        // Left Left Case
        if (balance > 1 && getBalance(node->left) >= 0) {
            return rotateRight(node);
        }

        // Left Right Case
        if (balance > 1 && getBalance(node->left) < 0) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }

        // Right Right Case
        if (balance < -1 && getBalance(node->right) <= 0) {
            return rotateLeft(node);
        }

        // Right Left Case
        if (balance < -1 && getBalance(node->right) > 0) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    void destroy(AVLNode<T>* node) {
        if (node != nullptr) {
            destroy(node->left);
            destroy(node->right);
            if (ownsData && node->data != nullptr) {
                delete node->data;
            }
            delete node;
        }
    }

    void inorderInternal(AVLNode<T>* node, void (*visit)(T*)) const {
        if (node != nullptr) {
            inorderInternal(node->left, visit);
            visit(node->data);
            inorderInternal(node->right, visit);
        }
    }

    // Returns the real height of the subtree, or -1 if any AVL rule is broken below 'node'
    // (BST order, |balance| <= 1, or a wrong stored height). Used by the test suite.
    int checkInternal(AVLNode<T>* node, long long low, long long high, bool hasLow, bool hasHigh) const {
        if (node == nullptr) return 0;
        if ((hasLow && node->key <= low) || (hasHigh && node->key >= high)) return -1;
        int lh = checkInternal(node->left, low, node->key, hasLow, true);
        int rh = checkInternal(node->right, node->key, high, true, hasHigh);
        if (lh < 0 || rh < 0) return -1;
        if (lh - rh > 1 || rh - lh > 1) return -1;
        int h = 1 + maxVal(lh, rh);
        if (h != node->height) return -1;
        return h;
    }

    void inorderCollectInternal(AVLNode<T>* node, T** arr, int& index) const {
        if (node != nullptr) {
            inorderCollectInternal(node->left, arr, index);
            arr[index++] = node->data;
            inorderCollectInternal(node->right, arr, index);
        }
    }

public:
    explicit AVLTree(bool ownData = true) : root(nullptr), nodeCount(0), ownsData(ownData) {}

    ~AVLTree() {
        destroy(root);
        root = nullptr;
        nodeCount = 0;
    }

    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    bool insert(long long key, T* item) {
        bool success = false;
        root = insertInternal(root, key, item, success);
        return success;
    }

    bool remove(long long key) {
        bool success = false;
        root = removeInternal(root, key, success);
        return success;
    }

    T* find(long long key) const {
        AVLNode<T>* curr = root;
        while (curr != nullptr) {
            if (key == curr->key) {
                return curr->data;
            } else if (key < curr->key) {
                curr = curr->left;
            } else {
                curr = curr->right;
            }
        }
        return nullptr;
    }

    bool contains(long long key) const {
        return find(key) != nullptr;
    }

    int size() const {
        return nodeCount;
    }

    int getHeight() const {
        return height(root);
    }

    bool isEmpty() const {
        return root == nullptr;
    }

    // True if the whole tree obeys BST order and the AVL balance rule
    bool isValidAVL() const {
        return checkInternal(root, 0, 0, false, false) >= 0;
    }

    // Gives the key stored at the root (false if the tree is empty)
    bool getRootKey(long long& out) const {
        if (root == nullptr) return false;
        out = root->key;
        return true;
    }

    void inorder(void (*visit)(T*)) const {
        inorderInternal(root, visit);
    }

    void collectInorder(T** arr, int& count) const {
        count = 0;
        inorderCollectInternal(root, arr, count);
    }

    void clear() {
        destroy(root);
        root = nullptr;
        nodeCount = 0;
    }
};

#endif // AVL_TREE_H
