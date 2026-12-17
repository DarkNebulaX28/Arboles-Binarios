#include "TreeLayout/TreeLayout.hpp"

namespace arboris {

namespace {

float minFloat(float a, float b) noexcept {
    return (a < b) ? a : b;
}

float maxFloat(float a, float b) noexcept {
    return (a > b) ? a : b;
}

} // namespace

TreeLayout::TreeLayout(float nodeSpacingX, float levelSpacingY) noexcept
    : nodeSpacingX_(nodeSpacingX),
      levelSpacingY_(levelSpacingY) {}

LayoutNode* TreeLayout::computeLayout(const BinaryNode* root) const {
    if (root == nullptr) {
        return nullptr;
    }

    std::size_t inOrderIndex = 0;
    LayoutNode* layoutRoot = buildLayout(root, inOrderIndex, 0);
    if (layoutRoot != nullptr) {
        const float rootOffset = -layoutRoot->x;
        shiftHorizontal(layoutRoot, rootOffset);
    }
    return layoutRoot;
}

void TreeLayout::destroyLayout(LayoutNode*& layoutRoot) const noexcept {
    if (layoutRoot == nullptr) {
        return;
    }
    destroyLayout(layoutRoot->left);
    destroyLayout(layoutRoot->right);
    delete layoutRoot;
    layoutRoot = nullptr;
}

LayoutBounds TreeLayout::getBounds(const LayoutNode* layoutRoot) const noexcept {
    LayoutBounds bounds;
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

DynamicArray<FlatLayoutNode> TreeLayout::computeFlatLayout(const BinaryNode* root) const {
    DynamicArray<FlatLayoutNode> flatNodes;
    LayoutNode* layoutRoot = computeLayout(root);
    if (layoutRoot == nullptr) {
        return flatNodes;
    }

    flattenRecursive(layoutRoot, nullptr, flatNodes);
    destroyLayout(layoutRoot);
    return flatNodes;
}

float TreeLayout::nodeSpacingX() const noexcept {
    return nodeSpacingX_;
}

float TreeLayout::levelSpacingY() const noexcept {
    return levelSpacingY_;
}

LayoutNode* TreeLayout::buildLayout(const BinaryNode* node,
                                    std::size_t& inOrderIndex,
                                    int depth) const {
    if (node == nullptr) {
        return nullptr;
    }

    LayoutNode* layoutNode = new LayoutNode();
    layoutNode->key = node->key;
    layoutNode->height = node->height;
    layoutNode->balanceFactorValue = balanceFactor(node);
    layoutNode->depth = depth;

    layoutNode->left = buildLayout(node->left, inOrderIndex, depth + 1);

    layoutNode->x = static_cast<float>(inOrderIndex) * nodeSpacingX_;
    layoutNode->y = static_cast<float>(depth) * levelSpacingY_;
    ++inOrderIndex;

    layoutNode->right = buildLayout(node->right, inOrderIndex, depth + 1);
    return layoutNode;
}

void TreeLayout::shiftHorizontal(LayoutNode* node, float offsetX) const noexcept {
    if (node == nullptr) {
        return;
    }
    node->x += offsetX;
    shiftHorizontal(node->left, offsetX);
    shiftHorizontal(node->right, offsetX);
}

void TreeLayout::computeBounds(const LayoutNode* node, LayoutBounds& bounds) const noexcept {
    if (node == nullptr) {
        return;
    }

    bounds.minX = minFloat(bounds.minX, node->x);
    bounds.maxX = maxFloat(bounds.maxX, node->x);
    bounds.minY = minFloat(bounds.minY, node->y);
    bounds.maxY = maxFloat(bounds.maxY, node->y);

    computeBounds(node->left, bounds);
    computeBounds(node->right, bounds);
}

void TreeLayout::flattenRecursive(const LayoutNode* node,
                                  const LayoutNode* parent,
                                  DynamicArray<FlatLayoutNode>& outNodes) const {
    if (node == nullptr) {
        return;
    }

    FlatLayoutNode flat;
    flat.key = node->key;
    flat.height = node->height;
    flat.balanceFactorValue = node->balanceFactorValue;
    flat.depth = node->depth;
    flat.x = node->x;
    flat.y = node->y;
    if (parent != nullptr) {
        flat.hasParent = true;
        flat.parentKey = parent->key;
        flat.parentX = parent->x;
        flat.parentY = parent->y;
    }
    outNodes.pushBack(flat);

    flattenRecursive(node->left, node, outNodes);
    flattenRecursive(node->right, node, outNodes);
}

} // namespace arboris
