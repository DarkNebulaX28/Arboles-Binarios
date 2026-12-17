#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"

#include <utility>

namespace arboris {

BinarySearchTree::~BinarySearchTree() noexcept {
    destroySubtree(root_);
}

BinarySearchTree::BinarySearchTree(const BinarySearchTree& other) {
    root_ = cloneSubtree(other.root_);
}

BinarySearchTree& BinarySearchTree::operator=(const BinarySearchTree& other) {
    if (this != &other) {
        BinarySearchTree temp(other);
        std::swap(root_, temp.root_);
    }
    return *this;
}

BinarySearchTree::BinarySearchTree(BinarySearchTree&& other) noexcept
    : root_(other.root_) {
    other.root_ = nullptr;
}

BinarySearchTree& BinarySearchTree::operator=(BinarySearchTree&& other) noexcept {
    if (this != &other) {
        destroySubtree(root_);
        root_ = other.root_;
        other.root_ = nullptr;
    }
    return *this;
}

bool BinarySearchTree::insert(int key) {
    bool inserted = false;
    root_ = insertNode(root_, key, inserted);
    return inserted;
}

BinaryNode* BinarySearchTree::insertNode(BinaryNode* node, int key, bool& inserted) {
    if (node == nullptr) {
        inserted = true;
        return new BinaryNode(key);
    }
    if (key < node->key) {
        node->left = insertNode(node->left, key, inserted);
    } else if (key > node->key) {
        node->right = insertNode(node->right, key, inserted);
    } else {
        inserted = false;
        return node;
    }
    updateHeight(node);
    return node;
}

bool BinarySearchTree::contains(int key, int* comparisons) const {
    int count = 0;
    const BinaryNode* current = root_;
    while (current != nullptr) {
        ++count;
        if (key == current->key) {
            if (comparisons != nullptr) {
                *comparisons = count;
            }
            return true;
        }
        current = (key < current->key) ? current->left : current->right;
    }
    if (comparisons != nullptr) {
        *comparisons = count;
    }
    return false;
}

bool BinarySearchTree::remove(int key) {
    bool removed = false;
    root_ = removeNode(root_, key, removed);
    return removed;
}

BinaryNode* BinarySearchTree::findMin(BinaryNode* node) noexcept {
    while (node != nullptr && node->left != nullptr) {
        node = node->left;
    }
    return node;
}

BinaryNode* BinarySearchTree::removeNode(BinaryNode* node, int key, bool& removed) {
    if (node == nullptr) {
        removed = false;
        return nullptr;
    }

    if (key < node->key) {
        node->left = removeNode(node->left, key, removed);
        updateHeight(node);
        return node;
    }

    if (key > node->key) {
        node->right = removeNode(node->right, key, removed);
        updateHeight(node);
        return node;
    }

    removed = true;

    if (node->left == nullptr) {
        BinaryNode* rightChild = node->right;
        delete node;
        return rightChild;
    }
    if (node->right == nullptr) {
        BinaryNode* leftChild = node->left;
        delete node;
        return leftChild;
    }

    BinaryNode* successor = findMin(node->right);
    node->key = successor->key;
    bool dummy = false;
    node->right = removeNode(node->right, successor->key, dummy);
    updateHeight(node);
    return node;
}

void BinarySearchTree::clear() noexcept {
    destroySubtree(root_);
}

std::size_t BinarySearchTree::size() const noexcept {
    return countSubtreeNodes(root_);
}

int BinarySearchTree::height() const noexcept {
    return nodeHeight(root_);
}

} // namespace arboris
