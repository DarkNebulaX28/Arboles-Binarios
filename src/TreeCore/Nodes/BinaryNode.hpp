#ifndef ARBORIS_BINARY_NODE_HPP
#define ARBORIS_BINARY_NODE_HPP

#include <cstddef>

namespace arboris {

struct BinaryNode {
    int key = 0;
    int height = 1;
    BinaryNode* left = nullptr;
    BinaryNode* right = nullptr;

    explicit BinaryNode(int nodeKey) noexcept : key(nodeKey) {}
};

int nodeHeight(const BinaryNode* node) noexcept;

int balanceFactor(const BinaryNode* node) noexcept;

void updateHeight(BinaryNode* node) noexcept;

bool isNodeBalanced(const BinaryNode* node) noexcept;

bool isSubtreeBalanced(const BinaryNode* node) noexcept;

std::size_t countSubtreeNodes(const BinaryNode* node) noexcept;

void destroySubtree(BinaryNode*& root) noexcept;

BinaryNode* cloneSubtree(const BinaryNode* root);

}

#endif
