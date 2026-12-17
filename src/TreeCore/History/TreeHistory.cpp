#include "TreeCore/History/TreeHistory.hpp"

namespace arboris {

void TreeHistory::recordState(const BinarySearchTree& snapshot, const std::string& actionLabel) {
    HistorySnapshot entry{snapshot, actionLabel};
    undoStack_.push(entry);
    redoStack_.clear();
}

bool TreeHistory::canUndo() const noexcept {
    return !undoStack_.isEmpty();
}

bool TreeHistory::canRedo() const noexcept {
    return !redoStack_.isEmpty();
}

std::size_t TreeHistory::undoCount() const noexcept {
    return undoStack_.size();
}

std::size_t TreeHistory::redoCount() const noexcept {
    return redoStack_.size();
}

OperationResult<std::string> TreeHistory::undo(BinarySearchTree& currentTree) {
    OperationResult<std::string> result;
    if (undoStack_.isEmpty()) {
        result.ok = false;
        result.errorMessage = "No hay acciones disponibles para deshacer.";
        return result;
    }

    HistorySnapshot previous = undoStack_.pop();
    HistorySnapshot redoEntry{currentTree, previous.actionLabel};
    redoStack_.push(redoEntry);

    currentTree = previous.tree;
    result.ok = true;
    result.value = previous.actionLabel;
    return result;
}

OperationResult<std::string> TreeHistory::redo(BinarySearchTree& currentTree) {
    OperationResult<std::string> result;
    if (redoStack_.isEmpty()) {
        result.ok = false;
        result.errorMessage = "No hay acciones disponibles para rehacer.";
        return result;
    }

    HistorySnapshot next = redoStack_.pop();
    HistorySnapshot undoEntry{currentTree, next.actionLabel};
    undoStack_.push(undoEntry);

    currentTree = next.tree;
    result.ok = true;
    result.value = next.actionLabel;
    return result;
}

void TreeHistory::clear() noexcept {
    undoStack_.clear();
    redoStack_.clear();
}

} // namespace arboris
