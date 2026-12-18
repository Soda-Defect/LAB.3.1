#ifndef BINARYTREEALGORITHMS_H
#define BINARYTREEALGORITHMS_H

#include <string>
#include <utility>
#include "Node.h"
#include "TreeFormat.h"
#include "common/KeyValue.h"
#include "containers/DynamicArray.h"

namespace tree_detail {

template <class K, class T>
int Destroy(UnqPtr<Node<K, T>> root) noexcept {
    int removed = 0;
    while (root) {
        if (root->left) {
            auto left = std::move(root->left);
            root->left = std::move(left->right);
            left->right = std::move(root);
            root = std::move(left);
        } else {
            auto old = std::move(root);
            root = std::move(old->right);
            ++removed;
        }
    }
    return removed;
}

template <class K, class T>
bool SameNodes(const Node<K, T> *a, const Node<K, T> *b) {
    using Observer = const Node<K, T> *;
    DynamicArray<std::pair<Observer, Observer>> stack;
    stack.push_back({a, b});
    while (!stack.is_empty()) {
        auto [first, second] = stack.pop_back();
        if (!first || !second) {
            if (first != second)
                return false;
            continue;
        }
        if (!(first->key == second->key) || !(first->value == second->value))
            return false;
        stack.push_back({first->right.Get(), second->right.Get()});
        stack.push_back({first->left.Get(), second->left.Get()});
    }
    return true;
}

template <class K, class T>
UnqPtr<Node<K, T>> BuildBalancedNodes(const DynamicArray<KeyValue<K, T>> &values,
                                      int begin, int end) {
    if (begin == end)
        return {};
    const int mid = begin + (end - begin) / 2;
    auto node = make_unq<Node<K, T>>(values[mid].key, values[mid].value);
    node->left = BuildBalancedNodes(values, begin, mid);
    node->right = BuildBalancedNodes(values, mid + 1, end);
    return node;
}

template <class N>
UnqPtr<N> Replacement(N *node) {
    if (!node->left)
        return std::move(node->right);
    if (!node->right)
        return std::move(node->left);
    if (!node->right->left) {
        auto successor = std::move(node->right);
        successor->left = std::move(node->left);
        return successor;
    }
    auto parent = node->right.Get();
    while (parent->left->left)
        parent = parent->left.Get();
    auto successor = std::move(parent->left);
    parent->left = std::move(successor->right);
    successor->left = std::move(node->left);
    successor->right = std::move(node->right);
    return successor;
}

template <class N, class Visit>
void Traverse(const N *root, TraversalOrder order, Visit visit) {
    const auto tokens = OrderTokens(order);
    const bool leftFirst = tokens.find('L') < tokens.find('R');
    const auto rootPosition = tokens.find('K');
    DynamicArray<const N *> stack;
    const N *current = root;
    const N *finished = nullptr;
    while (current || !stack.is_empty()) {
        if (current) {
            stack.push_back(current);
            if (rootPosition == 0)
                visit(current, stack.GetSize());
            current = leftFirst ? current->left.Get() : current->right.Get();
            continue;
        }
        const auto top = stack.Back();
        const auto second = leftFirst ? top->right.Get() : top->left.Get();
        if (!second || finished != second) {
            if (rootPosition == 1)
                visit(top, stack.GetSize());
            if (second) {
                current = second;
                continue;
            }
        }
        if (rootPosition == 2)
            visit(top, stack.GetSize());
        finished = stack.pop_back();
    }
}

template <class N>
void FollowPath(DynamicArray<N *> &nodes, const std::string &path) {
    if (!nodes[0])
        throw PathException("Дерево пусто");
    if (!path.empty() && path.front() == '/')
        nodes.Resize(1);
    const auto text = TreeFormat::Normalize(path);
    std::size_t start = 0;
    while (start < text.size()) {
        const auto end = text.find('/', start);
        const auto part = text.substr(start, end - start);
        if (part == "..") {
            if (nodes.GetSize() == 1)
                throw PathException("Нельзя перейти выше корня");
            nodes.pop_back();
        } else if (part != ".") {
            for (char step : part) {
                if (step != 'L' && step != 'R')
                    throw PathException("Допустимы Л, П (L, R), /, . и ..");
                auto current = nodes.Back();
                auto next = step == 'L' ? current->left.Get() : current->right.Get();
                if (!next)
                    throw PathException("Узел не существует");
                nodes.push_back(next);
            }
        }
        if (end == std::string::npos)
            break;
        start = end + 1;
    }
}

}

#endif
