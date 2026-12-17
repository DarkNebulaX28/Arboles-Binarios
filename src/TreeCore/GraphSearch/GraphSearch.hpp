#ifndef ARBORIS_GRAPH_SEARCH_HPP
#define ARBORIS_GRAPH_SEARCH_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Nodes/BinaryNode.hpp"

namespace arboris {

OperationResult<SearchOutcome> breadthFirstSearch(const BinaryNode* root,
                                                  bool hasTarget = false,
                                                  int targetKey = 0);

OperationResult<SearchOutcome> depthFirstSearch(const BinaryNode* root,
                                                bool hasTarget = false,
                                                int targetKey = 0);

}

#endif
