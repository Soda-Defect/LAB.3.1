#pragma once
#include <algorithm>
#include <cctype>
#include <functional>
#include <limits>
#include <string>
#include "ArrayBuffer.h"
#include "DomainTypes.h"
#include "TreeInterfaces.h"

#include "Node.h"
#include "TreeEnumerator.h"
#include "TreeFormat.h"
#include "ThreadedTree.h"

template <class T, class Compare = ValueLess<T>> class BinaryTree : public ICollection<T> {
    template <class, class> friend class BinaryTree;
    UnqPtr<Node<T>> root_;
    int count_ = 0;
    bool search_ = false;
    Compare less_{};

    struct VisitFrame {
        const Node<T> *node = nullptr;
        int stage = 0;
    };
    bool EqualValue(const T &a, const T &b) const {
        return a == b;
    }
    void CheckGrowth() const {
        if (count_ == std::numeric_limits<int>::max())
            throw SizeException("Слишком много узлов дерева");
    }
    UnqPtr<Node<T>> &Slot(const std::string &path) {
        auto *slot = &root_;
        for (char c : path) {
            if (!*slot)
                throw PathException("Путь проходит через отсутствующий узел");
            slot = c == 'L' ? &((*slot)->left) : &((*slot)->right);
        }
        return *slot;
    }
    static int NodeCount(const Node<T> *root) {
        if (!root)
            return 0;
        ArrayBuffer<const Node<T> *> stack;
        stack.Push(root);
        int count = 0;
        while (!stack.Empty()) {
            const auto *n = stack.Pop();
            ++count;
            if (n->left)
                stack.Push(n->left.Get());
            if (n->right)
                stack.Push(n->right.Get());
        }
        return count;
    }

    static void Destroy(UnqPtr<Node<T>> &root) noexcept {
        while (root) {
            if (root->left) {
                UnqPtr<Node<T>> left = std::move(root->left);
                root->left = std::move(left->right);
                left->right = std::move(root);
                root = std::move(left);
            } else {
                UnqPtr<Node<T>> old = std::move(root);
                root = std::move(old->right);
            }
        }
    }
    static bool SameNodes(const Node<T> *a, const Node<T> *b) {
        struct Pair {
            const Node<T> *a = nullptr;
            const Node<T> *b = nullptr;
        };
        ArrayBuffer<Pair> stack;
        stack.Push({a, b});
        while (!stack.Empty()) {
            const auto p = stack.Pop();
            if (!p.a || !p.b) {
                if (p.a != p.b)
                    return false;
                continue;
            }
            if (!(p.a->value == p.b->value))
                return false;
            stack.Push({p.a->left.Get(), p.b->left.Get()});
            stack.Push({p.a->right.Get(), p.b->right.Get()});
        }
        return true;
    }
    static UnqPtr<Node<T>> BuildBalancedNodes(const DynamicArray<T> &values, int begin, int end) {
        if (begin == end)
            return {};
        const int mid = begin + (end - begin) / 2;
        auto node = make_unq<Node<T>>(values.At(mid));
        node->left = BuildBalancedNodes(values, begin, mid);
        node->right = BuildBalancedNodes(values, mid + 1, end);
        return node;
    }
    static void Expect(const std::string &s, std::size_t &pos, char ch) {
        if (pos >= s.size() || s[pos] != ch)
            throw ParseException("Неожиданный символ в байтовой позиции " + std::to_string(pos));
        ++pos;
    }
    static std::string ReadPayload(const std::string &s, std::size_t &pos) {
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

  public:
    explicit BinaryTree(bool search = false, Compare compare = Compare{})
        : search_(search), less_(compare) {}
    BinaryTree(const BinaryTree &other) : search_(other.search_), less_(other.less_) {
        BinaryTree temporary(other.search_, other.less_);
        struct Work {
            const Node<T> *source = nullptr;
            UnqPtr<Node<T>> *target = nullptr;
        };
        ArrayBuffer<Work> stack;
        if (other.root_)
            stack.Push({other.root_.Get(), &temporary.root_});
        while (!stack.Empty()) {
            auto w = stack.Pop();
            *w.target = make_unq<Node<T>>(w.source->value);
            ++temporary.count_;
            if (w.source->left)
                stack.Push({w.source->left.Get(), &(*w.target)->left});
            if (w.source->right)
                stack.Push({w.source->right.Get(), &(*w.target)->right});
        }
        Swap(temporary);
    }
    BinaryTree(BinaryTree &&other) noexcept
        : root_(std::move(other.root_)), count_(other.count_), search_(other.search_),
          less_(std::move(other.less_)) {
        other.count_ = 0;
    }
    BinaryTree &operator=(BinaryTree other) {
        Swap(other);
        return *this;
    }
    ~BinaryTree() override {
        Clear();
    }
    void Swap(BinaryTree &other) noexcept {
        root_.Swap(other.root_);
        std::swap(count_, other.count_);
        std::swap(search_, other.search_);
        std::swap(less_, other.less_);
    }
    int Count() const noexcept override {
        return count_;
    }
    bool Empty() const noexcept {
        return count_ == 0;
    }
    bool IsSearchTree() const noexcept {
        return search_;
    }
    const Node<T> *Root() const noexcept {
        return root_.Get();
    }
    void Clear() noexcept override {
        Destroy(root_);
        count_ = 0;
    }

    static std::string ResolvePath(const std::string &base, const std::string &relative) {
        std::string path = relative.size() && relative[0] == '/'
                               ? ""
                               : (base.empty() ? "" : ResolvePath("", base));
        const std::string s = TreeFormat::Normalize(relative);
        std::size_t begin = 0;
        while (begin <= s.size()) {
            auto end = s.find('/', begin);
            if (end == std::string::npos)
                end = s.size();
            const std::string part = s.substr(begin, end - begin);
            if (part == "..") {
                if (path.empty())
                    throw PathException("Нельзя перейти выше корня");
                path.pop_back();
            } else if (part != "." && !part.empty())
                for (char c : part) {
                    if (c != 'L' && c != 'R')
                        throw PathException("Путь должен содержать Л, П (L, R), / и ..");
                    path += c;
                }
            if (end == s.size())
                break;
            begin = end + 1;
        }
        return path;
    }
    const Node<T> &NodeAt(const std::string &path) const {
        const auto canonical = ResolvePath("", path);
        const Node<T> *n = root_.Get();
        for (char c : canonical) {
            if (!n)
                throw PathException("Узел не существует");
            n = c == 'L' ? n->left.Get() : n->right.Get();
        }
        if (!n)
            throw PathException("Узел не существует");
        return *n;
    }
    const T &AtPath(const std::string &path) const {
        return NodeAt(path).value;
    }
    const T &AtRelativePath(const std::string &base, const std::string &relative) const {
        NodeAt(base);
        return AtPath(ResolvePath(ResolvePath("", base), relative));
    }
    void InsertAt(const std::string &path, const T &value) {
        if (search_)
            throw OperationException("В дереве поиска используйте упорядоченную вставку");
        const auto canonical = ResolvePath("", path);
        auto &slot = Slot(canonical);
        if (slot)
            throw PathException("Указанная позиция занята");
        CheckGrowth();
        slot = make_unq<Node<T>>(value);
        ++count_;
    }
    void Add(const T &value) override {
        Insert(value);
    }
    void Insert(const T &value) {
        CheckGrowth();
        if (search_) {
            auto *slot = &root_;
            while (*slot)
                slot = less_(value, (*slot)->value) ? &(*slot)->left : &(*slot)->right;
            *slot = make_unq<Node<T>>(value);
        } else if (!root_)
            root_ = make_unq<Node<T>>(value);
        else {
            ArrayBuffer<Node<T> *> queue;
            queue.Push(root_.Get());
            for (int i = 0; i < queue.Size(); ++i) {
                auto *n = queue[i];
                if (!n->left) {
                    n->left = make_unq<Node<T>>(value);
                    break;
                }
                if (!n->right) {
                    n->right = make_unq<Node<T>>(value);
                    break;
                }
                queue.Push(n->left.Get());
                queue.Push(n->right.Get());
            }
        }
        ++count_;
    }
    DynamicArray<const Node<T> *> Nodes(TraversalOrder order = TraversalOrder::KLR) const {
        DynamicArray<const Node<T> *> result(count_);
        if (!root_)
            return result;
        const std::string tokens = OrderTokens(order);
        int out = 0;
        ArrayBuffer<VisitFrame> stack;
        stack.Push({root_.Get(), 0});
        while (!stack.Empty()) {
            auto f = stack.Pop();
            if (f.stage == 3)
                continue;
            stack.Push({f.node, f.stage + 1});
            const char token = tokens[static_cast<std::size_t>(f.stage)];
            if (token == 'K')
                result[out++] = f.node;
            else {
                const auto *child = token == 'L' ? f.node->left.Get() : f.node->right.Get();
                if (child)
                    stack.Push({child, 0});
            }
        }
        return result;
    }
    DynamicArray<T> Values(TraversalOrder order = TraversalOrder::KLR) const {
        const auto nodes = Nodes(order);
        DynamicArray<T> result(count_);
        for (int i = 0; i < count_; ++i)
            result[i] = nodes.At(i)->value;
        return result;
    }
    DynamicArray<T> LevelValues() const {
        DynamicArray<T> result(count_);
        if (!root_)
            return result;
        DynamicArray<const Node<T> *> queue(count_);
        queue[0] = root_.Get();
        int end = 1;
        for (int i = 0; i < end; ++i) {
            const auto *n = queue.At(i);
            result[i] = n->value;
            if (n->left)
                queue[end++] = n->left.Get();
            if (n->right)
                queue[end++] = n->right.Get();
        }
        return result;
    }
    static BinaryTree FromLevelOrder(const DynamicArray<T> &values, bool search = false,
                                     Compare less = Compare{}) {
        BinaryTree tree(search, less);
        if (values.is_empty())
            return tree;
        if (search) {
            DynamicArray<T> sorted(values);
            std::sort(&sorted[0], &sorted[0] + sorted.GetSize(), less);
            tree.root_ = BuildBalancedNodes(sorted, 0, sorted.GetSize());
            tree.count_ = sorted.GetSize();
            return tree;
        }
        tree.root_ = make_unq<Node<T>>(values.At(0));
        tree.count_ = 1;
        DynamicArray<Node<T> *> queue(values.GetSize());
        queue[0] = tree.root_.Get();
        for (int i = 1; i < values.GetSize(); ++i) {
            auto *parent = queue.At((i - 1) / 2);
            auto &child = i % 2 ? parent->left : parent->right;
            child = make_unq<Node<T>>(values.At(i));
            queue[i] = child.Get();
            ++tree.count_;
        }
        return tree;
    }
    bool Contains(const T &value) const override {
        if (search_) {
            const auto *n = root_.Get();
            while (n) {
                if (EqualValue(n->value, value))
                    return true;
                n = less_(value, n->value) ? n->left.Get() : n->right.Get();
            }
            return false;
        }
        const auto nodes = Nodes();
        for (int i = 0; i < nodes.GetSize(); ++i)
            if (EqualValue(nodes.At(i)->value, value))
                return true;
        return false;
    }
    std::string FindPath(const T &value) const {

        ArrayBuffer<VisitFrame> stack;
        if (root_)
            stack.Push({root_.Get(), 0});
        std::string path;
        while (!stack.Empty()) {
            auto frame = stack.Pop();
            if (frame.stage == 0) {
                if (EqualValue(frame.node->value, value))
                    return path;
                stack.Push({frame.node, 1});
                if (frame.node->left) {
                    path += 'L';
                    stack.Push({frame.node->left.Get(), 0});
                }
            } else if (frame.stage == 1) {
                if (frame.node->left)
                    path.pop_back();
                stack.Push({frame.node, 2});
                if (frame.node->right) {
                    path += 'R';
                    stack.Push({frame.node->right.Get(), 0});
                }
            } else if (frame.node->right)
                path.pop_back();
        }
        throw PathException("Значение не найдено");
    }
    bool Remove(const T &value) override {
        return Erase(value);
    }
    bool Erase(const T &value) {
        if (!root_)
            return false;
        if (search_) {
            auto *slot = &root_;
            while (*slot && !EqualValue((*slot)->value, value))
                slot = less_(value, (*slot)->value) ? &(*slot)->left : &(*slot)->right;
            if (!*slot)
                return false;
            if ((*slot)->left && (*slot)->right) {
                auto *successor = &(*slot)->right;
                while ((*successor)->left)
                    successor = &(*successor)->left;
                (*slot)->value = (*successor)->value;
                slot = successor;
            }
            UnqPtr<Node<T>> old = std::move(*slot);
            *slot = old->left ? std::move(old->left) : std::move(old->right);
        } else {
            ArrayBuffer<UnqPtr<Node<T>> *> queue;
            queue.Push(&root_);
            Node<T> *found = nullptr;
            for (int i = 0; i < queue.Size(); ++i) {
                auto *n = queue[i]->Get();
                if (!found && EqualValue(n->value, value))
                    found = n;
                if (n->left)
                    queue.Push(&n->left);
                if (n->right)
                    queue.Push(&n->right);
            }
            if (!found)
                return false;
            auto *last = queue[queue.Size() - 1];
            if (found != last->Get())
                found->value = (*last)->value;
            last->Reset();
        }
        --count_;
        return true;
    }
    int RemoveSubtree(const std::string &path) {
        auto &slot = Slot(ResolvePath("", path));
        if (!slot)
            throw PathException("Узел не существует");
        const int removed = NodeCount(slot.Get());
        Destroy(slot);
        count_ -= removed;
        return removed;
    }
    BinaryTree SubtreeAt(const std::string &path) const {
        const auto &node = NodeAt(path);
        BinaryTree result(search_, less_);
        struct Work {
            const Node<T> *src = nullptr;
            UnqPtr<Node<T>> *dst = nullptr;
        };
        ArrayBuffer<Work> stack;
        stack.Push({&node, &result.root_});
        while (!stack.Empty()) {
            const auto w = stack.Pop();
            *w.dst = make_unq<Node<T>>(w.src->value);
            ++result.count_;
            if (w.src->right)
                stack.Push({w.src->right.Get(), &(*w.dst)->right});
            if (w.src->left)
                stack.Push({w.src->left.Get(), &(*w.dst)->left});
        }
        return result;
    }
    BinaryTree Subtree(const T &value) const {
        return SubtreeAt(FindPath(value));
    }
    bool ContainsSubtree(const BinaryTree &subtree) const {
        if (subtree.Empty())
            return true;
        const auto nodes = Nodes();
        for (int i = 0; i < nodes.GetSize(); ++i)
            if (SameNodes(nodes.At(i), subtree.root_.Get()))
                return true;
        return false;
    }
    bool operator==(const BinaryTree &other) const {
        return count_ == other.count_ && SameNodes(root_.Get(), other.root_.Get());
    }
    bool operator!=(const BinaryTree &other) const {
        return !(*this == other);
    }
    BinaryTree &operator+=(const T &value) {
        Insert(value);
        return *this;
    }
    BinaryTree operator+(const BinaryTree &other) const {
        return Merge(other);
    }
    int Height() const {
        if (!root_)
            return 0;
        struct Work {
            const Node<T> *n = nullptr;
            int depth = 0;
        };
        ArrayBuffer<Work> stack;
        stack.Push({root_.Get(), 1});
        int h = 0;
        while (!stack.Empty()) {
            auto w = stack.Pop();
            h = std::max(h, w.depth);
            if (w.n->left)
                stack.Push({w.n->left.Get(), w.depth + 1});
            if (w.n->right)
                stack.Push({w.n->right.Get(), w.depth + 1});
        }
        return h;
    }
    bool ValidateSearch() const {
        const auto v = Values(TraversalOrder::LKR);
        for (int i = 1; i < v.GetSize(); ++i)
            if (less_(v.At(i), v.At(i - 1)))
                return false;
        return true;
    }
    void Balance() {
        auto values = Values(search_ ? TraversalOrder::LKR : TraversalOrder::KLR);
        auto root = BuildBalancedNodes(values, 0, values.GetSize());
        Destroy(root_);
        root_ = std::move(root);
    }
    template <class F>
    auto Map(F function) const -> BinaryTree<decltype(function(std::declval<const T &>()))> {
        using U = decltype(function(std::declval<const T &>()));
        BinaryTree<U> result;
        struct Work {
            const Node<T> *src = nullptr;
            UnqPtr<Node<U>> *dst = nullptr;
        };
        ArrayBuffer<Work> stack;
        if (root_)
            stack.Push({root_.Get(), &result.root_});
        while (!stack.Empty()) {
            auto w = stack.Pop();
            *w.dst = make_unq<Node<U>>(function(w.src->value));
            ++result.count_;
            if (w.src->right)
                stack.Push({w.src->right.Get(), &(*w.dst)->right});
            if (w.src->left)
                stack.Push({w.src->left.Get(), &(*w.dst)->left});
        }
        return result;
    }
    template <class Predicate> BinaryTree Where(Predicate predicate) const {
        const auto values = Values();
        ArrayBuffer<T> filtered;
        filtered.Reserve(count_);
        for (int i = 0; i < values.GetSize(); ++i)
            if (predicate(values.At(i)))
                filtered.Push(values.At(i));
        return FromLevelOrder(filtered.ToArray(), search_, less_);
    }
    template <class R, class F>
    R Reduce(R initial, F function, TraversalOrder order = TraversalOrder::KLR) const {
        const auto values = Values(order);
        for (int i = 0; i < values.GetSize(); ++i)
            initial = function(initial, values.At(i));
        return initial;
    }
    BinaryTree Merge(const BinaryTree &other) const {
        if (other.count_ > std::numeric_limits<int>::max() - count_)
            throw SizeException("Результат слияния слишком большой");
        const auto a = Values(), b = other.Values();
        DynamicArray<T> values(count_ + other.count_);
        for (int i = 0; i < count_; ++i)
            values[i] = a.At(i);
        for (int i = 0; i < other.count_; ++i)
            values[count_ + i] = b.At(i);
        return FromLevelOrder(values, search_, less_);
    }
    UnqPtr<IEnumerator<T>>
    GetEnumerator(TraversalOrder order = TraversalOrder::KLR) const override {
        return make_unq<TreeEnumerator<T>>(Values(order));
    }

    std::string ToString(const std::string &format = "{K}(L)[R]") const;
    std::string ToString(TraversalOrder order) const;
    static BinaryTree FromString(const std::string &s, const std::string &format = "{K}(L)[R]",
                                 bool search = false);
    static BinaryTree FromString(const std::string &s, TraversalOrder order, bool search = false);
    std::string ToParentList() const;
    static BinaryTree FromParentList(const std::string &s, bool search = false);
    ThreadedTree<T> Thread(TraversalOrder order = TraversalOrder::LKR) const {
        const auto nodes = Nodes(order);
        ThreadedTree<T> out;
        out.nodes.Resize(count_);
        out.order = order;
        if (Empty())
            return out;
        out.first = 0;
        out.last = count_ - 1;
        struct Address {
            const Node<T> *ptr = nullptr;
            int index = -1;
        };
        DynamicArray<Address> sorted(count_);
        for (int i = 0; i < count_; ++i)
            sorted[i] = {nodes.At(i), i};
        const std::less<const Node<T> *> before;
        std::sort(&sorted[0], &sorted[0] + count_,
                  [&](const Address &a, const Address &b) { return before(a.ptr, b.ptr); });
        auto indexOf = [&](const Node<T> *p) {
            if (!p)
                return -1;
            int l = 0, r = count_;
            while (l < r) {
                int mid = l + (r - l) / 2;
                if (before(sorted.At(mid).ptr, p))
                    l = mid + 1;
                else
                    r = mid;
            }
            return sorted.At(l).index;
        };
        for (int i = 0; i < count_; ++i) {
            auto &link = out.nodes[i];
            link.value = nodes.At(i)->value;
            link.previous = i - 1;
            link.next = i + 1 < count_ ? i + 1 : -1;
            link.leftIsThread = !nodes.At(i)->left;
            link.rightIsThread = !nodes.At(i)->right;
            link.left = link.leftIsThread ? link.previous : indexOf(nodes.At(i)->left.Get());
            link.right = link.rightIsThread ? link.next : indexOf(nodes.At(i)->right.Get());
        }
        return out;
    }
};

template <class T, class Compare>
std::string BinaryTree<T, Compare>::ToString(const std::string &format) const {
    const TreeFormat f(format);
    std::string result;
    struct Task {
        const Node<T> *n = nullptr;
        char kind = 'N';
        char ch = 0;
    };
    ArrayBuffer<Task> stack;
    stack.Push({root_.Get(), 'N', 0});
    while (!stack.Empty()) {
        const auto t = stack.Pop();
        if (t.kind == 'C') {
            result += t.ch;
            continue;
        }
        if (t.kind == 'V') {
            const std::string payload = ValueCodec<T>::Encode(t.n->value);
            result += std::to_string(payload.size()) + ":" + payload;
            continue;
        }
        if (!t.n) {
            result += '#';
            continue;
        }
        for (int i = 2; i >= 0; --i) {
            stack.Push({nullptr, 'C', f.close[i]});
            if (f.token[i] == 'K')
                stack.Push({t.n, 'V', 0});
            else
                stack.Push({f.token[i] == 'L' ? t.n->left.Get() : t.n->right.Get(), 'N', 0});
            stack.Push({nullptr, 'C', f.open[i]});
        }
    }
    return result;
}

template <class T, class Compare>
std::string BinaryTree<T, Compare>::ToString(TraversalOrder order) const {
    return ToString(TreeFormat::ForOrder(order));
}

template <class T, class Compare>
BinaryTree<T, Compare> BinaryTree<T, Compare>::FromString(const std::string &s,
                                                          const std::string &format, bool search) {
    const TreeFormat f(format);
    BinaryTree tree(search);
    struct Task {
        UnqPtr<Node<T>> *slot = nullptr;
        Node<T> *node = nullptr;
        char kind = 'N';
        char ch = 0;
    };
    ArrayBuffer<Task> stack;
    stack.Push({&tree.root_, nullptr, 'N', 0});
    std::size_t pos = 0;
    while (!stack.Empty()) {
        const auto t = stack.Pop();
        if (t.kind == 'C') {
            Expect(s, pos, t.ch);
            continue;
        }
        if (t.kind == 'V') {
            t.node->value = ValueCodec<T>::Decode(ReadPayload(s, pos));
            continue;
        }
        if (pos >= s.size())
            throw ParseException("Дерево записано не полностью");
        if (s[pos] == '#') {
            ++pos;
            continue;
        }
        tree.CheckGrowth();
        *t.slot = make_unq<Node<T>>();
        ++tree.count_;
        auto *n = t.slot->Get();
        for (int i = 2; i >= 0; --i) {
            stack.Push({nullptr, nullptr, 'C', f.close[i]});
            if (f.token[i] == 'K')
                stack.Push({nullptr, n, 'V', 0});
            else
                stack.Push({f.token[i] == 'L' ? &n->left : &n->right, nullptr, 'N', 0});
            stack.Push({nullptr, nullptr, 'C', f.open[i]});
        }
    }
    if (pos != s.size())
        throw ParseException("Лишние символы после дерева");
    if (search && !tree.ValidateSearch())
        throw ParseException("Прочитанные данные нарушают порядок дерева поиска");
    return tree;
}

template <class T, class Compare>
BinaryTree<T, Compare> BinaryTree<T, Compare>::FromString(const std::string &s,
                                                          TraversalOrder order, bool search) {
    return FromString(s, TreeFormat::ForOrder(order), search);
}

template <class T, class Compare> std::string BinaryTree<T, Compare>::ToParentList() const {
    std::string out = "BT_PAIRS 1 " + std::to_string(count_) + "\n";
    if (!root_)
        return out;
    struct Item {
        const Node<T> *n = nullptr;
        int parent = -1;
        char side = 'K';
    };
    DynamicArray<Item> queue(count_);
    queue[0] = {root_.Get(), -1, 'K'};
    int end = 1;
    for (int i = 0; i < end; ++i) {
        const auto item = queue.At(i);
        const auto value = ValueCodec<T>::Encode(item.n->value);
        out += std::to_string(i) + " " + std::to_string(item.parent) + " " + item.side + " " +
               std::to_string(value.size()) + ":" + value + "\n";
        if (item.n->left)
            queue[end++] = {item.n->left.Get(), i, 'L'};
        if (item.n->right)
            queue[end++] = {item.n->right.Get(), i, 'R'};
    }
    return out;
}

template <class T, class Compare>
BinaryTree<T, Compare> BinaryTree<T, Compare>::FromParentList(const std::string &s, bool search) {
    std::istringstream input(s);
    std::string magic;
    int version, count;
    if (!(input >> magic >> version >> count) || magic != "BT_PAIRS" || version != 1 || count < 0 ||
        static_cast<std::size_t>(count) > s.size())
        throw ParseException("Некорректный заголовок списка «узел–родитель»");
    if (input.get() != '\n')
        throw ParseException("После заголовка ожидался перевод строки");
    struct Record {
        T value{};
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
        records[id].value = ValueCodec<T>::Decode(ReadPayload(s, pos));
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
        return BinaryTree(search);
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
    BinaryTree tree(search);
    DynamicArray<Node<T> *> nodes(count);
    for (int i = 0; i < count; ++i) {
        int id = queue[i];
        auto &r = records[id];
        auto *slot = r.parent == -1
                         ? &tree.root_
                         : (r.side == 'L' ? &nodes[r.parent]->left : &nodes[r.parent]->right);
        *slot = make_unq<Node<T>>(r.value);
        nodes[id] = slot->Get();
        ++tree.count_;
    }
    if (search && !tree.ValidateSearch())
        throw ParseException("Список родителей нарушает порядок дерева поиска");
    return tree;
}
