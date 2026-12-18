#ifndef DYNAMICARRAY_H
#define DYNAMICARRAY_H

#include <algorithm>
#include <climits>
#include <iostream>
#include <utility>
#include <type_traits>
#include "common/Exceptions.h"
#include "smart_pointer/UnqPtr.h"

template<class T>
class DynamicArray{
private:
    UnqPtr<T[]> data;
    int size = 0;
    int capacity = 0;

    void Reallocate(int newCapacity);
    void GrowIfFull();
    void RemoveLast();
public:
    DynamicArray();
    DynamicArray(T *items, int count);
    explicit DynamicArray(int count);
    DynamicArray(int count, T defaultValue);
    DynamicArray(const DynamicArray<T> &other);
    DynamicArray(DynamicArray<T> &&other) noexcept;

    DynamicArray<T> &operator=(const DynamicArray<T> &other);
    DynamicArray &operator=(DynamicArray<T> &&other) noexcept;

    T Get(int index) const;
    int GetSize() const;

    void Set(int idx, const T& value);
    void Resize(int new_size);
    void Reserve(int minCapacity);

    T &At(int pos);
    const T &At(int pos) const;
    T &operator[](int index);
    const T &operator[](int index) const;

    T *begin() noexcept { return data.Get(); }
    const T *begin() const noexcept { return data.Get(); }
    T *end() noexcept { return size ? begin() + size : begin(); }
    const T *end() const noexcept { return size ? begin() + size : begin(); }
    bool is_empty() const;
    T &Back();
    const T &Back() const;

    void push_back(T value);
    T pop_back();
    void erase(int idx);
    bool insert(int idx, T value);
    void clear();
    void printDynamicArray() const;

};

template <typename T>
DynamicArray<T>::DynamicArray() = default;

template <typename T>
DynamicArray<T>::DynamicArray(T *items, int count) {
    if (count < 0)
        throw SizeException("Количество не может быть отрицательным");
    if (count && !items)
        throw InvalidArgumentException("Для непустого массива нужны исходные данные");
    Resize(count);
    if (size > 0)
        std::copy_n(items, size, data.Get());
}

template <typename T>
DynamicArray<T>::DynamicArray(int count) {
    if (count < 0)
        throw SizeException("Размер массива не может быть отрицательным");
    Resize(count);
}

template <typename T>
DynamicArray<T>::DynamicArray(int count, T defaultValue) : DynamicArray(count) {
    if (size > 0)
        std::fill_n(data.Get(), size, defaultValue);
}

template <typename T>
DynamicArray<T>::DynamicArray(const DynamicArray<T> &other) : DynamicArray(other.size) {
    if (size > 0)
        std::copy_n(other.data.Get(), size, data.Get());
}

template <typename T>
DynamicArray<T>::DynamicArray(DynamicArray<T> &&other) noexcept
    : data(std::move(other.data)), size(std::exchange(other.size, 0)),
      capacity(std::exchange(other.capacity, 0)) {}

template <typename T>
DynamicArray<T> &DynamicArray<T>::operator=(const DynamicArray<T> &other) {
    if (this != &other)
        *this = DynamicArray(other);
    return *this;
}

template <typename T>
DynamicArray<T> &DynamicArray<T>::operator=(DynamicArray<T> &&other) noexcept {
    if (this != &other) {
        data = std::move(other.data);
        size = std::exchange(other.size, 0);
        capacity = std::exchange(other.capacity, 0);
    }
    return *this;
}

template <typename T>
T &DynamicArray<T>::At(int pos) {
    if (pos < 0 || pos >= size)
        throw IndexOutOFBoundsException("Индекс вне границ массива");
    return data[pos];
}

template <typename T>
const T &DynamicArray<T>::At(int pos) const {
    if (pos < 0 || pos >= size)
        throw IndexOutOFBoundsException("Индекс вне границ массива");
    return data[pos];
}

template <typename T>
T DynamicArray<T>::Get(int index) const {
    return At(index);
}

template <typename T>
int DynamicArray<T>::GetSize() const {
    return size;
}

template <typename T>
void DynamicArray<T>::Set(int idx, const T& value) {
    At(idx) = value;
}

template <typename T>
void DynamicArray<T>::Reallocate(int newCapacity) {
    UnqPtr<T[]> newData;
    if (newCapacity > 0) {
        newData = make_unq<T[]>(newCapacity);
        const int copied = std::min(size, newCapacity);
        for (int i = 0; i < copied; ++i) {
            if constexpr (std::is_nothrow_move_assignable_v<T> || !std::is_copy_assignable_v<T>)
                newData[i] = std::move(data[i]);
            else
                newData[i] = data[i];
        }
    }
    data = std::move(newData);
    capacity = newCapacity;
}

template <typename T>
void DynamicArray<T>::Resize(int new_size) {
    if (new_size < 0)
        throw SizeException("Новый размер не может быть отрицательным");
    if (new_size != size) {
        Reallocate(new_size);
        size = new_size;
    }
}

template <typename T>
void DynamicArray<T>::Reserve(int minCapacity) {
    if (minCapacity < 0)
        throw SizeException("Вместимость не может быть отрицательной");
    if (minCapacity > capacity)
        Reallocate(minCapacity);
}

template <typename T>
void DynamicArray<T>::GrowIfFull() {
    if (size < capacity)
        return;
    if (capacity == INT_MAX)
        throw SizeException("Массив слишком большой");
    Reallocate(capacity == 0 ? 8 : (capacity > INT_MAX / 2 ? INT_MAX : capacity * 2));
}

template <typename T>
T &DynamicArray<T>::operator[](int index) {
    return At(index);
}

template <typename T>
const T &DynamicArray<T>::operator[](int index) const {
    return At(index);
}

template <typename T>
bool DynamicArray<T>::is_empty() const {
    return size == 0;
}

template <typename T>
T &DynamicArray<T>::Back() {
    return At(size - 1);
}

template <typename T>
const T &DynamicArray<T>::Back() const {
    return At(size - 1);
}

template <typename T>
bool DynamicArray<T>::insert(int idx, T value) {
    if (idx < 0 || idx > size)
        return false;
    GrowIfFull();
    auto *items = data.Get();
    std::move_backward(items + idx, items + size, items + size + 1);
    items[idx] = std::move(value);
    ++size;
    return true;
}

template <typename T>
void DynamicArray<T>::push_back(T value) {
    GrowIfFull();
    data[size] = std::move(value);
    ++size;
}

template <typename T>
void DynamicArray<T>::clear() {
    data.Reset();
    size = 0;
    capacity = 0;
}

template <typename T>
void DynamicArray<T>::RemoveLast() {
    data[size - 1] = T{};
    --size;
}

template <typename T>
void DynamicArray<T>::erase(int idx) {
    if (idx < 0 || idx >= size)
        return;
    auto *items = data.Get();
    std::move(items + idx + 1, items + size, items + idx);
    RemoveLast();
}

template <typename T>
T DynamicArray<T>::pop_back() {
    if (is_empty())
        throw IndexOutOFBoundsException("Нельзя извлечь элемент из пустого массива");
    T result = std::move(Back());
    RemoveLast();
    return result;
}

template <typename T>
void DynamicArray<T>::printDynamicArray() const {
    for (int i = 0; i < size; i++){
        std::cout << data[i] << " ";
    }
}

#endif
