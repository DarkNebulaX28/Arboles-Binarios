#ifndef ARBORIS_BINARY_SEARCH_TREE_HPP
#define ARBORIS_BINARY_SEARCH_TREE_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Nodes/BinaryNode.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

namespace arboris {

/// Arbol Binario de Busqueda con soporte dual ABB / AVL y memoria RAII propia (Regla de los 5).
class BinarySearchTree {
public:
    explicit BinarySearchTree(TreeMode mode = TreeMode::AutoAVL) noexcept;
    ~BinarySearchTree();

    BinarySearchTree(const BinarySearchTree& other);
    BinarySearchTree& operator=(const BinarySearchTree& other);
    BinarySearchTree(BinarySearchTree&& other) noexcept;
    BinarySearchTree& operator=(BinarySearchTree&& other) noexcept;

    TreeMode mode() const noexcept;
    void setMode(TreeMode newMode) noexcept;

    const BinaryNode* root() const noexcept;
    bool isEmpty() const noexcept;
    void clear() noexcept;

    bool contains(int key) const noexcept;
    bool hasTwoChildren(int key) const noexcept;
    bool getTwoChildCandidates(int key, int& outPredecessor, int& outSuccessor) const noexcept;
    TreeMetrics metrics() const noexcept;
    bool getSubtreeMetrics(int key, TreeMetrics& outMetrics) const noexcept;
    bool findNodeInfo(int key, SnapshotNode& outInfo) const noexcept;
    DynamicArray<int> collectSubtreeKeys(int key) const;

    OperationResult<bool> insert(int key);
    OperationResult<bool> remove(
        int key,
        TwoChildDeletionStrategy strategy = TwoChildDeletionStrategy::InOrderSuccessor);
    OperationResult<SearchOutcome> searchBinary(int key) const;
    OperationResult<PathOutcome> findPathFromRoot(int key) const;
    OperationResult<PathOutcome> findLowestCommonAncestorPath(int keyA, int keyB) const;
    OperationResult<bool> balanceManually();

    void swap(BinarySearchTree& other) noexcept;

private:
    BinaryNode* insertRecursive(BinaryNode* node,
                                int key,
                                DynamicArray<AnimationStep>& trace,
                                bool& inserted,
                                int& duplicateKey);

    BinaryNode* removeRecursive(BinaryNode* node,
                                int key,
                                TwoChildDeletionStrategy strategy,
                                DynamicArray<AnimationStep>& trace,
                                bool& removed);

    const BinaryNode* findMinNode(const BinaryNode* node) const noexcept;
    const BinaryNode* findMaxNode(const BinaryNode* node) const noexcept;
    void collectInOrderKeys(const BinaryNode* node, DynamicArray<int>& outKeys) const;

    BinaryNode* root_ = nullptr;
    TreeMode mode_ = TreeMode::StandardBST;
};

} // namespace arboris

#endif // ARBORIS_BINARY_SEARCH_TREE_HPP
