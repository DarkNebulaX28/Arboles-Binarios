#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"

#include "TreeCore/Balancing/AvlBalancer.hpp"

#include <string>
#include <utility>

namespace arboris {

BinarySearchTree::BinarySearchTree(TreeMode mode) noexcept : mode_(mode) {}

BinarySearchTree::~BinarySearchTree() {
    clear();
}

BinarySearchTree::BinarySearchTree(const BinarySearchTree& other)
    : root_(cloneSubtree(other.root_)),
      mode_(other.mode_) {}

BinarySearchTree& BinarySearchTree::operator=(const BinarySearchTree& other) {
    if (this == &other) {
        return *this;
    }
    BinarySearchTree copy(other);
    swap(copy);
    return *this;
}

BinarySearchTree::BinarySearchTree(BinarySearchTree&& other) noexcept
    : root_(other.root_),
      mode_(other.mode_) {
    other.root_ = nullptr;
}

BinarySearchTree& BinarySearchTree::operator=(BinarySearchTree&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    clear();
    root_ = other.root_;
    mode_ = other.mode_;
    other.root_ = nullptr;
    return *this;
}

TreeMode BinarySearchTree::mode() const noexcept {
    return mode_;
}

void BinarySearchTree::setMode(TreeMode newMode) noexcept {
    mode_ = newMode;
}

const BinaryNode* BinarySearchTree::root() const noexcept {
    return root_;
}

bool BinarySearchTree::isEmpty() const noexcept {
    return root_ == nullptr;
}

void BinarySearchTree::clear() noexcept {
    destroySubtree(root_);
}

bool BinarySearchTree::contains(int key) const noexcept {
    const BinaryNode* current = root_;
    while (current != nullptr) {
        if (key == current->key) {
            return true;
        }
        current = (key < current->key) ? current->left : current->right;
    }
    return false;
}

bool BinarySearchTree::hasTwoChildren(int key) const noexcept {
    const BinaryNode* current = root_;
    while (current != nullptr) {
        if (key == current->key) {
            return current->left != nullptr && current->right != nullptr;
        }
        current = (key < current->key) ? current->left : current->right;
    }
    return false;
}

bool BinarySearchTree::getTwoChildCandidates(int key,
                                             int& outPredecessor,
                                             int& outSuccessor) const noexcept {
    const BinaryNode* current = root_;
    while (current != nullptr) {
        if (key == current->key) {
            if (current->left == nullptr || current->right == nullptr) {
                return false;
            }
            const BinaryNode* pred = findMaxNode(current->left);
            const BinaryNode* succ = findMinNode(current->right);
            outPredecessor = pred->key;
            outSuccessor = succ->key;
            return true;
        }
        current = (key < current->key) ? current->left : current->right;
    }
    return false;
}

TreeMetrics BinarySearchTree::metrics() const noexcept {
    TreeMetrics result;
    if (root_ == nullptr) {
        return result;
    }

    result.nodeCount = countSubtreeNodes(root_);
    result.height = nodeHeight(root_);
    result.isBalanced = isSubtreeBalanced(root_);
    result.hasKeys = true;

    const BinaryNode* minNode = root_;
    while (minNode->left != nullptr) {
        minNode = minNode->left;
    }
    const BinaryNode* maxNode = root_;
    while (maxNode->right != nullptr) {
        maxNode = maxNode->right;
    }
    result.minKey = minNode->key;
    result.maxKey = maxNode->key;
    return result;
}

bool BinarySearchTree::findNodeInfo(int key, SnapshotNode& outInfo) const noexcept {
    const BinaryNode* parent = nullptr;
    const BinaryNode* current = root_;
    while (current != nullptr) {
        if (key == current->key) {
            outInfo = SnapshotNode{};
            outInfo.key = current->key;
            outInfo.height = current->height;
            outInfo.balanceFactor = balanceFactor(current);
            if (parent != nullptr) {
                outInfo.hasParent = true;
                outInfo.parentKey = parent->key;
            }
            if (current->left != nullptr) {
                outInfo.hasLeft = true;
                outInfo.leftKey = current->left->key;
            }
            if (current->right != nullptr) {
                outInfo.hasRight = true;
                outInfo.rightKey = current->right->key;
            }
            return true;
        }
        parent = current;
        current = (key < current->key) ? current->left : current->right;
    }
    return false;
}

OperationResult<bool> BinarySearchTree::insert(int key) {
    OperationResult<bool> result;
    bool inserted = false;
    int duplicateKey = 0;
    root_ = insertRecursive(root_, key, result.trace, inserted, duplicateKey);

    if (!inserted) {
        result.ok = false;
        result.value = false;
        result.errorMessage = "El valor " + std::to_string(duplicateKey) +
                              " ya existe en el árbol. No se permiten claves duplicadas.";
        return result;
    }

    result.ok = true;
    result.value = true;
    return result;
}

OperationResult<bool> BinarySearchTree::remove(int key, TwoChildDeletionStrategy strategy) {
    OperationResult<bool> result;
    if (root_ == nullptr) {
        result.ok = false;
        result.value = false;
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación.";
        return result;
    }

    bool removed = false;
    root_ = removeRecursive(root_, key, strategy, result.trace, removed);
    if (!removed) {
        result.ok = false;
        result.value = false;
        result.errorMessage = "No se encontró el valor " + std::to_string(key) +
                              " en el árbol; no se realizaron cambios.";
        return result;
    }

    result.ok = true;
    result.value = true;
    return result;
}

OperationResult<SearchOutcome> BinarySearchTree::searchBinary(int key) const {
    OperationResult<SearchOutcome> result;
    if (root_ == nullptr) {
        result.ok = false;
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación.";
        return result;
    }

    result.ok = true;
    const BinaryNode* current = root_;
    while (current != nullptr) {
        ++result.value.comparisons;
        result.value.visitedOrder.pushBack(current->key);

        AnimationStep compareStep;
        compareStep.kind = StepKind::CompareKey;
        compareStep.primaryKey = current->key;
        compareStep.secondaryKey = key;
        compareStep.visitedSequence = result.value.visitedOrder;
        compareStep.message = "Comparando objetivo " + std::to_string(key) + " con nodo " +
                              std::to_string(current->key) + ".";
        result.trace.pushBack(compareStep);

        if (key == current->key) {
            result.value.found = true;
            AnimationStep foundStep;
            foundStep.kind = StepKind::HighlightFound;
            foundStep.primaryKey = current->key;
            foundStep.visitedSequence = result.value.visitedOrder;
            foundStep.message = "Valor " + std::to_string(key) + " encontrado en " +
                                std::to_string(result.value.comparisons) + " comparaciones.";
            result.trace.pushBack(foundStep);
            return result;
        }

        current = (key < current->key) ? current->left : current->right;
    }

    result.value.found = false;
    result.errorMessage = "El valor " + std::to_string(key) + " no se encuentra en el árbol";
    return result;
}

OperationResult<bool> BinarySearchTree::balanceManually() {
    OperationResult<bool> result;
    if (root_ == nullptr) {
        result.ok = true;
        result.value = true;
        AnimationStep step;
        step.kind = StepKind::BalanceTree;
        step.message = "Árbol vacío: no requiere balanceo.";
        result.trace.pushBack(step);
        return result;
    }

    DynamicArray<int> sortedKeys;
    collectInOrderKeys(root_, sortedKeys);

    BinaryNode* balancedRoot = buildBalancedFromSorted(
        sortedKeys, 0, static_cast<int>(sortedKeys.size()) - 1);
    destroySubtree(root_);
    root_ = balancedRoot;

    AnimationStep step;
    step.kind = StepKind::BalanceTree;
    step.primaryKey = (root_ != nullptr) ? root_->key : 0;
    step.visitedSequence = sortedKeys;
    step.message = "Árbol balanceado manualmente en O(n) mediante reconstrucción In-orden.";
    result.trace.pushBack(step);

    result.ok = true;
    result.value = true;
    return result;
}

void BinarySearchTree::swap(BinarySearchTree& other) noexcept {
    std::swap(root_, other.root_);
    std::swap(mode_, other.mode_);
}

BinaryNode* BinarySearchTree::insertRecursive(BinaryNode* node,
                                              int key,
                                              DynamicArray<AnimationStep>& trace,
                                              bool& inserted,
                                              int& duplicateKey) {
    if (node == nullptr) {
        BinaryNode* created = new BinaryNode(key);
        inserted = true;

        AnimationStep step;
        step.kind = StepKind::InsertNode;
        step.primaryKey = key;
        step.message = "Nodo " + std::to_string(key) + " insertado.";
        trace.pushBack(step);
        return created;
    }

    AnimationStep compareStep;
    compareStep.kind = StepKind::CompareKey;
    compareStep.primaryKey = node->key;
    compareStep.secondaryKey = key;
    compareStep.message =
        "Comparando " + std::to_string(key) + " con nodo " + std::to_string(node->key) + ".";
    trace.pushBack(compareStep);

    if (key == node->key) {
        inserted = false;
        duplicateKey = key;

        AnimationStep foundStep;
        foundStep.kind = StepKind::HighlightFound;
        foundStep.primaryKey = node->key;
        foundStep.message = "Clave duplicada detectada en nodo " + std::to_string(key) + ".";
        trace.pushBack(foundStep);
        return node;
    }

    if (key < node->key) {
        node->left = insertRecursive(node->left, key, trace, inserted, duplicateKey);
    } else {
        node->right = insertRecursive(node->right, key, trace, inserted, duplicateKey);
    }

    if (!inserted) {
        return node;
    }

    updateHeight(node);
    if (mode_ == TreeMode::AutoAVL) {
        return rebalanceNode(node, trace);
    }

    if (!isNodeBalanced(node)) {
        AnimationStep imbalanceStep;
        imbalanceStep.kind = StepKind::ReportImbalance;
        imbalanceStep.primaryKey = node->key;
        imbalanceStep.message = "Desequilibrio detectado en nodo " + std::to_string(node->key) +
                                " (FE=" + std::to_string(balanceFactor(node)) + ").";
        trace.pushBack(imbalanceStep);
    }
    return node;
}

BinaryNode* BinarySearchTree::removeRecursive(BinaryNode* node,
                                              int key,
                                              TwoChildDeletionStrategy strategy,
                                              DynamicArray<AnimationStep>& trace,
                                              bool& removed) {
    if (node == nullptr) {
        removed = false;
        return nullptr;
    }

    AnimationStep compareStep;
    compareStep.kind = StepKind::CompareKey;
    compareStep.primaryKey = node->key;
    compareStep.secondaryKey = key;
    compareStep.message = "Buscando " + std::to_string(key) + " en nodo " +
                          std::to_string(node->key) + " para eliminar.";
    trace.pushBack(compareStep);

    if (key < node->key) {
        node->left = removeRecursive(node->left, key, strategy, trace, removed);
    } else if (key > node->key) {
        node->right = removeRecursive(node->right, key, strategy, trace, removed);
    } else {
        removed = true;
        if (node->left == nullptr && node->right == nullptr) {
            AnimationStep markStep;
            markStep.kind = StepKind::MarkForRemoval;
            markStep.primaryKey = node->key;
            markStep.message = "Eliminando nodo hoja " + std::to_string(node->key) + ".";
            trace.pushBack(markStep);
            delete node;
            return nullptr;
        }

        if (node->left == nullptr || node->right == nullptr) {
            BinaryNode* child = (node->left != nullptr) ? node->left : node->right;
            AnimationStep markStep;
            markStep.kind = StepKind::MarkForRemoval;
            markStep.primaryKey = node->key;
            markStep.secondaryKey = child->key;
            markStep.message = "Eliminando nodo " + std::to_string(node->key) +
                               " con un hijo (" + std::to_string(child->key) + ").";
            trace.pushBack(markStep);
            delete node;
            return child;
        }

        if (strategy == TwoChildDeletionStrategy::InOrderPredecessor) {
            const BinaryNode* predecessor = findMaxNode(node->left);
            const int predecessorKey = predecessor->key;
            AnimationStep markStep;
            markStep.kind = StepKind::MarkForRemoval;
            markStep.primaryKey = node->key;
            markStep.secondaryKey = predecessorKey;
            markStep.message = "Reemplazando nodo " + std::to_string(node->key) +
                               " por el mayor de los menores — predecesor in-orden (" +
                               std::to_string(predecessorKey) + ").";
            trace.pushBack(markStep);

            node->key = predecessorKey;
            bool predecessorRemoved = false;
            node->left = removeRecursive(
                node->left, predecessorKey, strategy, trace, predecessorRemoved);
        } else {
            const BinaryNode* successor = findMinNode(node->right);
            const int successorKey = successor->key;
            AnimationStep markStep;
            markStep.kind = StepKind::MarkForRemoval;
            markStep.primaryKey = node->key;
            markStep.secondaryKey = successorKey;
            markStep.message = "Reemplazando nodo " + std::to_string(node->key) +
                               " por el menor de los mayores — sucesor in-orden (" +
                               std::to_string(successorKey) + ").";
            trace.pushBack(markStep);

            node->key = successorKey;
            bool successorRemoved = false;
            node->right = removeRecursive(
                node->right, successorKey, strategy, trace, successorRemoved);
        }
    }

    if (!removed) {
        return node;
    }

    updateHeight(node);
    if (mode_ == TreeMode::AutoAVL) {
        return rebalanceNode(node, trace);
    }

    if (!isNodeBalanced(node)) {
        AnimationStep imbalanceStep;
        imbalanceStep.kind = StepKind::ReportImbalance;
        imbalanceStep.primaryKey = node->key;
        imbalanceStep.message = "Desequilibrio tras eliminación en nodo " +
                                std::to_string(node->key) +
                                " (FE=" + std::to_string(balanceFactor(node)) + ").";
        trace.pushBack(imbalanceStep);
    }
    return node;
}

const BinaryNode* BinarySearchTree::findMinNode(const BinaryNode* node) const noexcept {
    const BinaryNode* current = node;
    while (current != nullptr && current->left != nullptr) {
        current = current->left;
    }
    return current;
}

const BinaryNode* BinarySearchTree::findMaxNode(const BinaryNode* node) const noexcept {
    const BinaryNode* current = node;
    while (current != nullptr && current->right != nullptr) {
        current = current->right;
    }
    return current;
}

void BinarySearchTree::collectInOrderKeys(const BinaryNode* node,
                                          DynamicArray<int>& outKeys) const {
    if (node == nullptr) {
        return;
    }
    collectInOrderKeys(node->left, outKeys);
    outKeys.pushBack(node->key);
    collectInOrderKeys(node->right, outKeys);
}

} // namespace arboris
