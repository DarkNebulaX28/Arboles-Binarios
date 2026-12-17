#ifndef ARBORIS_TREE_HISTORY_HPP
#define ARBORIS_TREE_HISTORY_HPP

#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Structures/LinkedStack.hpp"

#include <cstddef>
#include <string>

namespace arboris {

struct HistorySnapshot {
    BinarySearchTree tree;
    std::string actionLabel;
};

/// Historial Deshacer / Rehacer implementado exclusivamente con LinkedStack propio (sin STL).
class TreeHistory {
public:
    void recordState(const BinarySearchTree& snapshot, const std::string& actionLabel);

    bool canUndo() const noexcept;
    bool canRedo() const noexcept;
    std::size_t undoCount() const noexcept;
    std::size_t redoCount() const noexcept;

    OperationResult<std::string> undo(BinarySearchTree& currentTree);
    OperationResult<std::string> redo(BinarySearchTree& currentTree);

    void clear() noexcept;

private:
    LinkedStack<HistorySnapshot> undoStack_;
    LinkedStack<HistorySnapshot> redoStack_;
};

} // namespace arboris

#endif // ARBORIS_TREE_HISTORY_HPP
