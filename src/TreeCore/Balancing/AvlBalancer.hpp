#ifndef ARBORIS_AVL_BALANCER_HPP
#define ARBORIS_AVL_BALANCER_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Nodes/BinaryNode.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

namespace arboris {

/// Rotacion simple a la derecha sobre pivot (caso LL). Retorna la nueva raiz del subarbol.
BinaryNode* rotateRight(BinaryNode* pivot) noexcept;

/// Rotacion simple a la izquierda sobre pivot (caso RR). Retorna la nueva raiz del subarbol.
BinaryNode* rotateLeft(BinaryNode* pivot) noexcept;

/// Evalua el Factor de Equilibrio de node y aplica rotacion LL, RR, LR o RL si |FE| > 1.
BinaryNode* rebalanceNode(BinaryNode* node, DynamicArray<AnimationStep>& trace);

/// Construye un arbol binario perfectamente equilibrado en O(n) a partir de claves ordenadas.
BinaryNode* buildBalancedFromSorted(const DynamicArray<int>& sortedKeys, int start, int end);

} // namespace arboris

#endif // ARBORIS_AVL_BALANCER_HPP
