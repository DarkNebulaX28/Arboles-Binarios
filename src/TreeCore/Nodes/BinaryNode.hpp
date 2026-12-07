#ifndef ARBORIS_BINARY_NODE_HPP
#define ARBORIS_BINARY_NODE_HPP

#include <cstddef>

namespace arboris {

/// Nodo basico de un arbol binario de busqueda / AVL con memoria gestionada manualmente.
struct BinaryNode {
    int key = 0;
    int height = 1;
    BinaryNode* left = nullptr;
    BinaryNode* right = nullptr;

    explicit BinaryNode(int nodeKey) noexcept : key(nodeKey) {}
};

/// Retorna la altura del nodo (0 si es nullptr, 1 si es hoja).
int nodeHeight(const BinaryNode* node) noexcept;

/// Retorna el Factor de Equilibrio: FE(n) = altura(izq) - altura(der).
int balanceFactor(const BinaryNode* node) noexcept;

/// Recalcula la altura del nodo a partir de sus hijos inmediatos.
void updateHeight(BinaryNode* node) noexcept;

/// Indica si un nodo cumple el invariante AVL: -1 <= FE <= 1.
bool isNodeBalanced(const BinaryNode* node) noexcept;

/// Verifica recursivamente si todo el subarbol cumple el invariante AVL.
bool isSubtreeBalanced(const BinaryNode* node) noexcept;

/// Cuenta el total de nodos en el subarbol.
std::size_t countSubtreeNodes(const BinaryNode* node) noexcept;

/// Libera recursivamente en post-orden todos los nodos del subarbol y deja root en nullptr.
void destroySubtree(BinaryNode*& root) noexcept;

/// Crea una copia profunda independiente del subarbol.
BinaryNode* cloneSubtree(const BinaryNode* root);

} // namespace arboris

#endif // ARBORIS_BINARY_NODE_HPP
