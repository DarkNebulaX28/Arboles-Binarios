#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "TreeCore/Nodes/BinaryNode.hpp"

#include <gtest/gtest.h>

namespace {

using arboris::AnimationStep;
using arboris::BinaryNode;
using arboris::BinarySearchTree;
using arboris::DynamicArray;
using arboris::OperationResult;
using arboris::StepKind;
using arboris::TreeMode;
using arboris::isSubtreeBalanced;

bool traceContainsStepKind(const DynamicArray<AnimationStep>& trace, StepKind target) {
    for (std::size_t i = 0; i < trace.size(); ++i) {
        if (trace[i].kind == target) {
            return true;
        }
    }
    return false;
}

void collectInOrder(const BinaryNode* node, DynamicArray<int>& out) {
    if (node == nullptr) {
        return;
    }
    collectInOrder(node->left, out);
    out.pushBack(node->key);
    collectInOrder(node->right, out);
}

TEST(AvlBalancingTests, TC07_RotationLL) {
    BinarySearchTree tree(TreeMode::AutoAVL);
    ASSERT_TRUE(tree.insert(30).ok);
    ASSERT_TRUE(tree.insert(20).ok);
    const OperationResult<bool> res = tree.insert(10);
    ASSERT_TRUE(res.ok);

    ASSERT_NE(tree.root(), nullptr);
    EXPECT_EQ(tree.root()->key, 20);
    EXPECT_EQ(tree.root()->left->key, 10);
    EXPECT_EQ(tree.root()->right->key, 30);
    EXPECT_TRUE(traceContainsStepKind(res.trace, StepKind::RotateLL));
    EXPECT_TRUE(tree.metrics().isBalanced);
}

TEST(AvlBalancingTests, TC08_RotationRR) {
    BinarySearchTree tree(TreeMode::AutoAVL);
    ASSERT_TRUE(tree.insert(10).ok);
    ASSERT_TRUE(tree.insert(20).ok);
    const OperationResult<bool> res = tree.insert(30);
    ASSERT_TRUE(res.ok);

    ASSERT_NE(tree.root(), nullptr);
    EXPECT_EQ(tree.root()->key, 20);
    EXPECT_EQ(tree.root()->left->key, 10);
    EXPECT_EQ(tree.root()->right->key, 30);
    EXPECT_TRUE(traceContainsStepKind(res.trace, StepKind::RotateRR));
    EXPECT_TRUE(tree.metrics().isBalanced);
}

TEST(AvlBalancingTests, TC09_RotationLR) {
    BinarySearchTree tree(TreeMode::AutoAVL);
    ASSERT_TRUE(tree.insert(30).ok);
    ASSERT_TRUE(tree.insert(10).ok);
    const OperationResult<bool> res = tree.insert(20);
    ASSERT_TRUE(res.ok);

    ASSERT_NE(tree.root(), nullptr);
    EXPECT_EQ(tree.root()->key, 20);
    EXPECT_EQ(tree.root()->left->key, 10);
    EXPECT_EQ(tree.root()->right->key, 30);
    EXPECT_TRUE(traceContainsStepKind(res.trace, StepKind::RotateLR));
    EXPECT_TRUE(tree.metrics().isBalanced);
}

TEST(AvlBalancingTests, TC10_RotationRL) {
    BinarySearchTree tree(TreeMode::AutoAVL);
    ASSERT_TRUE(tree.insert(10).ok);
    ASSERT_TRUE(tree.insert(30).ok);
    const OperationResult<bool> res = tree.insert(20);
    ASSERT_TRUE(res.ok);

    ASSERT_NE(tree.root(), nullptr);
    EXPECT_EQ(tree.root()->key, 20);
    EXPECT_EQ(tree.root()->left->key, 10);
    EXPECT_EQ(tree.root()->right->key, 30);
    EXPECT_TRUE(traceContainsStepKind(res.trace, StepKind::RotateRL));
    EXPECT_TRUE(tree.metrics().isBalanced);
}

TEST(AvlBalancingTests, TC11_AvlRemovalPropagatesRebalance) {
    BinarySearchTree tree(TreeMode::AutoAVL);
    const int keys[] = {50, 30, 70, 20, 40, 80, 10};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    ASSERT_TRUE(tree.remove(80).ok);
    EXPECT_TRUE(isSubtreeBalanced(tree.root()));
    ASSERT_TRUE(tree.remove(70).ok);
    EXPECT_TRUE(isSubtreeBalanced(tree.root()));
}

TEST(AvlBalancingTests, TC12_StressTest1000Operations) {
    BinarySearchTree tree(TreeMode::AutoAVL);
    DynamicArray<int> insertedKeys;

    unsigned int seed = 1337U;
    auto nextRand = [&seed]() -> int {
        seed = seed * 1664525U + 1013904223U;
        return static_cast<int>(seed % 10000U);
    };

    for (int i = 0; i < 500; ++i) {
        const int candidate = nextRand();
        if (!tree.contains(candidate)) {
            ASSERT_TRUE(tree.insert(candidate).ok);
            insertedKeys.pushBack(candidate);
        }
        ASSERT_TRUE(isSubtreeBalanced(tree.root()));

        DynamicArray<int> inOrder;
        collectInOrder(tree.root(), inOrder);
        for (std::size_t j = 1; j < inOrder.size(); ++j) {
            ASSERT_LT(inOrder[j - 1], inOrder[j]);
        }
    }

    for (std::size_t i = 0; i < insertedKeys.size() && i < 500U; ++i) {
        ASSERT_TRUE(tree.remove(insertedKeys[i]).ok);
        ASSERT_TRUE(isSubtreeBalanced(tree.root()));

        DynamicArray<int> inOrder;
        collectInOrder(tree.root(), inOrder);
        for (std::size_t j = 1; j < inOrder.size(); ++j) {
            ASSERT_LT(inOrder[j - 1], inOrder[j]);
        }
    }
}

TEST(AvlBalancingTests, TC13_ManualBalanceDegenerate15Nodes) {
    BinarySearchTree tree(TreeMode::StandardBST);
    for (int i = 1; i <= 15; ++i) {
        ASSERT_TRUE(tree.insert(i).ok);
    }

    EXPECT_EQ(tree.metrics().height, 15);
    EXPECT_FALSE(tree.metrics().isBalanced);

    const OperationResult<bool> balanced = tree.balanceManually();
    ASSERT_TRUE(balanced.ok);
    EXPECT_EQ(tree.metrics().nodeCount, 15U);
    EXPECT_EQ(tree.metrics().height, 4);
    EXPECT_TRUE(tree.metrics().isBalanced);
}

TEST(AvlBalancingTests, TC14_ManualBalanceEmptyAndSingleNode) {
    BinarySearchTree emptyTree(TreeMode::StandardBST);
    EXPECT_TRUE(emptyTree.balanceManually().ok);
    EXPECT_TRUE(emptyTree.isEmpty());

    BinarySearchTree singleTree(TreeMode::StandardBST);
    ASSERT_TRUE(singleTree.insert(42).ok);
    EXPECT_TRUE(singleTree.balanceManually().ok);
    ASSERT_NE(singleTree.root(), nullptr);
    EXPECT_EQ(singleTree.root()->key, 42);
    EXPECT_EQ(singleTree.metrics().height, 1);
}

} // namespace
