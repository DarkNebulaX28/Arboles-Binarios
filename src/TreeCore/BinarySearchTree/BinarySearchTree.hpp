#ifndef ARBORIS_BINARY_SEARCH_TREE_HPP
#define ARBORIS_BINARY_SEARCH_TREE_HPP

#include <cstddef>
#include "TreeCore/Nodes/BinaryNode.hpp"

namespace arboris {

class BinarySearchTree {
public:
    explicit BinarySearchTree(TreeMode mode = TreeMode::AutoAVL) noexcept;
    ~BinarySearchTree();

    BinarySearchTree(const BinarySearchTree& other);
    BinarySearchTree& operator=(const BinarySearchTree& other);

    BinarySearchTree(BinarySearchTree&& other) noexcept;
    BinarySearchTree& operator=(BinarySearchTree&& other) noexcept;

    bool insert(int key);
    bool contains(int key, int* comparisons = nullptr) const;
    bool remove(int key);
    void clear() noexcept;

    const BinaryNode* root() const noexcept { return root_; }
    std::size_t size() const noexcept;
    int height() const noexcept;
    bool empty() const noexcept { return root_ == nullptr; }

private:
    BinaryNode* root_ = nullptr;

    static BinaryNode* insertNode(BinaryNode* node, int key, bool& inserted);
    static BinaryNode* removeNode(BinaryNode* node, int key, bool& removed);
    static BinaryNode* findMin(BinaryNode* node) noexcept;
};

} // namespace arboris

#endif // ARBORIS_BINARY_SEARCH_TREE_HPP