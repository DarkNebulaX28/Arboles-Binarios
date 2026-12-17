#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"

#include <gtest/gtest.h>
#include <string>
#include <utility>

namespace {

using arboris::BinaryNode;
using arboris::BinarySearchTree;
using arboris::DynamicArray;
using arboris::OperationResult;
using arboris::SearchOutcome;
using arboris::SnapshotNode;
using arboris::TreeMetrics;
using arboris::TreeMode;
using arboris::TwoChildDeletionStrategy;
using arboris::isSubtreeBalanced;

void collectInOrder(const BinaryNode* node, DynamicArray<int>& out) {
    if (node == nullptr) {
        return;
    }
    collectInOrder(node->left, out);
    out.pushBack(node->key);
    collectInOrder(node->right, out);
}

TEST(BinarySearchTreeTests, TC01_InsertIntoEmptyAndVerifyOrder) {
    BinarySearchTree tree(TreeMode::StandardBST);
    EXPECT_TRUE(tree.isEmpty());

    const int keys[] = {50, 30, 70, 20, 40};
    for (int key : keys) {
        const OperationResult<bool> res = tree.insert(key);
        EXPECT_TRUE(res.ok);
        EXPECT_TRUE(res.value);
    }

    ASSERT_NE(tree.root(), nullptr);
    EXPECT_EQ(tree.root()->key, 50);

    DynamicArray<int> inOrder;
    collectInOrder(tree.root(), inOrder);
    ASSERT_EQ(inOrder.size(), 5U);
    EXPECT_EQ(inOrder[0], 20);
    EXPECT_EQ(inOrder[1], 30);
    EXPECT_EQ(inOrder[2], 40);
    EXPECT_EQ(inOrder[3], 50);
    EXPECT_EQ(inOrder[4], 70);

    const TreeMetrics metrics = tree.metrics();
    EXPECT_EQ(metrics.nodeCount, 5U);
    EXPECT_EQ(metrics.height, 3);
    EXPECT_EQ(metrics.minKey, 20);
    EXPECT_EQ(metrics.maxKey, 70);
    EXPECT_TRUE(metrics.hasKeys);
}

TEST(BinarySearchTreeTests, TC02_RejectsDuplicateKeyWithSpanishMessage) {
    BinarySearchTree tree(TreeMode::StandardBST);
    ASSERT_TRUE(tree.insert(50).ok);
    ASSERT_TRUE(tree.insert(30).ok);

    const OperationResult<bool> dup = tree.insert(30);
    EXPECT_FALSE(dup.ok);
    EXPECT_FALSE(dup.value);
    EXPECT_NE(dup.errorMessage.find("30"), std::string::npos);
    EXPECT_EQ(tree.metrics().nodeCount, 2U);
}

TEST(BinarySearchTreeTests, TC03_RemoveLeafNode) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const OperationResult<bool> removed = tree.remove(20);
    EXPECT_TRUE(removed.ok);
    EXPECT_EQ(tree.metrics().nodeCount, 3U);
    EXPECT_FALSE(tree.contains(20));
}

TEST(BinarySearchTreeTests, TC04_RemoveNodeWithSingleChild) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const OperationResult<bool> removed = tree.remove(30);
    EXPECT_TRUE(removed.ok);
    ASSERT_NE(tree.root()->left, nullptr);
    EXPECT_EQ(tree.root()->left->key, 20);
    EXPECT_EQ(tree.metrics().nodeCount, 3U);
}

TEST(BinarySearchTreeTests, TC05_RemoveNodeWithTwoChildrenUsesInOrderSuccessor) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20, 40};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const OperationResult<bool> removed = tree.remove(30);
    EXPECT_TRUE(removed.ok);
    ASSERT_NE(tree.root()->left, nullptr);
    EXPECT_EQ(tree.root()->left->key, 40);
    ASSERT_NE(tree.root()->left->left, nullptr);
    EXPECT_EQ(tree.root()->left->left->key, 20);
    EXPECT_EQ(tree.root()->left->right, nullptr);
}

TEST(BinarySearchTreeTests, TC06_RemoveRootWithTwoChildrenAndEmptyTree) {
    BinarySearchTree tree(TreeMode::StandardBST);
    EXPECT_FALSE(tree.remove(10).ok);

    const int keys[] = {50, 30, 70, 20, 40, 60, 80};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    ASSERT_TRUE(tree.remove(50).ok);
    ASSERT_NE(tree.root(), nullptr);
    EXPECT_EQ(tree.root()->key, 60);
    EXPECT_FALSE(tree.contains(50));

    const OperationResult<bool> missing = tree.remove(999);
    EXPECT_FALSE(missing.ok);

    const int remaining[] = {60, 30, 70, 20, 40, 80};
    for (int key : remaining) {
        ASSERT_TRUE(tree.remove(key).ok);
    }
    EXPECT_TRUE(tree.isEmpty());
    EXPECT_EQ(tree.metrics().height, 0);
}

TEST(BinarySearchTreeTests, TC20_BinarySearchFoundAndMissing) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20, 40};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const OperationResult<SearchOutcome> found = tree.searchBinary(40);
    ASSERT_TRUE(found.ok);
    EXPECT_TRUE(found.value.found);
    EXPECT_EQ(found.value.comparisons, 3U);

    const OperationResult<SearchOutcome> missing = tree.searchBinary(99);
    ASSERT_TRUE(missing.ok);
    EXPECT_FALSE(missing.value.found);
    EXPECT_NE(missing.errorMessage.find("99"), std::string::npos);

    SnapshotNode info;
    ASSERT_TRUE(tree.findNodeInfo(30, info));
    EXPECT_TRUE(info.hasParent);
    EXPECT_EQ(info.parentKey, 50);
    EXPECT_TRUE(info.hasLeft);
    EXPECT_EQ(info.leftKey, 20);
    EXPECT_TRUE(info.hasRight);
    EXPECT_EQ(info.rightKey, 40);
}

TEST(BinarySearchTreeTests, RemoveTwoChildrenWithInOrderPredecessorAndCandidates) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20, 40, 60, 80};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    EXPECT_TRUE(tree.hasTwoChildren(50));
    EXPECT_TRUE(tree.hasTwoChildren(30));
    EXPECT_FALSE(tree.hasTwoChildren(20));

    int pred = 0;
    int succ = 0;
    ASSERT_TRUE(tree.getTwoChildCandidates(50, pred, succ));
    EXPECT_EQ(pred, 40);
    EXPECT_EQ(succ, 60);
    EXPECT_FALSE(tree.getTwoChildCandidates(20, pred, succ));

    const OperationResult<bool> removedRoot =
        tree.remove(50, TwoChildDeletionStrategy::InOrderPredecessor);
    ASSERT_TRUE(removedRoot.ok);
    ASSERT_NE(tree.root(), nullptr);
    EXPECT_EQ(tree.root()->key, 40);
    EXPECT_FALSE(tree.contains(50));

    BinarySearchTree avlTree(TreeMode::AutoAVL);
    for (int key : keys) {
        ASSERT_TRUE(avlTree.insert(key).ok);
    }
    ASSERT_TRUE(avlTree.remove(50, TwoChildDeletionStrategy::InOrderPredecessor).ok);
    EXPECT_TRUE(isSubtreeBalanced(avlTree.root()));
    EXPECT_EQ(avlTree.root()->key, 40);
}

TEST(BinarySearchTreeTests, DefaultConstructorUsesAutoAVLMode) {
    BinarySearchTree tree;
    EXPECT_EQ(tree.mode(), TreeMode::AutoAVL);
    ASSERT_TRUE(tree.insert(10).ok);
    ASSERT_TRUE(tree.insert(20).ok);
    ASSERT_TRUE(tree.insert(30).ok);
    ASSERT_NE(tree.root(), nullptr);
    EXPECT_EQ(tree.root()->key, 20);
    EXPECT_TRUE(tree.metrics().isBalanced);
}

TEST(BinarySearchTreeTests, RuleOfFiveDeepCopyAndMove) {
    BinarySearchTree original(TreeMode::AutoAVL);
    original.insert(20);
    original.insert(10);
    original.insert(30);

    BinarySearchTree copied(original);
    copied.insert(40);
    EXPECT_EQ(original.metrics().nodeCount, 3U);
    EXPECT_EQ(copied.metrics().nodeCount, 4U);

    BinarySearchTree moved(std::move(copied));
    EXPECT_TRUE(copied.isEmpty());
    EXPECT_EQ(moved.metrics().nodeCount, 4U);
    EXPECT_EQ(moved.mode(), TreeMode::AutoAVL);
}

} // namespace
