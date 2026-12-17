#include "TreeCore/Events/AnimationEvents.hpp"

namespace arboris {

const char* stepKindToString(StepKind kind) noexcept {
    switch (kind) {
    case StepKind::VisitNode:
        return "VisitNode";
    case StepKind::CompareKey:
        return "CompareKey";
    case StepKind::InsertNode:
        return "InsertNode";
    case StepKind::MarkForRemoval:
        return "MarkForRemoval";
    case StepKind::RotateLL:
        return "RotateLL";
    case StepKind::RotateRR:
        return "RotateRR";
    case StepKind::RotateLR:
        return "RotateLR";
    case StepKind::RotateRL:
        return "RotateRL";
    case StepKind::EnqueueBFS:
        return "EnqueueBFS";
    case StepKind::PushDFS:
        return "PushDFS";
    case StepKind::HighlightFound:
        return "HighlightFound";
    case StepKind::NotFound:
        return "NotFound";
    case StepKind::ReportImbalance:
        return "ReportImbalance";
    case StepKind::BalanceTree:
        return "BalanceTree";
    }
    return "Unknown";
}

} // namespace arboris
