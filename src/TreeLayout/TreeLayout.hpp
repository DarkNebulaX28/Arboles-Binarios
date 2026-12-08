#ifndef ARBORIS_TREE_LAYOUT_HPP
#define ARBORIS_TREE_LAYOUT_HPP

#include "TreeCore/Nodes/BinaryNode.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>

namespace arboris {

struct LayoutNode {
    int key;
    float x;
    float y;
    LayoutNode* left;
    LayoutNode* right;
};

struct LayoutBounds {
    float minX;
    float maxX;
    float minY;
    float maxY;
};

class TreeLayout {
public:
    TreeLayout(float nodeSpacingX = 60.0f, float levelSpacingY = 80.0f);

    LayoutNode* computeLayout(const BinaryNode* root);
    void destroyLayout(LayoutNode*& layoutRoot);
    LayoutBounds getBounds(const LayoutNode* layoutRoot) const;

private:
    float nodeSpacingX_;
    float levelSpacingY_;

    LayoutNode* buildLayout(const BinaryNode* node, std::size_t& inOrderIndex, int depth);
    void computeBounds(const LayoutNode* node, LayoutBounds& bounds) const;
};

}

#endif
