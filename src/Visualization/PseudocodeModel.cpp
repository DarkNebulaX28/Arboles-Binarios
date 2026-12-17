#include "Visualization/PseudocodeModel.hpp"

namespace arboris {

namespace {

void addLine(DynamicArray<std::string>& lines, const char* text) {
    lines.pushBack(std::string(text));
}

bool containsStr(const std::string& haystack, const char* needle) noexcept {
    return haystack.find(needle) != std::string::npos;
}

} // namespace

PseudocodeView buildPseudocodeForStep(const std::string& operationTitle,
                                        const AnimationStep* step) {
    PseudocodeView view;
    if (step == nullptr) {
        view.title = "Pseudocódigo sincronizado";
        view.complexity = "Ejecuta una operación";
        addLine(view.lines, "// Selecciona un algoritmo en la barra");
        addLine(view.lines, "// lateral para seguir cada línea en vivo.");
        return view;
    }

    if (step->kind == StepKind::RotateLL || step->kind == StepKind::RotateRR ||
        step->kind == StepKind::RotateLR || step->kind == StepKind::RotateRL) {
        view.title = "Rebalanceo AVL";
        view.complexity = "O(1) por rotación";
        addLine(view.lines, "si FE(nodo) > +1:");
        addLine(view.lines, "  si FE(izq) >= 0 -> rotarDerecha(LL)");
        addLine(view.lines, "  sino -> rotarIzq(izq); rotarDer(LR)");
        addLine(view.lines, "si FE(nodo) < -1:");
        addLine(view.lines, "  si FE(der) <= 0 -> rotarIzquierda(RR)");
        addLine(view.lines, "  sino -> rotarDer(der); rotarIzq(RL)");
        if (step->kind == StepKind::RotateLL) {
            view.activeLine = 1;
        } else if (step->kind == StepKind::RotateLR) {
            view.activeLine = 2;
        } else if (step->kind == StepKind::RotateRR) {
            view.activeLine = 4;
        } else {
            view.activeLine = 5;
        }
        return view;
    }

    if (containsStr(operationTitle, "BFS")) {
        view.title = "Búsqueda por Anchura (BFS)";
        view.complexity = "Tiempo O(n) · Espacio O(n)";
        addLine(view.lines, "cola.encolar(raiz)");
        addLine(view.lines, "mientras cola no vacia:");
        addLine(view.lines, "  actual = cola.desencolar()");
        addLine(view.lines, "  si actual == objetivo -> retornar");
        addLine(view.lines, "  encolar(actual.izq); encolar(actual.der)");
        addLine(view.lines, "retornar NO_ENCONTRADO");
        switch (step->kind) {
        case StepKind::EnqueueBFS:
            view.activeLine = 0;
            break;
        case StepKind::VisitNode:
            view.activeLine = 2;
            break;
        case StepKind::HighlightFound:
            view.activeLine = 3;
            break;
        case StepKind::NotFound:
            view.activeLine = 5;
            break;
        default:
            view.activeLine = 1;
            break;
        }
        return view;
    }

    if (containsStr(operationTitle, "DFS")) {
        view.title = "Búsqueda por Profundidad (DFS)";
        view.complexity = "Tiempo O(n) · Espacio O(h)";
        addLine(view.lines, "pila.apilar(raiz)");
        addLine(view.lines, "mientras pila no vacia:");
        addLine(view.lines, "  actual = pila.desapilar()");
        addLine(view.lines, "  si actual == objetivo -> retornar");
        addLine(view.lines, "  apilar(actual.der); apilar(actual.izq)");
        addLine(view.lines, "retornar NO_ENCONTRADO");
        switch (step->kind) {
        case StepKind::PushDFS:
            view.activeLine = 0;
            break;
        case StepKind::VisitNode:
            view.activeLine = 2;
            break;
        case StepKind::HighlightFound:
            view.activeLine = 3;
            break;
        case StepKind::NotFound:
            view.activeLine = 5;
            break;
        default:
            view.activeLine = 1;
            break;
        }
        return view;
    }

    if (containsStr(operationTitle, "Binaria")) {
        view.title = "Búsqueda Binaria (ABB)";
        view.complexity = "O(h) · O(log n) en AVL";
        addLine(view.lines, "actual = raiz");
        addLine(view.lines, "mientras actual != nulo:");
        addLine(view.lines, "  si clave == actual.clave -> ENCONTRADO");
        addLine(view.lines, "  si clave < actual.clave -> izq");
        addLine(view.lines, "  sino -> der");
        addLine(view.lines, "retornar NO_ENCONTRADO");
        if (step->kind == StepKind::CompareKey) {
            view.activeLine = 2;
        } else if (step->kind == StepKind::HighlightFound) {
            view.activeLine = 2;
        } else if (step->kind == StepKind::NotFound) {
            view.activeLine = 5;
        }
        return view;
    }

    if (containsStr(operationTitle, "Eliminación")) {
        view.title = "Eliminación en ABB / AVL";
        view.complexity = "O(h) · O(log n) en AVL";
        addLine(view.lines, "buscar nodo objetivo por clave");
        addLine(view.lines, "caso 1 (hoja): liberar nodo");
        addLine(view.lines, "caso 2 (1 hijo): padre adopta hijo");
        addLine(view.lines, "caso 3 (2 hijos): sucesor o predecesor");
        addLine(view.lines, "actualizarAltura y rebalancear(AVL)");
        if (step->kind == StepKind::CompareKey) {
            view.activeLine = 0;
        } else if (step->kind == StepKind::MarkForRemoval) {
            view.activeLine = 3;
        } else {
            view.activeLine = 4;
        }
        return view;
    }

    if (containsStr(operationTitle, "Pre-orden") || containsStr(operationTitle, "In-orden") ||
        containsStr(operationTitle, "Post-orden")) {
        view.title = operationTitle;
        view.complexity = "Tiempo O(n) · Espacio O(h)";
        if (containsStr(operationTitle, "Pre-orden")) {
            addLine(view.lines, "visitar(nodo)");
            addLine(view.lines, "preOrden(nodo.izq)");
            addLine(view.lines, "preOrden(nodo.der)");
            view.activeLine = 0;
        } else if (containsStr(operationTitle, "In-orden")) {
            addLine(view.lines, "inOrden(nodo.izq)");
            addLine(view.lines, "visitar(nodo)");
            addLine(view.lines, "inOrden(nodo.der)");
            view.activeLine = 1;
        } else {
            addLine(view.lines, "postOrden(nodo.izq)");
            addLine(view.lines, "postOrden(nodo.der)");
            addLine(view.lines, "visitar(nodo)");
            view.activeLine = 2;
        }
        return view;
    }

    if (containsStr(operationTitle, "LCA") || containsStr(operationTitle, "Ruta")) {
        view.title = "Ancestro Común Más Bajo (LCA)";
        view.complexity = "O(h) · O(log n) en AVL";
        addLine(view.lines, "si A < nodo y B < nodo -> ir izq");
        addLine(view.lines, "si A > nodo y B > nodo -> ir der");
        addLine(view.lines, "sino -> nodo es el LCA");
        addLine(view.lines, "unir camino(A -> LCA) + (LCA -> B)");
        view.activeLine = (step->kind == StepKind::HighlightFound) ? 2 : 3;
        return view;
    }

    // Insercion / Balanceo por defecto
    view.title = operationTitle.empty() ? "Inserción ABB / AVL" : operationTitle;
    view.complexity = "O(h) · O(log n) en AVL";
    addLine(view.lines, "si nodo == nulo -> crear(clave)");
    addLine(view.lines, "si clave == nodo.clave -> rechazar");
    addLine(view.lines, "descender izq (<) o der (>)");
    addLine(view.lines, "actualizarAltura(nodo)");
    addLine(view.lines, "si modo AVL -> rebalancear(nodo)");
    switch (step->kind) {
    case StepKind::InsertNode:
        view.activeLine = 0;
        break;
    case StepKind::HighlightFound:
        view.activeLine = 1;
        break;
    case StepKind::CompareKey:
        view.activeLine = 2;
        break;
    case StepKind::BalanceTree:
        view.activeLine = 4;
        break;
    default:
        view.activeLine = 3;
        break;
    }
    return view;
}

} // namespace arboris
