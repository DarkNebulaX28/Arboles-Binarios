#include "TreeCore/History/TreeHistory.hpp"

#include <gtest/gtest.h>
#include <string>

namespace {

using arboris::BinarySearchTree;
using arboris::OperationResult;
using arboris::TreeHistory;
using arboris::TreeMode;

TEST(TreeHistoryTests, UndoAndRedoRestoreSnapshotsAndInvalidateRedoOnNewEdit) {
    BinarySearchTree tree(TreeMode::AutoAVL);
    TreeHistory history;

    EXPECT_FALSE(history.canUndo());
    EXPECT_FALSE(history.canRedo());
    EXPECT_FALSE(history.undo(tree).ok);
    EXPECT_FALSE(history.redo(tree).ok);

    history.recordState(tree, "Insertar 50");
    ASSERT_TRUE(tree.insert(50).ok);

    history.recordState(tree, "Insertar 25");
    ASSERT_TRUE(tree.insert(25).ok);

    EXPECT_EQ(history.undoCount(), 2U);
    EXPECT_TRUE(tree.contains(25));

    const OperationResult<std::string> undo1 = history.undo(tree);
    ASSERT_TRUE(undo1.ok);
    EXPECT_EQ(undo1.value, "Insertar 25");
    EXPECT_FALSE(tree.contains(25));
    EXPECT_TRUE(tree.contains(50));
    EXPECT_TRUE(history.canRedo());

    const OperationResult<std::string> redo1 = history.redo(tree);
    ASSERT_TRUE(redo1.ok);
    EXPECT_TRUE(tree.contains(25));
    EXPECT_FALSE(history.canRedo());

    ASSERT_TRUE(history.undo(tree).ok);
    EXPECT_TRUE(history.canRedo());

    // Una nueva mutacion debe limpiar la pila de rehacer.
    history.recordState(tree, "Insertar 75");
    ASSERT_TRUE(tree.insert(75).ok);
    EXPECT_FALSE(history.canRedo());
    EXPECT_EQ(history.redoCount(), 0U);

    history.clear();
    EXPECT_FALSE(history.canUndo());
}

} // namespace
