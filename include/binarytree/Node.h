#ifndef NODE_H
#define NODE_H

#include "smart_pointer/UnqPtr.h"

template <class K, class V> struct Node {
    K key;
    V value;
    UnqPtr<Node<K, V>> left, right;
    explicit Node(const K &k = K{}, const V &v = V{}) : key(k), value(v) {}
};

#endif