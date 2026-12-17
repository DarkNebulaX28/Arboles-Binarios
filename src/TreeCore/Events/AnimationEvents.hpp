#ifndef ARBORIS_ANIMATION_EVENTS_HPP
#define ARBORIS_ANIMATION_EVENTS_HPP

#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>
#include <string>

namespace arboris {

/// Modo de operacion del arbol binario de busqueda.
enum class TreeMode {
    StandardBST,
    AutoAVL
};

/// Estrategia de reemplazo al eliminar un nodo con dos hijos.
enum class TwoChildDeletionStrategy {
    InOrderSuccessor,  ///< Menor de los mayores (minimo del subarbol derecho).
    InOrderPredecessor ///< Mayor de los menores (maximo del subarbol izquierdo).
};

/// Tipo de paso atomico emitido durante una operacion del dominio.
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
    ReportImbalance,
    BalanceTree
};

/// Convierte un StepKind a una etiqueta legible para depuracion y trazas.
const char* stepKindToString(StepKind kind) noexcept;

/// Paso individual dentro de una traza de animacion reproducible en UI.
struct AnimationStep {
    StepKind kind = StepKind::VisitNode;
    int primaryKey = 0;
    int secondaryKey = 0;
    std::string message;
    DynamicArray<int> frontier;
    DynamicArray<int> visitedSequence;
};

/// Metricas globales del arbol para el panel de estado.
struct TreeMetrics {
    std::size_t nodeCount = 0;
    int height = 0;
    bool isBalanced = true;
    int minKey = 0;
    int maxKey = 0;
    bool hasKeys = false;
};

/// Instantanea de propiedades de un nodo para inspeccion en el lienzo.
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

/// Resultado detallado de una busqueda (Binaria, BFS o DFS).
struct SearchOutcome {
    bool found = false;
    std::size_t comparisons = 0;
    DynamicArray<int> visitedOrder;
};

/// Contenedor uniforme de resultado de operacion con traza de animacion y error en espanol.
template <typename T>
struct OperationResult {
    bool ok = false;
    T value{};
    std::string errorMessage;
    DynamicArray<AnimationStep> trace;
};

} // namespace arboris

#endif // ARBORIS_ANIMATION_EVENTS_HPP
