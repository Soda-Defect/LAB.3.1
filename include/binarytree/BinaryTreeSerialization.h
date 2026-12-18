#ifndef BINARYTREESERIALIZATION_H
#define BINARYTREESERIALIZATION_H

#include "containers/LinkedList.h"
#include <charconv>
#include "common/ValueCodec.h"

template <class K, class T, class Compare>
void BinaryTree<K, T, Compare>::ValidateReadTree() const {
    if (!ValidateSearch())
        throw ParseException("Нарушен порядок дерева поиска или ключи повторяются");
}

namespace tree_detail {

inline int ReadNumber(const std::string &text, std::size_t &pos, char separator) {
    int value;
    const auto parsed = std::from_chars(text.data() + pos, text.data() + text.size(), value);
    if (parsed.ec != std::errc{})
        throw ParseException("Ожидалось целое число в списке родителей");
    pos = static_cast<std::size_t>(parsed.ptr - text.data());
    Expect(text, pos, separator);
    return value;
}

template <class N, class Subtree, class Payload, class Delimiter>
void ProcessFormat(N *root, const TreeFormat &format, Subtree subtree,
                   Payload payload, Delimiter delimiter) {
    LinkedList<std::pair<N *, char>> pending;
    pending.push_back({root, 'T'});
    while (!pending.IsEmpty()) {
        auto [node, token] = pending.pop_back();
        if (token == 'K') {
            payload(node);
        } else if (token == 'L' || token == 'R' || token == 'T') {
            auto current = subtree(node, token);
            if (!current)
                continue;
            for (int i = 2; i >= 0; --i) {
                pending.push_back({nullptr, format.close[i]});
                pending.push_back({current, format.token[i]});
                pending.push_back({nullptr, format.open[i]});
            }
        } else {
            delimiter(token);
        }
    }
}

}

template <class K, class T, class Compare>
std::string BinaryTree<K, T, Compare>::ToString(const std::string &format) const {
    std::string result;
    tree_detail::ProcessFormat(Root(), TreeFormat(format),
        [&](auto parent, char side) {
            auto node = side == 'T' ? parent :
                        side == 'L' ? parent->left.Get() : parent->right.Get();
            if (!node)
                result += '#';
            return node;
        },
        [&](auto node) {
            const auto payload = ValueCodec<Entry>::Encode({node->key, node->value});
            result += std::to_string(payload.size()) + ":" + payload;
        },
        [&](char ch) { result += ch; });
    return result;
}

template <class K, class T, class Compare>
std::string BinaryTree<K, T, Compare>::ToString(TraversalOrder order) const {
    return ToString(TreeFormat::ForOrder(order));
}

template <class K, class T, class Compare>
BinaryTree<K, T, Compare> BinaryTree<K, T, Compare>::FromString(
    const std::string &s, const std::string &format, Compare compare) {
    BinaryTree tree(compare);
    std::size_t pos = 0;
    tree_detail::ProcessFormat(tree.root_.Get(), TreeFormat(format),
        [&](auto parent, char side) -> Node<K, T> * {
            if (pos >= s.size())
                throw ParseException("Дерево записано не полностью");
            if (s[pos] == '#') {
                ++pos;
                return nullptr;
            }
            tree.CheckGrowth();
            ++tree.count_;
            return tree.Attach(parent, side, make_unq<Node<K, T>>());
        },
        [&](auto node) {
            auto entry = ValueCodec<Entry>::Decode(tree_detail::ReadPayload(s, pos));
            node->key = std::move(entry.key);
            node->value = std::move(entry.value);
        },
        [&](char ch) { tree_detail::Expect(s, pos, ch); });
    if (pos != s.size())
        throw ParseException("Лишние символы после дерева");
    tree.ValidateReadTree();
    return tree;
}

template <class K, class T, class Compare>
BinaryTree<K, T, Compare> BinaryTree<K, T, Compare>::FromString(
    const std::string &s, TraversalOrder order, Compare compare) {
    return FromString(s, TreeFormat::ForOrder(order), compare);
}

template <class K, class T, class Compare>
std::string BinaryTree<K, T, Compare>::ToParentList() const {
    std::string out = "BT_PAIRS 2 " + std::to_string(count_) + "\n";
    if (!root_)
        return out;
    struct Item {
        const Node<K, T> *n = nullptr;
        int parent = -1;
        char side = 'K';
    };
    DynamicArray<Item> queue(count_);
    queue[0] = {root_.Get(), -1, 'K'};
    int end = 1;
    for (int i = 0; i < end; ++i) {
        const auto item = queue.At(i);
        const auto value = ValueCodec<Entry>::Encode({item.n->key, item.n->value});
        out += std::to_string(i) + " " + std::to_string(item.parent) + " " + item.side + " " +
               std::to_string(value.size()) + ":" + value + "\n";
        if (item.n->left)
            queue[end++] = {item.n->left.Get(), i, 'L'};
        if (item.n->right)
            queue[end++] = {item.n->right.Get(), i, 'R'};
    }
    return out;
}

template <class K, class T, class Compare>
BinaryTree<K, T, Compare> BinaryTree<K, T, Compare>::FromParentList(
    const std::string &s, Compare compare) {
    if (s.compare(0, 11, "BT_PAIRS 2 ") != 0)
        throw ParseException("Ожидался список родителей версии 2");
    std::size_t pos = 11;
    const int count = tree_detail::ReadNumber(s, pos, '\n');
    if (count < 0 || static_cast<std::size_t>(count) > (s.size() - pos) / 9)
        throw ParseException("Некорректное число узлов");
    struct Record {
        Entry entry{};
        int left = -1, right = -1;
        bool seen = false;
        Node<K, T> *node = nullptr;
    };
    DynamicArray<Record> records(count);
    int root = -1;
    for (int i = 0; i < count; ++i) {
        const int id = tree_detail::ReadNumber(s, pos, ' ');
        const int parent = tree_detail::ReadNumber(s, pos, ' ');
        if (id < 0 || id >= count || records[id].seen || parent < -1 ||
            parent >= count || parent == id || pos >= s.size())
            throw ParseException("Некорректный или повторяющийся номер узла");
        const char side = s[pos++];
        tree_detail::Expect(s, pos, ' ');
        if (parent == -1) {
            if (root != -1 || side != 'K')
                throw ParseException("Должен быть ровно один корень");
            root = id;
        } else {
            if (side != 'L' && side != 'R')
                throw ParseException("Некорректная сторона потомка");
            auto &child = side == 'L' ? records[parent].left : records[parent].right;
            if (child != -1)
                throw ParseException("Два потомка занимают одну позицию");
            child = id;
        }
        records[id].seen = true;
        records[id].entry = ValueCodec<Entry>::Decode(tree_detail::ReadPayload(s, pos));
        tree_detail::Expect(s, pos, '\n');
    }
    if (pos != s.size())
        throw ParseException("Лишние данные после списка родителей");
    BinaryTree tree(compare);
    if (count == 0)
        return tree;
    if (root == -1)
        throw ParseException("Корень отсутствует");

    DynamicArray<int> queue(count);
    auto append = [&](int id, Node<K, T> *parent, char side) {
        if (id == -1)
            return;
        auto &record = records[id];
        const auto &entry = record.entry;
        record.node = tree.Attach(parent, side, make_unq<Node<K, T>>(entry.key, entry.value));
        queue[tree.count_++] = id;
    };
    append(root, nullptr, 'K');
    for (int i = 0; i < tree.count_; ++i) {
        const auto &record = records[queue[i]];
        append(record.left, record.node, 'L');
        append(record.right, record.node, 'R');
    }
    if (tree.count_ != count)
        throw ParseException("Список родителей несвязен или содержит цикл");
    tree.ValidateReadTree();
    return tree;
}

#endif
