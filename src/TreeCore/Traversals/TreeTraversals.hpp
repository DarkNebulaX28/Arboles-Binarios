#ifndef ARBORIS_TREE_TRAVERSALS_HPP
#define ARBORIS_TREE_TRAVERSALS_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Nodes/BinaryNode.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

namespace arboris {

OperationResult<DynamicArray<int>> traversePreOrder(const BinaryNode* root);

OperationResult<DynamicArray<int>> traverseInOrder(const BinaryNode* root);

OperationResult<DynamicArray<int>> traversePostOrder(const BinaryNode* root);

}

#endif
