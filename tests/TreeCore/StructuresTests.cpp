#include "TreeCore/Structures/DynamicArray.hpp"
#include "TreeCore/Structures/LinkedQueue.hpp"
#include "TreeCore/Structures/LinkedStack.hpp"

#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

using arboris::DynamicArray;
using arboris::LinkedQueue;
using arboris::LinkedStack;

TEST(DynamicArrayTests, TC25_EmptyAndGrowthAndAccess) {
    DynamicArray<int> arr;
    EXPECT_TRUE(arr.isEmpty());
    EXPECT_EQ(arr.size(), 0U);
    EXPECT_EQ(arr.capacity(), 0U);
    EXPECT_THROW(arr.at(0), std::out_of_range);
    EXPECT_THROW(arr.front(), std::out_of_range);
    EXPECT_THROW(arr.back(), std::out_of_range);
    EXPECT_THROW(arr.popBack(), std::out_of_range);

    constexpr int kTotal = 1000;
    for (int i = 0; i < kTotal; ++i) {
        arr.pushBack(i * 3);
    }

    EXPECT_FALSE(arr.isEmpty());
    EXPECT_EQ(arr.size(), static_cast<std::size_t>(kTotal));
    EXPECT_GE(arr.capacity(), static_cast<std::size_t>(kTotal));
    EXPECT_EQ(arr.front(), 0);
    EXPECT_EQ(arr.back(), (kTotal - 1) * 3);

    for (int i = 0; i < kTotal; ++i) {
        EXPECT_EQ(arr[static_cast<std::size_t>(i)], i * 3);
        EXPECT_EQ(arr.at(static_cast<std::size_t>(i)), i * 3);
    }
    EXPECT_THROW(arr.at(static_cast<std::size_t>(kTotal)), std::out_of_range);

    arr.popBack();
    EXPECT_EQ(arr.size(), static_cast<std::size_t>(kTotal - 1));
    EXPECT_EQ(arr.back(), (kTotal - 2) * 3);
}

TEST(DynamicArrayTests, TC25_CopyMoveAndRangeIteration) {
    DynamicArray<std::string> original;
    original.pushBack("raiz");
    original.pushBack("izquierda");
    original.pushBack("derecha");

    DynamicArray<std::string> copied(original);
    copied[1] = "modificado";
    EXPECT_EQ(original[1], "izquierda");
    EXPECT_EQ(copied[1], "modificado");

    // Autoasignacion segura
    copied = *&copied;
    EXPECT_EQ(copied.size(), 3U);
    EXPECT_EQ(copied[1], "modificado");

    DynamicArray<std::string> moved(std::move(copied));
    EXPECT_EQ(moved.size(), 3U);
    EXPECT_TRUE(copied.isEmpty());
    EXPECT_EQ(copied.data(), nullptr);

    std::string concatenated;
    for (const std::string& item : moved) {
        concatenated += item + "|";
    }
    EXPECT_EQ(concatenated, "raiz|modificado|derecha|");

    moved.clear();
    EXPECT_TRUE(moved.isEmpty());
    moved.reserve(64);
    EXPECT_GE(moved.capacity(), 64U);
}

TEST(LinkedQueueTests, TC26_FIFOOrderAndRuleOfFive) {
    LinkedQueue<int> queue;
    EXPECT_TRUE(queue.isEmpty());
    EXPECT_EQ(queue.size(), 0U);
    EXPECT_THROW(queue.peek(), std::out_of_range);
    EXPECT_THROW(queue.dequeue(), std::out_of_range);

    queue.enqueue(10);
    queue.enqueue(20);
    queue.enqueue(30);
    EXPECT_EQ(queue.size(), 3U);
    EXPECT_EQ(queue.peek(), 10);

    EXPECT_EQ(queue.dequeue(), 10);
    queue.enqueue(40);
    EXPECT_EQ(queue.dequeue(), 20);

    DynamicArray<int> snapshot = queue.toArray();
    ASSERT_EQ(snapshot.size(), 2U);
    EXPECT_EQ(snapshot[0], 30);
    EXPECT_EQ(snapshot[1], 40);

    LinkedQueue<int> copied(queue);
    EXPECT_EQ(copied.dequeue(), 30);
    EXPECT_EQ(queue.peek(), 30);

    LinkedQueue<int> moved(std::move(queue));
    EXPECT_TRUE(queue.isEmpty());
    EXPECT_EQ(moved.dequeue(), 30);
    EXPECT_EQ(moved.dequeue(), 40);
    EXPECT_TRUE(moved.isEmpty());

    // Reuso tras vaciado completo
    moved.enqueue(99);
    EXPECT_EQ(moved.size(), 1U);
    EXPECT_EQ(moved.peek(), 99);
}

TEST(LinkedStackTests, TC27_LIFOOrderAndRuleOfFive) {
    LinkedStack<int> stack;
    EXPECT_TRUE(stack.isEmpty());
    EXPECT_EQ(stack.size(), 0U);
    EXPECT_THROW(stack.peek(), std::out_of_range);
    EXPECT_THROW(stack.pop(), std::out_of_range);

    stack.push(10);
    stack.push(20);
    stack.push(30);
    EXPECT_EQ(stack.size(), 3U);
    EXPECT_EQ(stack.peek(), 30);

    // Copia profunda debe preservar el orden exacto tope -> base
    LinkedStack<int> copied(stack);
    DynamicArray<int> copiedSnapshot = copied.toArray();
    ASSERT_EQ(copiedSnapshot.size(), 3U);
    EXPECT_EQ(copiedSnapshot[0], 30);
    EXPECT_EQ(copiedSnapshot[1], 20);
    EXPECT_EQ(copiedSnapshot[2], 10);

    EXPECT_EQ(copied.pop(), 30);
    EXPECT_EQ(stack.peek(), 30);

    EXPECT_EQ(stack.pop(), 30);
    stack.push(40);
    EXPECT_EQ(stack.pop(), 40);
    EXPECT_EQ(stack.pop(), 20);
    EXPECT_EQ(stack.pop(), 10);
    EXPECT_TRUE(stack.isEmpty());

    stack.push(7);
    LinkedStack<int> moved(std::move(stack));
    EXPECT_TRUE(stack.isEmpty());
    EXPECT_EQ(moved.pop(), 7);
    EXPECT_TRUE(moved.isEmpty());
}

} // namespace
