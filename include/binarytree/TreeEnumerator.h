#ifndef TREEENUMERATOR_H
#define TREEENUMERATOR_H

#include "containers/DynamicArray.h"
#include <utility>
#include "common/Exceptions.h"
#include "containers/IEnumerator.h"

template <class T> class TreeEnumerator : public IEnumerator<T> {
    DynamicArray<T> values_;
    int position_ = -1;

  public:
    explicit TreeEnumerator(DynamicArray<T> values) : values_(std::move(values)) {}
    bool MoveNext() override {
        if (position_ < values_.GetSize())
            ++position_;
        return position_ < values_.GetSize();
    }
    const T &Current() const override {
        if (position_ < 0 || position_ >= values_.GetSize())
            throw IndexOutOFBoundsException("Перечислитель не указывает на текущий элемент");
        return values_.At(position_);
    }
    void Reset() override {
        position_ = -1;
    }
};

#endif