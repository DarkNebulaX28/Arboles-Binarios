#ifndef ARBORIS_GRAPH_SEARCH_HPP
#define ARBORIS_GRAPH_SEARCH_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Nodes/BinaryNode.hpp"

namespace arboris {

/// Busqueda por Anchura (BFS) utilizando la cola FIFO propia LinkedQueue.
OperationResult<SearchOutcome> breadthFirstSearch(const BinaryNode* root,
                                                  bool hasTarget = false,
                                                  int targetKey = 0);

/// Busqueda por Profundidad (DFS) utilizando la pila LIFO propia LinkedStack.
OperationResult<SearchOutcome> depthFirstSearch(const BinaryNode* root,
                                                bool hasTarget = false,
                                                int targetKey = 0);

} // namespace arboris

#endif // ARBORIS_GRAPH_SEARCH_HPP
