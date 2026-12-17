#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"

#include <gtest/gtest.h>

namespace {

using arboris::BinarySearchTree;

// TC-21: Inserción, rechazo de duplicados, búsqueda binaria
TEST(BinarySearchTreeTests, TC21_InsertDuplicateAndSearch) {
    BinarySearchTree tree;

    EXPECT_TRUE(tree.insert(50));
    EXPECT_TRUE(tree.insert(25));
    EXPECT_TRUE(tree.insert(75));
    EXPECT_TRUE(tree.insert(10));
    EXPECT_TRUE(tree.insert(40));

    EXPECT_FALSE(tree.insert(50));
    EXPECT_FALSE(tree.insert(25));
    EXPECT_FALSE(tree.insert(10));

    EXPECT_EQ(tree.size(), 5U);
    EXPECT_EQ(tree.height(), 3);

    int comparisons = 0;
    EXPECT_TRUE(tree.contains(40, &comparisons));
    EXPECT_GT(comparisons, 0);

    EXPECT_TRUE(tree.contains(50));
    EXPECT_FALSE(tree.contains(99));

    int missingComparisons = 0;
    EXPECT_FALSE(tree.contains(99, &missingComparisons));
    EXPECT_GT(missingComparisons, 0);
}

// TC-22: Eliminación en los 3 casos (hoja, un hijo, dos hijos)
TEST(BinarySearchTreeTests, TC22_RemoveThreeCases) {
    BinarySearchTree tree;
    const int keys[] = {50, 25, 75, 10, 40, 60, 90};
    for (int k : keys) {
        EXPECT_TRUE(tree.insert(k));
    }
    EXPECT_EQ(tree.size(), 7U);

    // Caso 1: nodo hoja (10)
    EXPECT_TRUE(tree.remove(10));
    EXPECT_EQ(tree.size(), 6U);
    EXPECT_FALSE(tree.contains(10));
    EXPECT_FALSE(tree.remove(10));

    // Caso 2: nodo con un hijo (25 -> hijo 40)
    EXPECT_TRUE(tree.remove(25));
    EXPECT_EQ(tree.size(), 5U);
    EXPECT_FALSE(tree.contains(25));
    EXPECT_TRUE(tree.contains(40));

    // Caso 3: nodo con dos hijos (50, raíz)
    EXPECT_TRUE(tree.remove(50));
    EXPECT_EQ(tree.size(), 4U);
    EXPECT_FALSE(tree.contains(50));

    // Sucesor in-orden de 50 en {40, 60, 75, 90} es 60
    EXPECT_TRUE(tree.contains(60));
    EXPECT_TRUE(tree.contains(75));
    EXPECT_TRUE(tree.contains(90));
    EXPECT_EQ(tree.root()->key, 60);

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