#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "TreeCore/GraphSearch/GraphSearch.hpp"
#include "TreeCore/Traversals/TreeTraversals.hpp"

#include <gtest/gtest.h>
#include <string>

namespace {

using arboris::BinarySearchTree;
using arboris::DynamicArray;
using arboris::OperationResult;
using arboris::SearchOutcome;
using arboris::StepKind;
using arboris::TreeMode;
using arboris::breadthFirstSearch;
using arboris::depthFirstSearch;
using arboris::traverseInOrder;
using arboris::traversePostOrder;
using arboris::traversePreOrder;

void expectArrayEquals(const DynamicArray<int>& actual, const int* expected, std::size_t count) {
    ASSERT_EQ(actual.size(), count);
    for (std::size_t i = 0; i < count; ++i) {
        EXPECT_EQ(actual[i], expected[i]);
    }
}

TEST(TraversalsAndSearchTests, TC15_PreOrderTraversal) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20, 40};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const OperationResult<DynamicArray<int>> res = traversePreOrder(tree.root());
    ASSERT_TRUE(res.ok);
    const int expected[] = {50, 30, 20, 40, 70};
    expectArrayEquals(res.value, expected, 5);
    EXPECT_EQ(res.trace.size(), 5U);
}

TEST(TraversalsAndSearchTests, TC16_InOrderTraversal) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20, 40};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const OperationResult<DynamicArray<int>> res = traverseInOrder(tree.root());
    ASSERT_TRUE(res.ok);
    const int expected[] = {20, 30, 40, 50, 70};
    expectArrayEquals(res.value, expected, 5);
}

TEST(TraversalsAndSearchTests, TC17_PostOrderTraversal) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20, 40};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const OperationResult<DynamicArray<int>> res = traversePostOrder(tree.root());
    ASSERT_TRUE(res.ok);
    const int expected[] = {20, 40, 30, 70, 50};
    expectArrayEquals(res.value, expected, 5);
}

TEST(TraversalsAndSearchTests, TC18_BreadthFirstSearchLevelOrderAndFrontier) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20, 40, 60, 80};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const OperationResult<SearchOutcome> fullBfs = breadthFirstSearch(tree.root());
    ASSERT_TRUE(fullBfs.ok);
    const int expected[] = {50, 30, 70, 20, 40, 60, 80};
    expectArrayEquals(fullBfs.value.visitedOrder, expected, 7);
    ASSERT_GE(fullBfs.trace.size(), 2U);
    EXPECT_EQ(fullBfs.trace[0].kind, StepKind::EnqueueBFS);
    // Tras visitar 50, la cola FIFO debe contener [30, 70].
    ASSERT_EQ(fullBfs.trace[1].frontier.size(), 2U);
    EXPECT_EQ(fullBfs.trace[1].frontier[0], 30);
    EXPECT_EQ(fullBfs.trace[1].frontier[1], 70);

    const OperationResult<SearchOutcome> targetFound = breadthFirstSearch(tree.root(), true, 40);
    ASSERT_TRUE(targetFound.ok);
    EXPECT_TRUE(targetFound.value.found);
    EXPECT_EQ(targetFound.value.comparisons, 5U);

    const OperationResult<SearchOutcome> targetMissing = breadthFirstSearch(tree.root(), true, 999);
    ASSERT_TRUE(targetMissing.ok);
    EXPECT_FALSE(targetMissing.value.found);
    EXPECT_NE(targetMissing.errorMessage.find("999"), std::string::npos);
    ASSERT_FALSE(targetMissing.trace.isEmpty());
    EXPECT_EQ(targetMissing.trace.back().kind, StepKind::NotFound);
}

TEST(TraversalsAndSearchTests, TC19_DepthFirstSearchLIFOAndFrontier) {
    BinarySearchTree tree(TreeMode::StandardBST);
    const int keys[] = {50, 30, 70, 20, 40};
    for (int key : keys) {
        ASSERT_TRUE(tree.insert(key).ok);
    }

    const OperationResult<SearchOutcome> fullDfs = depthFirstSearch(tree.root());
    ASSERT_TRUE(fullDfs.ok);
    const int expected[] = {50, 30, 20, 40, 70};
    expectArrayEquals(fullDfs.value.visitedOrder, expected, 5);
    ASSERT_GE(fullDfs.trace.size(), 2U);
    EXPECT_EQ(fullDfs.trace[0].kind, StepKind::PushDFS);
    // Tras visitar 50, la pila LIFO (tope -> base) debe contener [30, 70].
    ASSERT_EQ(fullDfs.trace[1].frontier.size(), 2U);
    EXPECT_EQ(fullDfs.trace[1].frontier[0], 30);
    EXPECT_EQ(fullDfs.trace[1].frontier[1], 70);

    const OperationResult<SearchOutcome> targetFound = depthFirstSearch(tree.root(), true, 20);
    ASSERT_TRUE(targetFound.ok);
    EXPECT_TRUE(targetFound.value.found);
    EXPECT_EQ(targetFound.value.comparisons, 3U);

    const OperationResult<SearchOutcome> targetMissing = depthFirstSearch(tree.root(), true, 123);
    ASSERT_TRUE(targetMissing.ok);
    EXPECT_FALSE(targetMissing.value.found);
    ASSERT_FALSE(targetMissing.trace.isEmpty());
    EXPECT_EQ(targetMissing.trace.back().kind, StepKind::NotFound);
}

TEST(TraversalsAndSearchTests, EmptyTreeReturnsSpanishError) {
    EXPECT_FALSE(traversePreOrder(nullptr).ok);
    EXPECT_FALSE(traverseInOrder(nullptr).ok);
    EXPECT_FALSE(traversePostOrder(nullptr).ok);
    EXPECT_FALSE(breadthFirstSearch(nullptr).ok);
    EXPECT_FALSE(depthFirstSearch(nullptr).ok);
}

} // namespace
