#include "TreeLayout/TreeLayout.hpp"

#include <algorithm>

namespace arboris {

TreeLayout::TreeLayout(float nodeSpacingX, float levelSpacingY)
    : nodeSpacingX_(nodeSpacingX), levelSpacingY_(levelSpacingY) {}

LayoutNode* TreeLayout::computeLayout(const BinaryNode* root) {
    if (root == nullptr) {
        return nullptr;
    }
    std::size_t inOrderIndex = 0;
    return buildLayout(root, inOrderIndex, 0);
}

LayoutNode* TreeLayout::buildLayout(const BinaryNode* node, std::size_t& inOrderIndex, int depth) {
    if (node == nullptr) {
        return nullptr;
    }

    LayoutNode* layoutNode = new LayoutNode();
    layoutNode->key = node->key;

    layoutNode->left = buildLayout(node->left, inOrderIndex, depth + 1);

    layoutNode->x = static_cast<float>(inOrderIndex) * nodeSpacingX_;
    layoutNode->y = static_cast<float>(depth) * levelSpacingY_;
    ++inOrderIndex;

    layoutNode->right = buildLayout(node->right, inOrderIndex, depth + 1);

    return layoutNode;
}

void TreeLayout::destroyLayout(LayoutNode*& layoutRoot) {
    if (layoutRoot == nullptr) {
        return;
    }
    destroyLayout(layoutRoot->left);
    destroyLayout(layoutRoot->right);
    delete layoutRoot;
    layoutRoot = nullptr;
}

LayoutBounds TreeLayout::getBounds(const LayoutNode* layoutRoot) const {
    LayoutBounds bounds{0.0f, 0.0f, 0.0f, 0.0f};
    if (layoutRoot == nullptr) {
        return bounds;
    }

    bounds.minX = layoutRoot->x;
    bounds.maxX = layoutRoot->x;
    bounds.minY = layoutRoot->y;
    bounds.maxY = layoutRoot->y;

    computeBounds(layoutRoot, bounds);
    return bounds;
}

void TreeLayout::computeBounds(const LayoutNode* node, LayoutBounds& bounds) const {
    if (node == nullptr) {
        return;
    }

    bounds.minX = std::min(bounds.minX, node->x);
    bounds.maxX = std::max(bounds.maxX, node->x);
    bounds.minY = std::min(bounds.minY, node->y);
    bounds.maxY = std::max(bounds.maxY, node->y);

    computeBounds(node->left, bounds);
    computeBounds(node->right, bounds);
}

}
