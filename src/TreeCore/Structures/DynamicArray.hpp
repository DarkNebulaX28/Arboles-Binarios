#ifndef ARBORIS_DYNAMIC_ARRAY_HPP
#define ARBORIS_DYNAMIC_ARRAY_HPP

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace arboris {

/// Arreglo dinamico contiguo implementado manualmente con crecimiento geometrico (Regla de los 5).
template <typename T>
class DynamicArray {
public:
    DynamicArray() noexcept = default;

    explicit DynamicArray(std::size_t initialCapacity)
        : data_(initialCapacity > 0 ? new T[initialCapacity]() : nullptr),
          size_(0),
          capacity_(initialCapacity) {}

    ~DynamicArray() {
        delete[] data_;
    }

    DynamicArray(const DynamicArray& other)
        : data_(other.capacity_ > 0 ? new T[other.capacity_]() : nullptr),
          size_(other.size_),
          capacity_(other.capacity_) {
        for (std::size_t i = 0; i < size_; ++i) {
            data_[i] = other.data_[i];
        }
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) {
            return *this;
        }
        DynamicArray copy(other);
        swap(copy);
        return *this;
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_),
          size_(other.size_),
          capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
        return *this;
    }

    void pushBack(const T& value) {
        ensureCapacityForOneMore();
        data_[size_] = value;
        ++size_;
    }

    void pushBack(T&& value) {
        ensureCapacityForOneMore();
        data_[size_] = std::move(value);
        ++size_;
    }

    void popBack() {
        if (size_ == 0) {
            throw std::out_of_range("No se puede eliminar de un DynamicArray vacio.");
        }
        --size_;
        data_[size_] = T();
    }

    void reserve(std::size_t newCapacity) {
        if (newCapacity <= capacity_) {
            return;
        }
        T* newBuffer = new T[newCapacity]();
        for (std::size_t i = 0; i < size_; ++i) {
            newBuffer[i] = std::move(data_[i]);
        }
        delete[] data_;
        data_ = newBuffer;
        capacity_ = newCapacity;
    }

    void clear() noexcept {
        for (std::size_t i = 0; i < size_; ++i) {
            data_[i] = T();
        }
        size_ = 0;
    }

    std::size_t size() const noexcept {
        return size_;
    }

    std::size_t capacity() const noexcept {
        return capacity_;
    }

    bool isEmpty() const noexcept {
        return size_ == 0;
    }

    T& operator[](std::size_t index) noexcept {
        return data_[index];
    }

    const T& operator[](std::size_t index) const noexcept {
        return data_[index];
    }

    T& at(std::size_t index) {
        if (index >= size_) {
            throw std::out_of_range("Indice fuera de rango en DynamicArray.");
        }
        return data_[index];
    }

    const T& at(std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("Indice fuera de rango en DynamicArray.");
        }
        return data_[index];
    }

    T& front() {
        if (size_ == 0) {
            throw std::out_of_range("DynamicArray vacio: no existe elemento frontal.");
        }
        return data_[0];
    }

    const T& front() const {
        if (size_ == 0) {
            throw std::out_of_range("DynamicArray vacio: no existe elemento frontal.");
        }
        return data_[0];
    }

    T& back() {
        if (size_ == 0) {
            throw std::out_of_range("DynamicArray vacio: no existe elemento final.");
        }
        return data_[size_ - 1];
    }

    const T& back() const {
        if (size_ == 0) {
            throw std::out_of_range("DynamicArray vacio: no existe elemento final.");
        }
        return data_[size_ - 1];
    }

    T* data() noexcept {
        return data_;
    }

    const T* data() const noexcept {
        return data_;
    }

    T* begin() noexcept {
        return data_;
    }

    T* end() noexcept {
        return data_ + size_;
    }

    const T* begin() const noexcept {
        return data_;
    }

    const T* end() const noexcept {
        return data_ + size_;
    }

    void swap(DynamicArray& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

private:
    void ensureCapacityForOneMore() {
        if (size_ < capacity_) {
            return;
        }
        const std::size_t nextCapacity = (capacity_ == 0) ? 1 : (capacity_ * 2);
        reserve(nextCapacity);
    }

    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

} // namespace arboris

#endif // ARBORIS_DYNAMIC_ARRAY_HPP
