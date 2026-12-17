#ifndef ARBORIS_AVL_BALANCER_HPP
#define ARBORIS_AVL_BALANCER_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Nodes/BinaryNode.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

namespace arboris {

BinaryNode* rotateRight(BinaryNode* pivot) noexcept;

BinaryNode* rotateLeft(BinaryNode* pivot) noexcept;

BinaryNode* rebalanceNode(BinaryNode* node, DynamicArray<AnimationStep>& trace);

BinaryNode* buildBalancedFromSorted(const DynamicArray<int>& sortedKeys, int start, int end);

}

#endif
