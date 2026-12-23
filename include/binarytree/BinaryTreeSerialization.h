#ifndef BINARYTREESERIALIZATION_H
#define BINARYTREESERIALIZATION_H

#include <cctype>
#include <sstream>
#include "common/ValueCodec.h"

template <class K, class T, class Compare>
void BinaryTree<K, T, Compare>::ValidateReadTree() const {
    if (!ValidateSearch())
        throw ParseException(
            "Нарушен порядок дерева поиска или ключи повторяются"
        );
}

inline void Expect(const std::string &s, std::size_t &pos, char ch) {
    if (pos >= s.size() || s[pos] != ch)
        throw ParseException("Неожиданный символ в байтовой позиции " + std::to_string(pos));
    ++pos;
}

inline std::string ReadPayload(const std::string &s, std::size_t &pos) {
    if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos])))
        throw ParseException("Ожидалась длина значения");
    std::size_t size = 0;
    while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
        const unsigned digit = static_cast<unsigned>(s[pos++] - '0');
        if (size > s.size() / 10 || (size == s.size() / 10 && digit > s.size() % 10))
            throw ParseException("Длина значения слишком велика");
        size = size * 10 + digit;
    }
    Expect(s, pos, ':');
    if (size > s.size() - pos)
        throw ParseException("Значение записано не полностью");
    std::string result = s.substr(pos, size);
    pos += size;
    return result;
}

template <class K, class T, class Compare>
std::string BinaryTree<K, T, Compare>::ToString(const std::string &format) const {
    const TreeFormat f(format);
    if (!root_)
        return "#";
    std::string result;
    LinkedList<std::pair<const Node<K, T> &, int>> stack;
    stack.push_back({*root_, 0});
    while (!stack.IsEmpty()) {
        auto [node, group] = stack.pop_back();
        if (group > 0)
            result += f.close[group - 1];
        for (; group < 3; ++group) {
            result += f.open[group];
            if (f.token[group] == 'K') {
                const auto payload = ValueCodec<Entry>::Encode({node.key, node.value});
                result += std::to_string(payload.size()) + ":" + payload;
            } else {
                const auto &child = f.token[group] == 'L' ? node.left : node.right;
                if (child) {
                    stack.push_back({node, group + 1});
                    stack.push_back({*child, 0});
                    break;
                }
                result += '#';
            }
            result += f.close[group];
        }
    }
    return result;
}

template <class K, class T, class Compare>
std::string BinaryTree<K, T, Compare>::ToString(TraversalOrder order) const {
    return ToString(TreeFormat::ForOrder(order));
}

template <class K, class T, class Compare>
BinaryTree<K, T, Compare> BinaryTree<K, T, Compare>::FromString(
    const std::string &s, const std::string &format, Compare compare) {
    const TreeFormat f(format);
    BinaryTree tree(compare);
    if (s.empty())
        throw ParseException("Дерево записано не полностью");
    if (s == "#")
        return tree;
    if (s[0] == '#')
        throw ParseException("Лишние символы после дерева");

    tree.root_ = make_unq<Node<K, T>>();
    ++tree.countNodes;
    LinkedList<std::pair<Node<K, T> &, int>> stack;
    stack.push_back({*tree.root_, 0});
    std::size_t pos = 0;
    while (!stack.IsEmpty()) {
        auto [node, group] = stack.pop_back();
        if (group > 0)
            Expect(s, pos, f.close[group - 1]);
        for (; group < 3; ++group) {
            Expect(s, pos, f.open[group]);
            if (f.token[group] == 'K') {
                const auto entry = ValueCodec<Entry>::Decode(ReadPayload(s, pos));
                node.key = entry.key;
                node.value = entry.value;
            } else {
                if (pos >= s.size())
                    throw ParseException("Дерево записано не полностью");
                if (s[pos] == '#') {
                    ++pos;
                } else {
                    auto &child = f.token[group] == 'L' ? node.left : node.right;
                    child = make_unq<Node<K, T>>();
                    ++tree.countNodes;
                    stack.push_back({node, group + 1});
                    stack.push_back({*child, 0});
                    break;
                }
            }
            Expect(s, pos, f.close[group]);
        }
    }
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
    std::string out = "BT_PAIRS 2 " + std::to_string(countNodes) + "\n";
    if (!root_)
        return out;
    struct Item {
        const Node<K, T> *n = nullptr;
        int parent = -1;
        char side = 'K';
    };
    DynamicArray<Item> queue(countNodes);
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
    std::istringstream input(s);
    std::string magic;
    int version, count;
    if (!(input >> magic >> version >> count) || magic != "BT_PAIRS" || version != 2 || count < 0 ||
        static_cast<std::size_t>(count) > s.size())
        throw ParseException("Некорректный заголовок списка «узел–родитель»");
    if (input.get() != '\n')
        throw ParseException("После заголовка ожидался перевод строки");
    struct Record {
        Entry entry{};
        int left = -1, right = -1;
        bool seen = false;
    };
    DynamicArray<Record> records(count);
    int root = -1;
    for (int i = 0; i < count; ++i) {
        int id, parent;
        char side;
        if (!(input >> id >> parent >> side) || id < 0 || id >= count || records[id].seen ||
            parent < -1 || parent >= count || parent == id)
            throw ParseException("Некорректный или повторяющийся номер узла");
        if (input.get() != ' ')
            throw ParseException("Перед значением ожидался пробел");
        auto position = input.tellg();
        if (position < 0)
            throw ParseException("Отсутствует значение узла");
        std::size_t pos = static_cast<std::size_t>(position);
        records[id].entry = ValueCodec<Entry>::Decode(ReadPayload(s, pos));
        Expect(s, pos, '\n');
        input.seekg(static_cast<std::streamoff>(pos));
        records[id].seen = true;
        if (parent == -1) {
            if (root != -1 || side != 'K')
                throw ParseException("Должен быть ровно один корень");
            root = id;
        } else {
            if (side != 'L' && side != 'R')
                throw ParseException("Некорректная сторона потомка");
            auto &target = side == 'L' ? records[parent].left : records[parent].right;
            if (target != -1)
                throw ParseException("Два потомка занимают одну позицию");
            target = id;
        }
    }
    if (input.peek() != std::char_traits<char>::eof())
        throw ParseException("Лишние данные после списка родителей");
    if (count == 0)
        return BinaryTree(compare);
    if (root == -1)
        throw ParseException("Корень отсутствует");
    BinaryTree tree(compare);
    LinkedList<std::pair<int, UnqPtr<Node<K, T>> &>> stack;
    stack.push_back({root, tree.root_});
    while (!stack.IsEmpty()) {
        auto [id, slot] = stack.pop_back();
        const auto &r = records[id];
        slot = make_unq<Node<K, T>>(r.entry.key, r.entry.value);
        ++tree.countNodes;
        if (r.right != -1)
            stack.push_back({r.right, slot->right});
        if (r.left != -1)
            stack.push_back({r.left, slot->left});
    }
    if (tree.countNodes != count)
        throw ParseException("Список родителей несвязен или содержит цикл");
    tree.ValidateReadTree();
    return tree;
}

#endif