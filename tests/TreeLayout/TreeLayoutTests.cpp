#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "TreeLayout/TreeLayout.hpp"

#include <cmath>
#include <gtest/gtest.h>

namespace {

using arboris::BinarySearchTree;
using arboris::DynamicArray;
using arboris::FlatLayoutNode;
using arboris::LayoutBounds;
using arboris::LayoutNode;
using arboris::TreeLayout;
using arboris::TreeMode;

TEST(TreeLayoutTests, EmptyAndSingleNodeLayout) {
    TreeLayout layout(60.0f, 80.0f);
    EXPECT_EQ(layout.computeLayout(nullptr), nullptr);
    EXPECT_TRUE(layout.computeFlatLayout(nullptr).isEmpty());

    BinarySearchTree tree(TreeMode::StandardBST);
    ASSERT_TRUE(tree.insert(50).ok);

    LayoutNode* root = layout.computeLayout(tree.root());
    ASSERT_NE(root, nullptr);
    EXPECT_FLOAT_EQ(root->x, 0.0f);
    EXPECT_FLOAT_EQ(root->y, 0.0f);

    const LayoutBounds bounds = layout.getBounds(root);
    EXPECT_FLOAT_EQ(bounds.minX, 0.0f);
    EXPECT_FLOAT_EQ(bounds.maxX, 0.0f);
    layout.destroyLayout(root);
    EXPECT_EQ(root, nullptr);
}

TEST(TreeLayoutTests, TC23_NoHorizontalOverlapFor50Nodes) {
    BinarySearchTree tree(TreeMode::StandardBST);
    unsigned int seed = 2026U;
    std::size_t inserted = 0;
    while (inserted < 50U) {
        seed = seed * 1664525U + 1013904223U;
        const int candidate = static_cast<int>(seed % 1000U);
        if (!tree.contains(candidate)) {
            ASSERT_TRUE(tree.insert(candidate).ok);
            ++inserted;
        }
    }

    const TreeLayout layout(60.0f, 80.0f);
    const DynamicArray<FlatLayoutNode> nodes = layout.computeFlatLayout(tree.root());
    ASSERT_EQ(nodes.size(), 50U);

    // La raiz debe quedar centrada en x = 0.0f.
    EXPECT_FLOAT_EQ(nodes[0].x, 0.0f);
    EXPECT_FLOAT_EQ(nodes[0].y, 0.0f);

    for (std::size_t i = 0; i < nodes.size(); ++i) {
        for (std::size_t j = i + 1; j < nodes.size(); ++j) {
            const float dx = std::fabs(nodes[i].x - nodes[j].x);
            EXPECT_GE(dx, layout.nodeSpacingX() - 0.01f);
        }
    }
}

TEST(TreeLayoutTests, TC24_MonotonicVerticalDepthForAllParentChildPairs) {
    BinarySearchTree tree(TreeMode::AutoAVL);
    const int keys[] = {50, 25, 75, 10, 35, 60, 90, 5, 15, 30, 40};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const TreeLayout layout(64.0f, 84.0f);
    const DynamicArray<FlatLayoutNode> nodes = layout.computeFlatLayout(tree.root());
    ASSERT_EQ(nodes.size(), 11U);

    for (std::size_t i = 0; i < nodes.size(); ++i) {
        if (nodes[i].hasParent) {
            EXPECT_GT(nodes[i].y, nodes[i].parentY);
            EXPECT_NEAR(nodes[i].y - nodes[i].parentY, layout.levelSpacingY(), 0.01f);
        }
    }
}

} // namespace
