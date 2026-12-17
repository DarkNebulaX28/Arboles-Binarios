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

    EXPECT_TRUE(tree.remove(40));
    EXPECT_TRUE(tree.remove(60));
    EXPECT_TRUE(tree.remove(75));
    EXPECT_TRUE(tree.remove(90));
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.size(), 0U);
    EXPECT_EQ(tree.height(), 0);
}

} // namespace
