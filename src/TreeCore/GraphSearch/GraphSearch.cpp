#include "TreeCore/GraphSearch/GraphSearch.hpp"

#include "TreeCore/Structures/LinkedQueue.hpp"
#include "TreeCore/Structures/LinkedStack.hpp"

#include <string>

namespace arboris {

namespace {

DynamicArray<int> extractQueueKeys(const LinkedQueue<const BinaryNode*>& queue) {
    DynamicArray<const BinaryNode*> nodes = queue.toArray();
    DynamicArray<int> keys(nodes.size());
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        keys.pushBack(nodes[i]->key);
    }
    return keys;
}

DynamicArray<int> extractStackKeys(const LinkedStack<const BinaryNode*>& stack) {
    DynamicArray<const BinaryNode*> nodes = stack.toArray();
    DynamicArray<int> keys(nodes.size());
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        keys.pushBack(nodes[i]->key);
    }
    return keys;
}

} // namespace

OperationResult<SearchOutcome> breadthFirstSearch(const BinaryNode* root,
                                                  bool hasTarget,
                                                  int targetKey) {
    OperationResult<SearchOutcome> result;
    if (root == nullptr) {
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación.";
        return result;
    }

    result.ok = true;
    LinkedQueue<const BinaryNode*> queue;
    queue.enqueue(root);

    AnimationStep initStep;
    initStep.kind = StepKind::EnqueueBFS;
    initStep.primaryKey = root->key;
    initStep.frontier = extractQueueKeys(queue);
    initStep.message = "BFS: raíz " + std::to_string(root->key) + " encolada en la cola FIFO.";
    result.trace.pushBack(initStep);

    while (!queue.isEmpty()) {
        const BinaryNode* current = queue.dequeue();
        ++result.value.comparisons;
        result.value.visitedOrder.pushBack(current->key);

        if (current->left != nullptr) {
            queue.enqueue(current->left);
        }
        if (current->right != nullptr) {
            queue.enqueue(current->right);
        }

        AnimationStep visitStep;
        visitStep.kind = StepKind::VisitNode;
        visitStep.primaryKey = current->key;
        visitStep.visitedSequence = result.value.visitedOrder;
        visitStep.frontier = extractQueueKeys(queue);
        visitStep.message = "BFS: visitando nodo " + std::to_string(current->key) + ".";
        result.trace.pushBack(visitStep);

        if (hasTarget && current->key == targetKey) {
            result.value.found = true;
            AnimationStep foundStep;
            foundStep.kind = StepKind::HighlightFound;
            foundStep.primaryKey = current->key;
            foundStep.visitedSequence = result.value.visitedOrder;
            foundStep.frontier = visitStep.frontier;
            foundStep.message = "BFS: valor " + std::to_string(targetKey) + " encontrado en " +
                                std::to_string(result.value.comparisons) + " pasos.";
            result.trace.pushBack(foundStep);
            return result;
        }
    }

    if (hasTarget) {
        result.value.found = false;
        result.errorMessage = "El valor " + std::to_string(targetKey) + " no se encuentra en el árbol";
        AnimationStep notFoundStep;
        notFoundStep.kind = StepKind::NotFound;
        notFoundStep.primaryKey =
            result.value.visitedOrder.isEmpty() ? 0 : result.value.visitedOrder.back();
        notFoundStep.secondaryKey = targetKey;
        notFoundStep.visitedSequence = result.value.visitedOrder;
        notFoundStep.message =
            "BFS: no se encontró el valor " + std::to_string(targetKey) + " en el árbol.";
        result.trace.pushBack(notFoundStep);
    }
    return result;
}

OperationResult<SearchOutcome> depthFirstSearch(const BinaryNode* root,
                                                bool hasTarget,
                                                int targetKey) {
    OperationResult<SearchOutcome> result;
    if (root == nullptr) {
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación.";
        return result;
    }

    result.ok = true;
    LinkedStack<const BinaryNode*> stack;
    stack.push(root);

    AnimationStep initStep;
    initStep.kind = StepKind::PushDFS;
    initStep.primaryKey = root->key;
    initStep.frontier = extractStackKeys(stack);
    initStep.message = "DFS: raíz " + std::to_string(root->key) + " apilada en la pila LIFO.";
    result.trace.pushBack(initStep);

    while (!stack.isEmpty()) {
        const BinaryNode* current = stack.pop();
        ++result.value.comparisons;
        result.value.visitedOrder.pushBack(current->key);

        if (current->right != nullptr) {
            stack.push(current->right);
        }
        if (current->left != nullptr) {
            stack.push(current->left);
        }

        AnimationStep visitStep;
        visitStep.kind = StepKind::VisitNode;
        visitStep.primaryKey = current->key;
        visitStep.visitedSequence = result.value.visitedOrder;
        visitStep.frontier = extractStackKeys(stack);
        visitStep.message = "DFS: visitando nodo " + std::to_string(current->key) + ".";
        result.trace.pushBack(visitStep);

        if (hasTarget && current->key == targetKey) {
            result.value.found = true;
            AnimationStep foundStep;
            foundStep.kind = StepKind::HighlightFound;
            foundStep.primaryKey = current->key;
            foundStep.visitedSequence = result.value.visitedOrder;
            foundStep.frontier = visitStep.frontier;
            foundStep.message = "DFS: valor " + std::to_string(targetKey) + " encontrado en " +
                                std::to_string(result.value.comparisons) + " pasos.";
            result.trace.pushBack(foundStep);
            return result;
        }
    }

    if (hasTarget) {
        result.value.found = false;
        result.errorMessage = "El valor " + std::to_string(targetKey) + " no se encuentra en el árbol";
        AnimationStep notFoundStep;
        notFoundStep.kind = StepKind::NotFound;
        notFoundStep.primaryKey =
            result.value.visitedOrder.isEmpty() ? 0 : result.value.visitedOrder.back();
        notFoundStep.secondaryKey = targetKey;
        notFoundStep.visitedSequence = result.value.visitedOrder;
        notFoundStep.message =
            "DFS: no se encontró el valor " + std::to_string(targetKey) + " en el árbol.";
        result.trace.pushBack(notFoundStep);
    }
    return result;
}

} // namespace arboris
