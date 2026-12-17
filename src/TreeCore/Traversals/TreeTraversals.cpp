#include "TreeCore/Traversals/TreeTraversals.hpp"

#include <string>

namespace arboris {

namespace {

void recordVisit(const BinaryNode* node,
                 const char* label,
                 DynamicArray<int>& sequence,
                 DynamicArray<AnimationStep>& trace) {
    sequence.pushBack(node->key);

    AnimationStep step;
    step.kind = StepKind::VisitNode;
    step.primaryKey = node->key;
    step.visitedSequence = sequence;
    step.message = std::string(label) + ": visitando nodo " + std::to_string(node->key) +
                   " (FE=" + std::to_string(balanceFactor(node)) + ").";
    trace.pushBack(step);
}

void preOrderRecursive(const BinaryNode* node,
                       DynamicArray<int>& sequence,
                       DynamicArray<AnimationStep>& trace) {
    if (node == nullptr) {
        return;
    }
    recordVisit(node, "Pre-orden", sequence, trace);
    preOrderRecursive(node->left, sequence, trace);
    preOrderRecursive(node->right, sequence, trace);
}

void inOrderRecursive(const BinaryNode* node,
                      DynamicArray<int>& sequence,
                      DynamicArray<AnimationStep>& trace) {
    if (node == nullptr) {
        return;
    }
    inOrderRecursive(node->left, sequence, trace);
    recordVisit(node, "In-orden", sequence, trace);
    inOrderRecursive(node->right, sequence, trace);
}

void postOrderRecursive(const BinaryNode* node,
                        DynamicArray<int>& sequence,
                        DynamicArray<AnimationStep>& trace) {
    if (node == nullptr) {
        return;
    }
    postOrderRecursive(node->left, sequence, trace);
    postOrderRecursive(node->right, sequence, trace);
    recordVisit(node, "Post-orden", sequence, trace);
}

} // namespace

OperationResult<DynamicArray<int>> traversePreOrder(const BinaryNode* root) {
    OperationResult<DynamicArray<int>> result;
    if (root == nullptr) {
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación.";
        return result;
    }

    preOrderRecursive(root, result.value, result.trace);
    result.ok = true;
    return result;
}

OperationResult<DynamicArray<int>> traverseInOrder(const BinaryNode* root) {
    OperationResult<DynamicArray<int>> result;
    if (root == nullptr) {
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación.";
        return result;
    }

    inOrderRecursive(root, result.value, result.trace);
    result.ok = true;
    return result;
}

OperationResult<DynamicArray<int>> traversePostOrder(const BinaryNode* root) {
    OperationResult<DynamicArray<int>> result;
    if (root == nullptr) {
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación.";
        return result;
    }

    postOrderRecursive(root, result.value, result.trace);
    result.ok = true;
    return result;
}

} // namespace arboris
