#include "TreeCore/Balancing/AvlBalancer.hpp"

#include <string>

namespace arboris {

BinaryNode* rotateRight(BinaryNode* pivot) noexcept {
    if (pivot == nullptr || pivot->left == nullptr) {
        return pivot;
    }

    BinaryNode* newRoot = pivot->left;
    BinaryNode* movedSubtree = newRoot->right;

    newRoot->right = pivot;
    pivot->left = movedSubtree;

    updateHeight(pivot);
    updateHeight(newRoot);
    return newRoot;
}

BinaryNode* rotateLeft(BinaryNode* pivot) noexcept {
    if (pivot == nullptr || pivot->right == nullptr) {
        return pivot;
    }

    BinaryNode* newRoot = pivot->right;
    BinaryNode* movedSubtree = newRoot->left;

    newRoot->left = pivot;
    pivot->right = movedSubtree;

    updateHeight(pivot);
    updateHeight(newRoot);
    return newRoot;
}

BinaryNode* rebalanceNode(BinaryNode* node, DynamicArray<AnimationStep>& trace) {
    if (node == nullptr) {
        return nullptr;
    }

    updateHeight(node);
    const int fe = balanceFactor(node);

    if (fe > 1) {
        const int pivotKey = node->key;
        if (balanceFactor(node->left) >= 0) {
            BinaryNode* rotated = rotateRight(node);
            AnimationStep step;
            step.kind = StepKind::RotateLL;
            step.primaryKey = pivotKey;
            step.secondaryKey = rotated->key;
            step.message = "Rotación simple derecha (LL) en nodo " + std::to_string(pivotKey) +
                           "; nueva raíz del subárbol: " + std::to_string(rotated->key) + ".";
            trace.pushBack(step);
            return rotated;
        }

        node->left = rotateLeft(node->left);
        BinaryNode* rotated = rotateRight(node);
        AnimationStep step;
        step.kind = StepKind::RotateLR;
        step.primaryKey = pivotKey;
        step.secondaryKey = rotated->key;
        step.message = "Rotación doble izquierda-derecha (LR) en nodo " +
                       std::to_string(pivotKey) + "; nueva raíz del subárbol: " +
                       std::to_string(rotated->key) + ".";
        trace.pushBack(step);
        return rotated;
    }

    if (fe < -1) {
        const int pivotKey = node->key;
        if (balanceFactor(node->right) <= 0) {
            BinaryNode* rotated = rotateLeft(node);
            AnimationStep step;
            step.kind = StepKind::RotateRR;
            step.primaryKey = pivotKey;
            step.secondaryKey = rotated->key;
            step.message = "Rotación simple izquierda (RR) en nodo " + std::to_string(pivotKey) +
                           "; nueva raíz del subárbol: " + std::to_string(rotated->key) + ".";
            trace.pushBack(step);
            return rotated;
        }

        node->right = rotateRight(node->right);
        BinaryNode* rotated = rotateLeft(node);
        AnimationStep step;
        step.kind = StepKind::RotateRL;
        step.primaryKey = pivotKey;
        step.secondaryKey = rotated->key;
        step.message = "Rotación doble derecha-izquierda (RL) en nodo " +
                       std::to_string(pivotKey) + "; nueva raíz del subárbol: " +
                       std::to_string(rotated->key) + ".";
        trace.pushBack(step);
        return rotated;
    }

    return node;
}

BinaryNode* buildBalancedFromSorted(const DynamicArray<int>& sortedKeys, int start, int end) {
    if (start > end) {
        return nullptr;
    }

    const int mid = start + (end - start) / 2;
    BinaryNode* node = new BinaryNode(sortedKeys[static_cast<std::size_t>(mid)]);
    node->left = buildBalancedFromSorted(sortedKeys, start, mid - 1);
    node->right = buildBalancedFromSorted(sortedKeys, mid + 1, end);
    updateHeight(node);
    return node;
}

} // namespace arboris
