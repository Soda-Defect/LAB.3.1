#pragma once
#include "DynamicArray.h"
#include "TreeInterfaces.h"

template <class T> struct ThreadLink {
    T value{};
    int left = -1, right = -1, previous = -1, next = -1;
    bool leftIsThread = true, rightIsThread = true;
};
template <class T> struct ThreadedTree {
    DynamicArray<ThreadLink<T>> nodes;
    int first = -1, last = -1;
    TraversalOrder order = TraversalOrder::KLR;
    DynamicArray<T> Values() const {
        DynamicArray<T> result(nodes.GetSize());
        int index = first;
        for (int i = 0; i < result.GetSize(); ++i) {
            if (index < 0 || index >= nodes.GetSize())
                throw OperationException("Нарушена связь прошивки");
            result[i] = nodes.At(index).value;
            index = nodes.At(index).next;
        }
        if (index != -1)
            throw OperationException("Обнаружен цикл в прошивке");
        return result;
    }
};
