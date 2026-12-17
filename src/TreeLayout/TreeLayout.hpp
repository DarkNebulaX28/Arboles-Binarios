#ifndef ARBORIS_TREE_LAYOUT_HPP
#define ARBORIS_TREE_LAYOUT_HPP

#include "TreeCore/Nodes/BinaryNode.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>

namespace arboris {

struct LayoutNode {
    int key = 0;
    int height = 1;
    int balanceFactorValue = 0;
    int depth = 0;
    float x = 0.0f;
    float y = 0.0f;
    LayoutNode* left = nullptr;
    LayoutNode* right = nullptr;
};

struct FlatLayoutNode {
    int key = 0;
    int height = 1;
    int balanceFactorValue = 0;
    int depth = 0;
    float x = 0.0f;
    float y = 0.0f;
    bool hasParent = false;
    int parentKey = 0;
    float parentX = 0.0f;
    float parentY = 0.0f;
};

struct LayoutBounds {
    float minX = 0.0f;
    float maxX = 0.0f;
    float minY = 0.0f;
    float maxY = 0.0f;
};

class TreeLayout {
public:
    TreeLayout(float nodeSpacingX = 64.0f, float levelSpacingY = 84.0f) noexcept;

    LayoutNode* computeLayout(const BinaryNode* root) const;
    void destroyLayout(LayoutNode*& layoutRoot) const noexcept;
    LayoutBounds getBounds(const LayoutNode* layoutRoot) const noexcept;
    DynamicArray<FlatLayoutNode> computeFlatLayout(const BinaryNode* root) const;

    float nodeSpacingX() const noexcept;
    float levelSpacingY() const noexcept;

private:
    float nodeSpacingX_;
    float levelSpacingY_;

    LayoutNode* buildLayout(const BinaryNode* node,
                            std::size_t& inOrderIndex,
                            int depth) const;
    void shiftHorizontal(LayoutNode* node, float offsetX) const noexcept;
    void computeBounds(const LayoutNode* node, LayoutBounds& bounds) const noexcept;
    void flattenRecursive(const LayoutNode* node,
                          const LayoutNode* parent,
                          DynamicArray<FlatLayoutNode>& outNodes) const;
};

} // namespace arboris

#endif // ARBORIS_TREE_LAYOUT_HPP
