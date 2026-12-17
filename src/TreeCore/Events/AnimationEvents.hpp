#ifndef ARBORIS_ANIMATION_EVENTS_HPP
#define ARBORIS_ANIMATION_EVENTS_HPP

#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>
#include <string>

namespace arboris {

enum class TreeMode {
    StandardBST,
    AutoAVL
};

enum class TwoChildDeletionStrategy {
    InOrderSuccessor,
    InOrderPredecessor
};

enum class StepKind {
    VisitNode,
    CompareKey,
    InsertNode,
    MarkForRemoval,
    RotateLL,
    RotateRR,
    RotateLR,
    RotateRL,
    EnqueueBFS,
    PushDFS,
    HighlightFound,
    NotFound,
    ReportImbalance,
    BalanceTree
};

const char* stepKindToString(StepKind kind) noexcept;

struct AnimationStep {
    StepKind kind = StepKind::VisitNode;
    int primaryKey = 0;
    int secondaryKey = 0;
    std::string message;
    DynamicArray<int> frontier;
    DynamicArray<int> visitedSequence;
};

struct TreeMetrics {
    std::size_t nodeCount = 0;
    std::size_t leafCount = 0;
    std::size_t internalNodeCount = 0;
    int height = 0;
    int minTheoreticalHeight = 0;
    bool isBalanced = true;
    bool isFull = true;
    bool isComplete = true;
    bool isDegenerate = false;
    int minKey = 0;
    int maxKey = 0;
    bool hasKeys = false;
};

struct SnapshotNode {
    int key = 0;
    int height = 1;
    int balanceFactor = 0;
    int parentKey = 0;
    bool hasParent = false;
    int leftKey = 0;
    bool hasLeft = false;
    int rightKey = 0;
    bool hasRight = false;
};

struct SearchOutcome {
    bool found = false;
    std::size_t comparisons = 0;
    DynamicArray<int> visitedOrder;
};

struct PathOutcome {
    bool found = false;
    int lcaKey = 0;
    std::size_t distance = 0;
    DynamicArray<int> pathKeys;
};

template <typename T>
struct OperationResult {
    bool ok = false;
    T value{};
    std::string errorMessage;
    DynamicArray<AnimationStep> trace;
};

}

#endif
