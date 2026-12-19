#ifndef THREADEDTREE_H
#define THREADEDTREE_H

#include <algorithm>
#include <functional>
#include "containers/DynamicArray.h"
#include "Node.h"
#include "common/KeyValue.h"
#include "TraversalOrder.h"

template <class K, class T, class Compare> class BinaryTree;

enum class ThreadMove { LeftChild, RightChild, RightThread, Parent };

template <class K, class T> struct ThreadLink {
    K key{};
    T value{};
    int left = -1, right = -1, parent = -1;
    bool leftIsThread = true, rightIsThread = true;
};
template <class K, class T> struct ThreadedTree {
    DynamicArray<ThreadLink<K, T>> nodes;
    int first = -1, last = -1;
    TraversalOrder order = TraversalOrder::KLR;

    template <class Visit, class Transition>
    void Traverse(Visit visit, Transition transition) const {
        const auto tokens = OrderTokens(order);
        const int count = nodes.GetSize();
        long long transitionsLeft = 3LL * count;
        const auto follow = [&](int from, int to, ThreadMove move) {
            if (to == -1)
                return;
            LinkAt(to);
            if (transitionsLeft-- == 0)
                throw OperationException("Обнаружен цикл в прошивке");
            transition(from, to, move);
        };
        int index = first;
        for (int i = 0; i < count; ++i) {
            visit(index, LinkAt(index));
            index = Next(index, tokens, follow);
        }
        if (index != -1)
            throw OperationException("Обнаружен цикл в прошивке");
    }

    DynamicArray<KeyValue<K, T>> Entries() const {
        DynamicArray<KeyValue<K, T>> result(nodes.GetSize());
        int position = 0;
        Traverse([&](int, const auto &link) { result[position++] = {link.key, link.value}; },
                 [](int, int, ThreadMove) {});
        return result;
    }
    DynamicArray<T> Values() const {
        DynamicArray<T> result(nodes.GetSize());
        int position = 0;
        Traverse([&](int, const auto &link) { result[position++] = link.value; },
                 [](int, int, ThreadMove) {});
        return result;
    }

  private:
    template <class, class, class> friend class BinaryTree;

    const ThreadLink<K, T> &LinkAt(int index) const {
        if (index < 0 || index >= nodes.GetSize())
            throw OperationException("Нарушена связь прошивки");
        return nodes.At(index);
    }

    static int Child(const ThreadLink<K, T> &link, char side) {
        if (side == 'L')
            return link.leftIsThread ? -1 : link.left;
        return link.rightIsThread ? -1 : link.right;
    }

    static ThreadMove ChildMove(char side) {
        return side == 'L' ? ThreadMove::LeftChild : ThreadMove::RightChild;
    }

    template <class Follow>
    int FirstInSubtree(int index, const std::string &tokens, const Follow &follow) const {
        while (true) {
            const auto &link = LinkAt(index);
            for (char token : tokens) {
                if (token == 'K')
                    return index;
                const int child = Child(link, token);
                if (child != -1) {
                    follow(index, child, ChildMove(token));
                    index = child;
                    break;
                }
            }
        }
    }

    template <class Follow>
    int Next(int index, const std::string &tokens, const Follow &follow) const {
        const auto &current = LinkAt(index);
        if (current.rightIsThread) {
            follow(index, current.right, ThreadMove::RightThread);
            return current.right;
        }

        char completed = 'K';
        while (true) {
            const auto &link = LinkAt(index);
            for (auto i = tokens.find(completed) + 1; i < tokens.size(); ++i) {
                const char token = tokens[i];
                if (token == 'K')
                    return index;
                const int child = Child(link, token);
                if (child != -1) {
                    follow(index, child, ChildMove(token));
                    return FirstInSubtree(child, tokens, follow);
                }
            }
            const int parent = link.parent;
            if (parent == -1)
                return -1;
            const auto &parentLink = LinkAt(parent);
            completed = Child(parentLink, 'L') == index ? 'L' : 'R';
            follow(index, parent, ThreadMove::Parent);
            index = parent;
        }
    }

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
            link.leftIsThread = !node->left;
            link.rightIsThread = !node->right;
            link.left = link.leftIsThread ? i - 1 : indexOf(node->left.Get());
            link.right = link.rightIsThread ? (i + 1 < count ? i + 1 : -1)
                                            : indexOf(node->right.Get());
            if (!link.leftIsThread)
                result.nodes[link.left].parent = i;
            if (!link.rightIsThread)
                result.nodes[link.right].parent = i;
        }
        return result;
    }
};

#endif
