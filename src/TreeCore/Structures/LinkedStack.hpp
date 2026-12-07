#ifndef ARBORIS_LINKED_STACK_HPP
#define ARBORIS_LINKED_STACK_HPP

#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace arboris {

/// Pila LIFO enlazada implementada manualmente (O(1) en push/pop, Regla de los 5).
template <typename T>
class LinkedStack {
public:
    LinkedStack() noexcept = default;

    ~LinkedStack() {
        clear();
    }

    LinkedStack(const LinkedStack& other) {
        if (other.top_ == nullptr) {
            return;
        }
        // Copiamos preservando el orden exacto de tope a base mediante enlace directo.
        top_ = new Node{other.top_->value, nullptr};
        Node* destTail = top_;
        Node* srcCurrent = other.top_->next;
        while (srcCurrent != nullptr) {
            destTail->next = new Node{srcCurrent->value, nullptr};
            destTail = destTail->next;
            srcCurrent = srcCurrent->next;
        }
        size_ = other.size_;
    }

    LinkedStack& operator=(const LinkedStack& other) {
        if (this == &other) {
            return *this;
        }
        LinkedStack copy(other);
        swap(copy);
        return *this;
    }

    LinkedStack(LinkedStack&& other) noexcept
        : top_(other.top_),
          size_(other.size_) {
        other.top_ = nullptr;
        other.size_ = 0;
    }

    LinkedStack& operator=(LinkedStack&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        clear();
        top_ = other.top_;
        size_ = other.size_;
        other.top_ = nullptr;
        other.size_ = 0;
        return *this;
    }

    void push(const T& value) {
        top_ = new Node{value, top_};
        ++size_;
    }

    void push(T&& value) {
        top_ = new Node{std::move(value), top_};
        ++size_;
    }

    T pop() {
        if (top_ == nullptr) {
            throw std::out_of_range("No se puede desapilar de una LinkedStack vacia.");
        }
        Node* removed = top_;
        T result = std::move(removed->value);
        top_ = top_->next;
        delete removed;
        --size_;
        return result;
    }

    T& peek() {
        if (top_ == nullptr) {
            throw std::out_of_range("LinkedStack vacia: no existe elemento en el tope.");
        }
        return top_->value;
    }

    const T& peek() const {
        if (top_ == nullptr) {
            throw std::out_of_range("LinkedStack vacia: no existe elemento en el tope.");
        }
        return top_->value;
    }

    bool isEmpty() const noexcept {
        return size_ == 0;
    }

    std::size_t size() const noexcept {
        return size_;
    }

    void clear() noexcept {
        while (top_ != nullptr) {
            Node* nextNode = top_->next;
            delete top_;
            top_ = nextNode;
        }
        size_ = 0;
    }

    /// Devuelve una instantanea ordenada desde el tope hasta la base (para trazas DFS).
    DynamicArray<T> toArray() const {
        DynamicArray<T> snapshot(size_);
        Node* current = top_;
        while (current != nullptr) {
            snapshot.pushBack(current->value);
            current = current->next;
        }
        return snapshot;
    }

    void swap(LinkedStack& other) noexcept {
        std::swap(top_, other.top_);
        std::swap(size_, other.size_);
    }

private:
    struct Node {
        T value;
        Node* next = nullptr;
    };

    Node* top_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace arboris

#endif // ARBORIS_LINKED_STACK_HPP
