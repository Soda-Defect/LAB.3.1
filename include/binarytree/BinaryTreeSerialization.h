#ifndef BINARYTREESERIALIZATION_H
#define BINARYTREESERIALIZATION_H

#include <cctype>
#include <sstream>

template <class K, class T, class Compare>
void BinaryTree<K, T, Compare>::ValidateReadTree() const {
    const auto nodes = Nodes(TraversalOrder::LKR);
    const auto keyAt = [&](int i) -> const K & { return nodes.At(i)->key; };
    if (HasDuplicateKeys(nodes.GetSize(), keyAt))
        throw ParseException("Ключ уже существует");
    if (search_)
        for (int i = 1; i < nodes.GetSize(); ++i)
            if (!less_(keyAt(i - 1), keyAt(i)))
                throw ParseException("Прочитанные данные нарушают порядок дерева поиска");
}

template <class K, class T, class Compare>
void BinaryTree<K, T, Compare>::Expect(const std::string &s, std::size_t &pos, char ch) {
    if (pos >= s.size() || s[pos] != ch)
        throw ParseException("Неожиданный символ в байтовой позиции " + std::to_string(pos));
    ++pos;
}

template <class K, class T, class Compare>
std::string BinaryTree<K, T, Compare>::ReadPayload(const std::string &s, std::size_t &pos) {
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
    std::string result;
    struct Task {
        const Node<K, T> *n = nullptr;
        char kind = 'N';
        char ch = 0;
    };
    LinkedList<Task> stack;
    stack.push_back({root_.Get(), 'N', 0});
    while (!stack.IsEmpty()) {
        const auto t = stack.pop_back();
        if (t.kind == 'C') {
            result += t.ch;
            continue;
        }
        if (t.kind == 'V') {
            const std::string payload = ValueCodec<Entry>::Encode({t.n->key, t.n->value});
            result += std::to_string(payload.size()) + ":" + payload;
            continue;
        }
        if (!t.n) {
            result += '#';
            continue;
        }
        for (int i = 2; i >= 0; --i) {
            stack.push_back({nullptr, 'C', f.close[i]});
            if (f.token[i] == 'K')
                stack.push_back({t.n, 'V', 0});
            else
                stack.push_back({f.token[i] == 'L' ? t.n->left.Get() : t.n->right.Get(), 'N', 0});
            stack.push_back({nullptr, 'C', f.open[i]});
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
    const std::string &s, const std::string &format, bool search, Compare compare) {
    const TreeFormat f(format);
    BinaryTree tree(search, compare);
    struct Task {
        UnqPtr<Node<K, T>> *slot = nullptr;
        Node<K, T> *node = nullptr;
        char kind = 'N';
        char ch = 0;
    };
    LinkedList<Task> stack;
    stack.push_back({&tree.root_, nullptr, 'N', 0});
    std::size_t pos = 0;
    while (!stack.IsEmpty()) {
        const auto t = stack.pop_back();
        if (t.kind == 'C') {
            Expect(s, pos, t.ch);
            continue;
        }
        if (t.kind == 'V') {
            const auto entry = ValueCodec<Entry>::Decode(ReadPayload(s, pos));
            t.node->key = entry.key;
            t.node->value = entry.value;
            continue;
        }
        if (pos >= s.size())
            throw ParseException("Дерево записано не полностью");
        if (s[pos] == '#') {
            ++pos;
            continue;
        }
        tree.CheckGrowth();
        *t.slot = make_unq<Node<K, T>>();
        ++tree.count_;
        auto *n = t.slot->Get();
        for (int i = 2; i >= 0; --i) {
            stack.push_back({nullptr, nullptr, 'C', f.close[i]});
            if (f.token[i] == 'K')
                stack.push_back({nullptr, n, 'V', 0});
            else
                stack.push_back({f.token[i] == 'L' ? &n->left : &n->right, nullptr, 'N', 0});
            stack.push_back({nullptr, nullptr, 'C', f.open[i]});
        }
    }
    if (pos != s.size())
        throw ParseException("Лишние символы после дерева");
    tree.ValidateReadTree();
    return tree;
}

template <class K, class T, class Compare>
BinaryTree<K, T, Compare> BinaryTree<K, T, Compare>::FromString(
    const std::string &s, TraversalOrder order, bool search, Compare compare) {
    return FromString(s, TreeFormat::ForOrder(order), search, compare);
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
    const std::string &s, bool search, Compare compare) {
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
        int left = -1, right = -1, parent = -2;
        char side = 0;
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
        records[id].parent = parent;
        records[id].side = side;
        records[id].seen = true;
        if (parent == -1) {
            if (root != -1 || side != 'K')
                throw ParseException("Должен быть ровно один корень");
            root = id;
        } else if (side != 'L' && side != 'R')
            throw ParseException("Некорректная сторона потомка");
    }
    if (input.peek() != std::char_traits<char>::eof())
        throw ParseException("Лишние данные после списка родителей");
    if (count == 0)
        return BinaryTree(search, compare);
    if (root == -1)
        throw ParseException("Корень отсутствует");
    for (int i = 0; i < count; ++i)
        if (i != root) {
            auto &p = records[records[i].parent];
            auto &target = records[i].side == 'L' ? p.left : p.right;
            if (target != -1)
                throw ParseException("Два потомка занимают одну позицию");
            target = i;
        }

    DynamicArray<int> queue(count);
    DynamicArray<bool> seen(count, false);
    int end = 1;
    queue[0] = root;
    seen[root] = true;
    for (int i = 0; i < end; ++i)
        for (int child : {records[queue[i]].left, records[queue[i]].right})
            if (child != -1) {
                if (seen[child])
                    throw ParseException("Цикл в списке родителей");
                seen[child] = true;
                queue[end++] = child;
            }
    if (end != count)
        throw ParseException("Список родителей несвязен или содержит цикл");
    BinaryTree tree(search, compare);
    DynamicArray<Node<K, T> *> nodes(count);
    for (int i = 0; i < count; ++i) {
        int id = queue[i];
        auto &r = records[id];
        auto *slot = r.parent == -1
                         ? &tree.root_
                         : (r.side == 'L' ? &nodes[r.parent]->left : &nodes[r.parent]->right);
        *slot = make_unq<Node<K, T>>(r.entry.key, r.entry.value);
        nodes[id] = slot->Get();
        ++tree.count_;
    }
    tree.ValidateReadTree();
    return tree;
}

#endif