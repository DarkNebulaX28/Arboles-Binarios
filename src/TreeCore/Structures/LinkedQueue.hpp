#ifndef ARBORIS_LINKED_QUEUE_HPP
#define ARBORIS_LINKED_QUEUE_HPP

#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace arboris {

/// Cola FIFO enlazada implementada manualmente (O(1) en enqueue/dequeue, Regla de los 5).
template <typename T>
class LinkedQueue {
public:
    LinkedQueue() noexcept = default;

    ~LinkedQueue() {
        clear();
    }

    LinkedQueue(const LinkedQueue& other) {
        Node* current = other.front_;
        while (current != nullptr) {
            enqueue(current->value);
            current = current->next;
        }
    }

    LinkedQueue& operator=(const LinkedQueue& other) {
        if (this == &other) {
            return *this;
        }
        LinkedQueue copy(other);
        swap(copy);
        return *this;
    }

    LinkedQueue(LinkedQueue&& other) noexcept
        : front_(other.front_),
          rear_(other.rear_),
          size_(other.size_) {
        other.front_ = nullptr;
        other.rear_ = nullptr;
        other.size_ = 0;
    }

    LinkedQueue& operator=(LinkedQueue&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        clear();
        front_ = other.front_;
        rear_ = other.rear_;
        size_ = other.size_;
        other.front_ = nullptr;
        other.rear_ = nullptr;
        other.size_ = 0;
        return *this;
    }

    void enqueue(const T& value) {
        Node* node = new Node{value, nullptr};
        appendNode(node);
    }

    void enqueue(T&& value) {
        Node* node = new Node{std::move(value), nullptr};
        appendNode(node);
    }

    T dequeue() {
        if (front_ == nullptr) {
            throw std::out_of_range("No se puede desencolar de una LinkedQueue vacia.");
        }
        Node* removed = front_;
        T result = std::move(removed->value);
        front_ = front_->next;
        if (front_ == nullptr) {
            rear_ = nullptr;
        }
        delete removed;
        --size_;
        return result;
    }

    T& peek() {
        if (front_ == nullptr) {
            throw std::out_of_range("LinkedQueue vacia: no existe elemento frontal.");
        }
        return front_->value;
    }

    const T& peek() const {
        if (front_ == nullptr) {
            throw std::out_of_range("LinkedQueue vacia: no existe elemento frontal.");
        }
        return front_->value;
    }

    bool isEmpty() const noexcept {
        return size_ == 0;
    }

    std::size_t size() const noexcept {
        return size_;
    }

    void clear() noexcept {
        while (front_ != nullptr) {
            Node* nextNode = front_->next;
            delete front_;
            front_ = nextNode;
        }
        rear_ = nullptr;
        size_ = 0;
    }

    /// Devuelve una instantanea ordenada desde el frente hasta el final (para trazas BFS).
    DynamicArray<T> toArray() const {
        DynamicArray<T> snapshot(size_);
        Node* current = front_;
        while (current != nullptr) {
            snapshot.pushBack(current->value);
            current = current->next;
        }
        return snapshot;
    }

    void swap(LinkedQueue& other) noexcept {
        std::swap(front_, other.front_);
        std::swap(rear_, other.rear_);
        std::swap(size_, other.size_);
    }

private:
    struct Node {
        T value;
        Node* next = nullptr;
    };

    void appendNode(Node* node) noexcept {
        if (rear_ == nullptr) {
            front_ = node;
            rear_ = node;
        } else {
            rear_->next = node;
            rear_ = node;
        }
        ++size_;
    }

    Node* front_ = nullptr;
    Node* rear_ = nullptr;
    std::size_t size_ = 0;
};

} // namespace arboris

#endif // ARBORIS_LINKED_QUEUE_HPP
