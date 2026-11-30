#ifndef THREADEDTREE_H
#define THREADEDTREE_H

#include "DynamicArray.h"
#include "TreeInterfaces.h"

template <class K, class T> struct ThreadLink {
    K key{};
    T value{};
    int left = -1, right = -1, previous = -1, next = -1;
    bool leftIsThread = true, rightIsThread = true;
};
template <class K, class T> struct ThreadedTree {
    DynamicArray<ThreadLink<K, T>> nodes;
    int first = -1, last = -1;
    TraversalOrder order = TraversalOrder::KLR;
    DynamicArray<KeyValue<K, T>> Entries() const {
        DynamicArray<KeyValue<K, T>> result(nodes.GetSize());
        int index = first;
        for (int i = 0; i < result.GetSize(); ++i) {
            if (index < 0 || index >= nodes.GetSize())
                throw OperationException("Нарушена связь прошивки");
            result[i] = {nodes.At(index).key, nodes.At(index).value};
            index = nodes.At(index).next;
        }
        if (index != -1)
            throw OperationException("Обнаружен цикл в прошивке");
        return result;
    }
    DynamicArray<T> Values() const {
        const auto entries = Entries();
        DynamicArray<T> result(entries.GetSize());
        for (int i = 0; i < result.GetSize(); ++i)
            result[i] = entries.At(i).value;
        return result;
    }
};

#endif