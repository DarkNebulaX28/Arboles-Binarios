#ifndef ARBORIS_TREE_TRAVERSALS_HPP
#define ARBORIS_TREE_TRAVERSALS_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Nodes/BinaryNode.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

namespace arboris {

/// Recorrido Pre-orden (Raiz -> Izquierda -> Derecha) con traza de animacion.
OperationResult<DynamicArray<int>> traversePreOrder(const BinaryNode* root);

/// Recorrido In-orden (Izquierda -> Raiz -> Derecha) con traza de animacion.
OperationResult<DynamicArray<int>> traverseInOrder(const BinaryNode* root);

/// Recorrido Post-orden (Izquierda -> Derecha -> Raiz) con traza de animacion.
OperationResult<DynamicArray<int>> traversePostOrder(const BinaryNode* root);

} // namespace arboris

#endif // ARBORIS_TREE_TRAVERSALS_HPP
