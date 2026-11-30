#ifndef THREADEDTREE_H
#define THREADEDTREE_H

#include <algorithm>
#include <functional>
#include "containers/DynamicArray.h"
#include "Node.h"
#include "TreeInterfaces.h"

template <class K, class T, class Compare> class BinaryTree;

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

  private:
    template <class, class, class> friend class BinaryTree;

    static ThreadedTree FromNodes(const DynamicArray<const Node<K, T> *> &sourceNodes,
                                  TraversalOrder order) {
        const int count = sourceNodes.GetSize();
        ThreadedTree result;
        result.nodes.Resize(count);
        result.order = order;
        if (count == 0)
            return result;
        result.first = 0;
        result.last = count - 1;

        struct Address {
            const Node<K, T> *ptr = nullptr;
            int index = -1;
        };
        DynamicArray<Address> sorted(count);
        for (int i = 0; i < count; ++i)
            sorted[i] = {sourceNodes.At(i), i};
        const std::less<const Node<K, T> *> before;
        std::sort(&sorted[0], &sorted[0] + count,
                  [&](const Address &a, const Address &b) { return before(a.ptr, b.ptr); });
        auto indexOf = [&](const Node<K, T> *ptr) {
            int left = 0, right = count;
            while (left < right) {
                const int mid = left + (right - left) / 2;
                if (before(sorted.At(mid).ptr, ptr))
                    left = mid + 1;
                else
                    right = mid;
            }
            return sorted.At(left).index;
        };

        for (int i = 0; i < count; ++i) {
            const auto *node = sourceNodes.At(i);
            auto &link = result.nodes[i];
            link.key = node->key;
            link.value = node->value;
            link.previous = i - 1;
            link.next = i + 1 < count ? i + 1 : -1;
            link.leftIsThread = !node->left;
            link.rightIsThread = !node->right;
            link.left = link.leftIsThread ? link.previous : indexOf(node->left.Get());
            link.right = link.rightIsThread ? link.next : indexOf(node->right.Get());
        }
        return result;
    }
};

#endif
