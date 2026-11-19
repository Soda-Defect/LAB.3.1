#pragma once
#include "UnqPtr.h"

template <class T> struct Node {
    T value;
    UnqPtr<Node<T>> left, right;
    explicit Node(const T &v = T{}) : value(v) {}
};
