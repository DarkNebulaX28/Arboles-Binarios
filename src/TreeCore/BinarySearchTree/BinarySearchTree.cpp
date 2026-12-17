#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"

#include "TreeCore/Balancing/AvlBalancer.hpp"
#include "TreeCore/Structures/LinkedQueue.hpp"

#include <string>
#include <utility>

namespace arboris {

namespace {

void countLeavesAndInternal(const BinaryNode* node,
                            std::size_t& outLeaves,
                            std::size_t& outInternals) noexcept {
    if (node == nullptr) {
        return;
    }
    if (node->left == nullptr && node->right == nullptr) {
        ++outLeaves;
        return;
    }
    ++outInternals;
    countLeavesAndInternal(node->left, outLeaves, outInternals);
    countLeavesAndInternal(node->right, outLeaves, outInternals);
}

bool isFullSubtree(const BinaryNode* node) noexcept {
    if (node == nullptr) {
        return true;
    }
    if (node->left == nullptr && node->right == nullptr) {
        return true;
    }
    if (node->left != nullptr && node->right != nullptr) {
        return isFullSubtree(node->left) && isFullSubtree(node->right);
    }
    return false;
}

bool isCompleteSubtree(const BinaryNode* root) noexcept {
    if (root == nullptr) {
        return true;
    }
    LinkedQueue<const BinaryNode*> queue;
    queue.enqueue(root);
    bool seenNull = false;

    while (!queue.isEmpty()) {
        const BinaryNode* current = queue.dequeue();
        if (current->left != nullptr) {
            if (seenNull) {
                return false;
            }
            queue.enqueue(current->left);
        } else {
            seenNull = true;
        }

        if (current->right != nullptr) {
            if (seenNull) {
                return false;
            }
            queue.enqueue(current->right);
        } else {
            seenNull = true;
        }
    }
    return true;
}

int computeMinTheoreticalHeight(std::size_t nodeCount) noexcept {
    if (nodeCount == 0U) {
        return 0;
    }
    int height = 0;
    std::size_t capacity = 0;
    std::size_t levelNodes = 1;
    while (capacity < nodeCount) {
        capacity += levelNodes;
        levelNodes *= 2U;
        ++height;
    }
    return height;
}

TreeMetrics computeSubtreeMetrics(const BinaryNode* subtreeRoot) noexcept {
    TreeMetrics result;
    if (subtreeRoot == nullptr) {
        return result;
    }

    result.nodeCount = countSubtreeNodes(subtreeRoot);
    countLeavesAndInternal(subtreeRoot, result.leafCount, result.internalNodeCount);
    result.height = nodeHeight(subtreeRoot);
    result.minTheoreticalHeight = computeMinTheoreticalHeight(result.nodeCount);
    result.isBalanced = isSubtreeBalanced(subtreeRoot);
    result.isFull = isFullSubtree(subtreeRoot);
    result.isComplete = isCompleteSubtree(subtreeRoot);
    result.isDegenerate =
        (result.nodeCount >= 3U) && (result.height == static_cast<int>(result.nodeCount));
    result.hasKeys = true;

    const BinaryNode* minNode = subtreeRoot;
    while (minNode->left != nullptr) {
        minNode = minNode->left;
    }
    const BinaryNode* maxNode = subtreeRoot;
    while (maxNode->right != nullptr) {
        maxNode = maxNode->right;
    }
    result.minKey = minNode->key;
    result.maxKey = maxNode->key;
    return result;
}

void collectPreOrderSubtree(const BinaryNode* node, DynamicArray<int>& outKeys) {
    if (node == nullptr) {
        return;
    }
    outKeys.pushBack(node->key);
    collectPreOrderSubtree(node->left, outKeys);
    collectPreOrderSubtree(node->right, outKeys);
}

const BinaryNode* findNodePtr(const BinaryNode* root, int key) noexcept {
    const BinaryNode* current = root;
    while (current != nullptr) {
        if (key == current->key) {
            return current;
        }
        current = (key < current->key) ? current->left : current->right;
    }
    return nullptr;
}

} // namespace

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
    return computeSubtreeMetrics(root_);
}

bool BinarySearchTree::getSubtreeMetrics(int key, TreeMetrics& outMetrics) const noexcept {
    const BinaryNode* target = findNodePtr(root_, key);
    if (target == nullptr) {
        return false;
    }
    outMetrics = computeSubtreeMetrics(target);
    return true;
}

DynamicArray<int> BinarySearchTree::collectSubtreeKeys(int key) const {
    DynamicArray<int> keys;
    const BinaryNode* target = findNodePtr(root_, key);
    if (target != nullptr) {
        collectPreOrderSubtree(target, keys);
    }
    return keys;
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

    AnimationStep notFoundStep;
    notFoundStep.kind = StepKind::NotFound;
    notFoundStep.primaryKey =
        result.value.visitedOrder.isEmpty() ? 0 : result.value.visitedOrder.back();
    notFoundStep.secondaryKey = key;
    notFoundStep.visitedSequence = result.value.visitedOrder;
    notFoundStep.message =
        "No encontrado: el valor " + std::to_string(key) + " no existe en el árbol.";
    result.trace.pushBack(notFoundStep);
    return result;
}

OperationResult<PathOutcome> BinarySearchTree::findPathFromRoot(int key) const {
    OperationResult<PathOutcome> result;
    if (root_ == nullptr) {
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo para calcular la ruta.";
        return result;
    }

    result.ok = true;
    const BinaryNode* current = root_;
    while (current != nullptr) {
        result.value.pathKeys.pushBack(current->key);

        AnimationStep step;
        step.kind = StepKind::VisitNode;
        step.primaryKey = current->key;
        step.secondaryKey = key;
        step.visitedSequence = result.value.pathKeys;
        step.message = "Ruta desde la raíz: pasando por nodo " + std::to_string(current->key) + ".";
        result.trace.pushBack(step);

        if (key == current->key) {
            result.value.found = true;
            result.value.lcaKey = root_->key;
            result.value.distance =
                result.value.pathKeys.isEmpty() ? 0U : (result.value.pathKeys.size() - 1U);

            AnimationStep foundStep;
            foundStep.kind = StepKind::HighlightFound;
            foundStep.primaryKey = current->key;
            foundStep.visitedSequence = result.value.pathKeys;
            foundStep.message = "Ruta completada hasta " + std::to_string(key) +
                                " (distancia: " + std::to_string(result.value.distance) +
                                " aristas).";
            result.trace.pushBack(foundStep);
            return result;
        }
        current = (key < current->key) ? current->left : current->right;
    }

    result.value.found = false;
    result.errorMessage = "No encontrado: el valor " + std::to_string(key) + " no existe en el árbol.";
    AnimationStep notFoundStep;
    notFoundStep.kind = StepKind::NotFound;
    notFoundStep.primaryKey =
        result.value.pathKeys.isEmpty() ? 0 : result.value.pathKeys.back();
    notFoundStep.secondaryKey = key;
    notFoundStep.visitedSequence = result.value.pathKeys;
    notFoundStep.message = result.errorMessage;
    result.trace.pushBack(notFoundStep);
    return result;
}

OperationResult<PathOutcome> BinarySearchTree::findLowestCommonAncestorPath(int keyA,
                                                                            int keyB) const {
    OperationResult<PathOutcome> result;
    if (root_ == nullptr) {
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo para calcular el LCA.";
        return result;
    }
    if (!contains(keyA)) {
        result.errorMessage = "No se encontró el nodo origen (" + std::to_string(keyA) +
                              ") en el árbol.";
        return result;
    }
    if (!contains(keyB)) {
        result.errorMessage = "No se encontró el nodo destino (" + std::to_string(keyB) +
                              ") en el árbol.";
        return result;
    }

    const BinaryNode* lca = root_;
    while (lca != nullptr) {
        if (keyA < lca->key && keyB < lca->key) {
            lca = lca->left;
        } else if (keyA > lca->key && keyB > lca->key) {
            lca = lca->right;
        } else {
            break;
        }
    }

    DynamicArray<int> pathUpFromA;
    const BinaryNode* cur = lca;
    DynamicArray<int> lcaToA;
    while (cur != nullptr) {
        lcaToA.pushBack(cur->key);
        if (cur->key == keyA) {
            break;
        }
        cur = (keyA < cur->key) ? cur->left : cur->right;
    }
    for (std::size_t i = lcaToA.size(); i > 0U; --i) {
        pathUpFromA.pushBack(lcaToA[i - 1U]);
    }

    DynamicArray<int> lcaToB;
    cur = lca;
    while (cur != nullptr) {
        lcaToB.pushBack(cur->key);
        if (cur->key == keyB) {
            break;
        }
        cur = (keyB < cur->key) ? cur->left : cur->right;
    }

    result.ok = true;
    result.value.found = true;
    result.value.lcaKey = lca->key;
    for (std::size_t i = 0; i < pathUpFromA.size(); ++i) {
        result.value.pathKeys.pushBack(pathUpFromA[i]);
    }
    for (std::size_t i = 1; i < lcaToB.size(); ++i) {
        result.value.pathKeys.pushBack(lcaToB[i]);
    }
    result.value.distance =
        result.value.pathKeys.isEmpty() ? 0U : (result.value.pathKeys.size() - 1U);

    DynamicArray<int> progressive;
    for (std::size_t i = 0; i < result.value.pathKeys.size(); ++i) {
        const int nodeKey = result.value.pathKeys[i];
        progressive.pushBack(nodeKey);

        AnimationStep step;
        step.kind = (nodeKey == lca->key) ? StepKind::HighlightFound : StepKind::VisitNode;
        step.primaryKey = nodeKey;
        step.secondaryKey = lca->key;
        step.visitedSequence = progressive;
        step.message = (nodeKey == lca->key)
                           ? ("LCA encontrado: nodo " + std::to_string(lca->key) +
                              " (distancia total: " + std::to_string(result.value.distance) + ").")
                           : ("Recorriendo camino hacia LCA: nodo " + std::to_string(nodeKey) + ".");
        result.trace.pushBack(step);
    }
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
