#include "TreeCore/Nodes/BinaryNode.hpp"

#include <gtest/gtest.h>

namespace {

using arboris::BinaryNode;
using arboris::balanceFactor;
using arboris::cloneSubtree;
using arboris::countSubtreeNodes;
using arboris::destroySubtree;
using arboris::isNodeBalanced;
using arboris::isSubtreeBalanced;
using arboris::nodeHeight;
using arboris::updateHeight;

TEST(BinaryNodeTests, NullAndLeafHeightsAndBalance) {
    EXPECT_EQ(nodeHeight(nullptr), 0);
    EXPECT_EQ(balanceFactor(nullptr), 0);
    EXPECT_TRUE(isNodeBalanced(nullptr));
    EXPECT_TRUE(isSubtreeBalanced(nullptr));
    EXPECT_EQ(countSubtreeNodes(nullptr), 0U);

    BinaryNode* leaf = new BinaryNode(50);
    EXPECT_EQ(nodeHeight(leaf), 1);
    EXPECT_EQ(balanceFactor(leaf), 0);
    EXPECT_TRUE(isNodeBalanced(leaf));
    EXPECT_EQ(countSubtreeNodes(leaf), 1U);

    destroySubtree(leaf);
    EXPECT_EQ(leaf, nullptr);
}

TEST(BinaryNodeTests, BalanceFactorAndSubtreeUtilities) {
    // Arbol desequilibrado hacia la izquierda: 30 -> 20 -> 10 (FE(30) = +2)
    BinaryNode* root = new BinaryNode(30);
    root->left = new BinaryNode(20);
    root->left->left = new BinaryNode(10);

    updateHeight(root->left->left);
    updateHeight(root->left);
    updateHeight(root);

    EXPECT_EQ(nodeHeight(root), 3);
    EXPECT_EQ(balanceFactor(root), 2);
    EXPECT_EQ(balanceFactor(root->left), 1);
    EXPECT_FALSE(isNodeBalanced(root));
    EXPECT_FALSE(isSubtreeBalanced(root));
    EXPECT_EQ(countSubtreeNodes(root), 3U);

    // Agregamos hijo derecho 40 a la raiz: FE(30) = 2 - 1 = +1 (balanceado)
    root->right = new BinaryNode(40);
    updateHeight(root);
    EXPECT_EQ(balanceFactor(root), 1);
    EXPECT_TRUE(isNodeBalanced(root));
    EXPECT_TRUE(isSubtreeBalanced(root));
    EXPECT_EQ(countSubtreeNodes(root), 4U);

    // Copia profunda independiente
    BinaryNode* copy = cloneSubtree(root);
    ASSERT_NE(copy, nullptr);
    EXPECT_NE(copy, root);
    EXPECT_EQ(countSubtreeNodes(copy), 4U);
    copy->key = 999;
    EXPECT_EQ(root->key, 30);

    destroySubtree(copy);
    destroySubtree(root);
    EXPECT_EQ(copy, nullptr);
    EXPECT_EQ(root, nullptr);
}

} // namespace
