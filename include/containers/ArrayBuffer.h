#ifndef ARRAYBUFFER
#define ARRAYBUFFER
#include <climits>
#include "DynamicArray.h"

template <class T> class ArrayBuffer {
    DynamicArray<T> storage_;
    int count_ = 0;

  public:
    int Size() const noexcept {
        return count_;
    }
    bool Empty() const noexcept {
        return count_ == 0;
    }
    void Reserve(int capacity) {
        if (capacity < 0)
            throw SizeException("Вместимость не может быть отрицательной");
        if (capacity > storage_.GetSize())
            storage_.Resize(capacity);
    }
    void Push(const T &item) {
        if (count_ == INT_MAX)
            throw SizeException("Массив слишком большой");
        if (count_ == storage_.GetSize()) {
            Reserve(count_ == 0 ? 8 : (count_ > INT_MAX / 2 ? INT_MAX : count_ * 2));
        }
        storage_[count_] = item;
        ++count_;
    }
    T Pop() {
        if (Empty())
            throw IndexOutOFBoundsException("Буфер пуст");
        T value = storage_[count_ - 1];
        storage_[count_ - 1] = T{};
        --count_;
        return value;
    }
    const T &operator[](int i) const {
        if (i < 0 || i >= count_)
            throw IndexOutOFBoundsException("Индекс за пределами буфера");
        return storage_.At(i);
    }
    T &operator[](int i) {
        return const_cast<T &>(static_cast<const ArrayBuffer &>(*this)[i]);
    }
    void Clear() {
        storage_.clear();
        count_ = 0;
    }
    DynamicArray<T> ToArray() const {
        DynamicArray<T> result(count_);
        for (int i = 0; i < count_; ++i)
            result[i] = storage_.At(i);
        return result;
    }
};

#endif