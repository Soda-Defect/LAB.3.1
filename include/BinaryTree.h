#pragma once
#include <algorithm>
#include <cctype>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include "ArrayBuffer.h"
#include "DomainTypes.h"
#include "TreeInterfaces.h"

#include "Node.h"
#include "TreeEnumerator.h"
#include "TreeFormat.h"
#include "ThreadedTree.h"

//Слишком большой файл 
//make, where, reduce занести отдельно. 
//Теорию подтянуть
//VX widget лучше

template <class K, class T, class Compare = ValueLess<K>>
class BinaryTree : public ICollection<K, T> {
  public:
    using Entry = KeyValue<K, T>;

  private:
    template <class, class, class> friend class BinaryTree;
    UnqPtr<Node<K, T>> root_;
    int count_ = 0;
    bool search_ = false;
    Compare less_{};

    struct VisitFrame {
        const Node<K, T> *node = nullptr;
        int stage = 0;
    };
    bool EqualKey(const K &a, const K &b) const {
        return !less_(a, b) && !less_(b, a);
    }
    void CheckKeyAvailable(const K &key) const {
        if (Contains(key))
            throw OperationException("Ключ уже существует");
    }
    template <class KeyAt> bool HasDuplicateKeys(int size, KeyAt keyAt) const {
        int i = 1;
        while (i < size && less_(keyAt(i - 1), keyAt(i)))
            ++i;
        if (i >= size)
            return false;
        if (!less_(keyAt(i), keyAt(i - 1)))
            return true;

        DynamicArray<const K *> keys(size);
        for (int j = 0; j < size; ++j)
            keys[j] = std::addressof(keyAt(j));
        auto *begin = &keys[0];
        auto *end = begin + size;
        std::sort(begin, end, [&](const K *a, const K *b) { return less_(*a, *b); });
        return std::adjacent_find(begin, end, [&](const K *a, const K *b) {
                   return !less_(*a, *b);
               }) != end;
    }
    void CheckUniqueEntries(const DynamicArray<Entry> &entries) const {
        if (HasDuplicateKeys(entries.GetSize(), [&](int i) -> const K & { return entries.At(i).key; }))
            throw OperationException("Ключ уже существует");
    }
    void ValidateReadTree() const {
        const auto nodes = Nodes(TraversalOrder::LKR);
        const auto keyAt = [&](int i) -> const K & { return nodes.At(i)->key; };
        if (HasDuplicateKeys(nodes.GetSize(), keyAt))
            throw ParseException("Ключ уже существует");
        if (search_)
            for (int i = 1; i < nodes.GetSize(); ++i)
                if (!less_(keyAt(i - 1), keyAt(i)))
                    throw ParseException("Прочитанные данные нарушают порядок дерева поиска");
    }
    void CheckGrowth() const {
        if (count_ == std::numeric_limits<int>::max())
            throw SizeException("Слишком много узлов дерева");
    }
    UnqPtr<Node<K, T>> &Slot(const std::string &path) {
        auto *slot = &root_;
        for (char c : path) {
            if (!*slot)
                throw PathException("Путь проходит через отсутствующий узел");
            slot = c == 'L' ? &((*slot)->left) : &((*slot)->right);
        }
        return *slot;
    }
    static int NodeCount(const Node<K, T> *root) {
        if (!root)
            return 0;
        ArrayBuffer<const Node<K, T> *> stack;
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

    static void Destroy(UnqPtr<Node<K, T>> &root) noexcept {
        while (root) {
            if (root->left) {
                UnqPtr<Node<K, T>> left = std::move(root->left);
                root->left = std::move(left->right);
                left->right = std::move(root);
                root = std::move(left);
            } else {
                UnqPtr<Node<K, T>> old = std::move(root);
                root = std::move(old->right);
            }
        }
    }
    static bool SameNodes(const Node<K, T> *a, const Node<K, T> *b) {
        struct Pair {
            const Node<K, T> *a = nullptr;
            const Node<K, T> *b = nullptr;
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
            if (!(p.a->key == p.b->key) || !(p.a->value == p.b->value))
                return false;
            stack.Push({p.a->left.Get(), p.b->left.Get()});
            stack.Push({p.a->right.Get(), p.b->right.Get()});
        }
        return true;
    }
    static UnqPtr<Node<K, T>> BuildBalancedNodes(const DynamicArray<Entry> &values, int begin, int end) {
        if (begin == end)
            return {};
        const int mid = begin + (end - begin) / 2;
        auto node = make_unq<Node<K, T>>(values.At(mid).key, values.At(mid).value);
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
            const Node<K, T> *source = nullptr;
            UnqPtr<Node<K, T>> *target = nullptr;
        };
        ArrayBuffer<Work> stack;
        if (other.root_)
            stack.Push({other.root_.Get(), &temporary.root_});
        while (!stack.Empty()) {
            auto w = stack.Pop();
            *w.target = make_unq<Node<K, T>>(w.source->key, w.source->value);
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
    const Node<K, T> *Root() const noexcept {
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
    const Node<K, T> &NodeAt(const std::string &path) const {
        const auto canonical = ResolvePath("", path);
        const Node<K, T> *n = root_.Get();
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
    void InsertAt(const std::string &path, const K &key, const T &value) {
        if (search_)
            throw OperationException("В дереве поиска используйте упорядоченную вставку");
        const auto canonical = ResolvePath("", path);
        auto &slot = Slot(canonical);
        if (slot)
            throw PathException("Указанная позиция занята");
        CheckGrowth();
        CheckKeyAvailable(key);
        slot = make_unq<Node<K, T>>(key, value);
        ++count_;
    }
    void Add(const K &key, const T &value) override {
        Insert(key, value);
    }
    void Insert(const Entry &entry) {
        Insert(entry.key, entry.value);
    }
    void Insert(const K &key, const T &value) {
        CheckGrowth();
        if (!search_)
            CheckKeyAvailable(key);
        if (search_) {
            auto *slot = &root_;
            while (*slot) {
                if (less_(key, (*slot)->key))
                    slot = &(*slot)->left;
                else if (less_((*slot)->key, key))
                    slot = &(*slot)->right;
                else
                    throw OperationException("Ключ уже существует");
            }
            *slot = make_unq<Node<K, T>>(key, value);
        } else if (!root_)
            root_ = make_unq<Node<K, T>>(key, value);
        else {
            ArrayBuffer<Node<K, T> *> queue;
            queue.Push(root_.Get());
            for (int i = 0; i < queue.Size(); ++i) {
                auto *n = queue[i];
                if (!n->left) {
                    n->left = make_unq<Node<K, T>>(key, value);
                    break;
                }
                if (!n->right) {
                    n->right = make_unq<Node<K, T>>(key, value);
                    break;
                }
                queue.Push(n->left.Get());
                queue.Push(n->right.Get());
            }
        }
        ++count_;
    }
    DynamicArray<const Node<K, T> *> Nodes(TraversalOrder order = TraversalOrder::KLR) const {
        DynamicArray<const Node<K, T> *> result(count_);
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
    DynamicArray<Entry> Entries(TraversalOrder order = TraversalOrder::KLR) const {
        const auto nodes = Nodes(order);
        DynamicArray<Entry> result(count_);
        for (int i = 0; i < count_; ++i)
            result[i] = {nodes.At(i)->key, nodes.At(i)->value};
        return result;
    }
    DynamicArray<K> Keys(TraversalOrder order = TraversalOrder::KLR) const {
        const auto nodes = Nodes(order);
        DynamicArray<K> result(count_);
        for (int i = 0; i < count_; ++i)
            result[i] = nodes.At(i)->key;
        return result;
    }
    DynamicArray<Entry> LevelEntries() const {
        DynamicArray<Entry> result(count_);
        if (!root_)
            return result;
        DynamicArray<const Node<K, T> *> queue(count_);
        queue[0] = root_.Get();
        int end = 1;
        for (int i = 0; i < end; ++i) {
            const auto *n = queue.At(i);
            result[i] = {n->key, n->value};
            if (n->left)
                queue[end++] = n->left.Get();
            if (n->right)
                queue[end++] = n->right.Get();
        }
        return result;
    }
    static BinaryTree FromLevelOrder(const DynamicArray<Entry> &values, bool search = false,
                                     Compare less = Compare{}) {
        return BuildFromEntries(values, search, less, true);
    }

  private:
    static BinaryTree BuildFromEntries(const DynamicArray<Entry> &values, bool search,
                                       const Compare &less, bool checkUnique) {
        BinaryTree tree(search, less);
        if (values.is_empty())
            return tree;
        if (search) {
            DynamicArray<Entry> sorted(values);
            std::sort(&sorted[0], &sorted[0] + sorted.GetSize(),
                      [&](const Entry &a, const Entry &b) { return less(a.key, b.key); });
            if (checkUnique)
                tree.CheckUniqueEntries(sorted);
            tree.root_ = BuildBalancedNodes(sorted, 0, sorted.GetSize());
            tree.count_ = sorted.GetSize();
            return tree;
        }
        if (checkUnique)
            tree.CheckUniqueEntries(values);
        tree.root_ = make_unq<Node<K, T>>(values.At(0).key, values.At(0).value);
        tree.count_ = 1;
        DynamicArray<Node<K, T> *> queue(values.GetSize());
        queue[0] = tree.root_.Get();
        for (int i = 1; i < values.GetSize(); ++i) {
            auto *parent = queue.At((i - 1) / 2);
            auto &child = i % 2 ? parent->left : parent->right;
            child = make_unq<Node<K, T>>(values.At(i).key, values.At(i).value);
            queue[i] = child.Get();
            ++tree.count_;
        }
        return tree;
    }

  public:
    const Node<K, T> *FindNode(const K &key) const {
        if (search_) {
            const auto *n = root_.Get();
            while (n) {
                if (EqualKey(n->key, key))
                    return n;
                n = less_(key, n->key) ? n->left.Get() : n->right.Get();
            }
            return nullptr;
        }
        ArrayBuffer<const Node<K, T> *> stack;
        if (root_)
            stack.Push(root_.Get());
        while (!stack.Empty()) {
            const auto *node = stack.Pop();
            if (EqualKey(node->key, key))
                return node;
            if (node->right)
                stack.Push(node->right.Get());
            if (node->left)
                stack.Push(node->left.Get());
        }
        return nullptr;
    }
    bool Contains(const K &key) const override {
        return FindNode(key) != nullptr;
    }
    const T &Get(const K &key) const override {
        const auto *node = FindNode(key);
        if (!node)
            throw PathException("Ключ не найден");
        return node->value;
    }
    void SetValue(const K &key, const T &value) override {
        auto *node = const_cast<Node<K, T> *>(FindNode(key));
        if (!node)
            throw PathException("Ключ не найден");
        node->value = value;
    }
    std::string FindPath(const K &key) const {
        if (search_) {
            const auto *node = root_.Get();
            std::string path;
            while (node) {
                if (EqualKey(node->key, key))
                    return path;
                const bool left = less_(key, node->key);
                path += left ? 'L' : 'R';
                node = left ? node->left.Get() : node->right.Get();
            }
            throw PathException("Ключ не найден");
        }
        ArrayBuffer<VisitFrame> stack;
        if (root_)
            stack.Push({root_.Get(), 0});
        std::string path;
        while (!stack.Empty()) {
            auto frame = stack.Pop();
            if (frame.stage == 0) {
                if (EqualKey(frame.node->key, key))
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
        throw PathException("Ключ не найден");
    }
    bool Remove(const K &key) override {
        return Erase(key);
    }
    bool Erase(const K &key) {
        if (!root_)
            return false;
        if (search_) {
            auto *slot = &root_;
            while (*slot && !EqualKey((*slot)->key, key))
                slot = less_(key, (*slot)->key) ? &(*slot)->left : &(*slot)->right;
            if (!*slot)
                return false;
            UnqPtr<Node<K, T>> old = std::move(*slot);
            if (old->left && old->right) {
                auto *successor = &old->right;
                while ((*successor)->left)
                    successor = &(*successor)->left;
                UnqPtr<Node<K, T>> replacement = std::move(*successor);
                *successor = std::move(replacement->right);
                replacement->left = std::move(old->left);
                replacement->right = std::move(old->right);
                *slot = std::move(replacement);
            } else
                *slot = old->left ? std::move(old->left) : std::move(old->right);
        } else {
            const auto *target = FindNode(key);
            if (!target)
                return false;
            ArrayBuffer<UnqPtr<Node<K, T>> *> queue;
            queue.Push(&root_);
            UnqPtr<Node<K, T>> *found = nullptr;
            for (int i = 0; i < queue.Size(); ++i) {
                auto *n = queue[i]->Get();
                if (n == target)
                    found = queue[i];
                if (n->left)
                    queue.Push(&n->left);
                if (n->right)
                    queue.Push(&n->right);
            }
            if (!found)
                return false;
            auto *last = queue[queue.Size() - 1];
            if (found == last)
                last->Reset();
            else {
                UnqPtr<Node<K, T>> replacement = std::move(*last);
                UnqPtr<Node<K, T>> old = std::move(*found);
                replacement->left = std::move(old->left);
                replacement->right = std::move(old->right);
                *found = std::move(replacement);
            }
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
            const Node<K, T> *src = nullptr;
            UnqPtr<Node<K, T>> *dst = nullptr;
        };
        ArrayBuffer<Work> stack;
        stack.Push({&node, &result.root_});
        while (!stack.Empty()) {
            const auto w = stack.Pop();
            *w.dst = make_unq<Node<K, T>>(w.src->key, w.src->value);
            ++result.count_;
            if (w.src->right)
                stack.Push({w.src->right.Get(), &(*w.dst)->right});
            if (w.src->left)
                stack.Push({w.src->left.Get(), &(*w.dst)->left});
        }
        return result;
    }
    BinaryTree Subtree(const K &key) const {
        return SubtreeAt(FindPath(key));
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
    BinaryTree &operator+=(const Entry &entry) {
        Insert(entry);
        return *this;
    }
    BinaryTree operator+(const BinaryTree &other) const {
        return Merge(other);
    }
    int Height() const {
        if (!root_)
            return 0;
        struct Work {
            const Node<K, T> *n = nullptr;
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
        const auto v = Keys(TraversalOrder::LKR);
        for (int i = 1; i < v.GetSize(); ++i)
            if (!less_(v.At(i - 1), v.At(i)))
                return false;
        return true;
    }
    void Balance() {
        auto values = Entries(search_ ? TraversalOrder::LKR : TraversalOrder::KLR);
        auto root = BuildBalancedNodes(values, 0, values.GetSize());
        Destroy(root_);
        root_ = std::move(root);
    }
    template <class F>
    auto Map(F function) const
        -> BinaryTree<K, std::decay_t<decltype(function(std::declval<const T &>()))>, Compare> {
        using U = std::decay_t<decltype(function(std::declval<const T &>()))>;
        BinaryTree<K, U, Compare> result(search_, less_);
        struct Work {
            const Node<K, T> *src = nullptr;
            UnqPtr<Node<K, U>> *dst = nullptr;
        };
        ArrayBuffer<Work> stack;
        if (root_)
            stack.Push({root_.Get(), &result.root_});
        while (!stack.Empty()) {
            auto w = stack.Pop();
            *w.dst = make_unq<Node<K, U>>(w.src->key, function(w.src->value));
            ++result.count_;
            if (w.src->right)
                stack.Push({w.src->right.Get(), &(*w.dst)->right});
            if (w.src->left)
                stack.Push({w.src->left.Get(), &(*w.dst)->left});
        }
        return result;
    }
    template <class Predicate> BinaryTree Where(Predicate predicate) const {
        const auto values = Entries();
        ArrayBuffer<Entry> filtered;
        filtered.Reserve(count_);
        for (int i = 0; i < values.GetSize(); ++i)
            if (predicate(values.At(i).key, values.At(i).value))
                filtered.Push(values.At(i));
        return BuildFromEntries(filtered.ToArray(), search_, less_, false);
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
        const auto a = Entries(), b = other.Entries();
        DynamicArray<Entry> values(count_ + other.count_);
        for (int i = 0; i < count_; ++i)
            values[i] = a.At(i);
        for (int i = 0; i < other.count_; ++i)
            values[count_ + i] = b.At(i);
        return FromLevelOrder(values, search_, less_);
    }
    UnqPtr<IEnumerator<Entry>>
    GetEnumerator(TraversalOrder order = TraversalOrder::KLR) const override {
        return make_unq<TreeEnumerator<Entry>>(Entries(order));
    }

    std::string ToString(const std::string &format = "{K}(L)[R]") const;
    std::string ToString(TraversalOrder order) const;
    static BinaryTree FromString(const std::string &s, const std::string &format = "{K}(L)[R]",
                                 bool search = false, Compare compare = Compare{});
    static BinaryTree FromString(const std::string &s, TraversalOrder order, bool search = false,
                                 Compare compare = Compare{});
    std::string ToParentList() const;
    static BinaryTree FromParentList(const std::string &s, bool search = false,
                                     Compare compare = Compare{});
    ThreadedTree<K, T> Thread(TraversalOrder order = TraversalOrder::LKR) const {
        const auto nodes = Nodes(order);
        ThreadedTree<K, T> out;
        out.nodes.Resize(count_);
        out.order = order;
        if (Empty())
            return out;
        out.first = 0;
        out.last = count_ - 1;
        struct Address {
            const Node<K, T> *ptr = nullptr;
            int index = -1;
        };
        DynamicArray<Address> sorted(count_);
        for (int i = 0; i < count_; ++i)
            sorted[i] = {nodes.At(i), i};
        const std::less<const Node<K, T> *> before;
        std::sort(&sorted[0], &sorted[0] + count_,
                  [&](const Address &a, const Address &b) { return before(a.ptr, b.ptr); });
        auto indexOf = [&](const Node<K, T> *p) {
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
            link.key = nodes.At(i)->key;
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

template <class K, class T, class Compare>
std::string BinaryTree<K, T, Compare>::ToString(const std::string &format) const {
    const TreeFormat f(format);
    std::string result;
    struct Task {
        const Node<K, T> *n = nullptr;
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
            const std::string payload = ValueCodec<Entry>::Encode({t.n->key, t.n->value});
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

template <class K, class T, class Compare>
std::string BinaryTree<K, T, Compare>::ToString(TraversalOrder order) const {
    return ToString(TreeFormat::ForOrder(order));
}

template <class K, class T, class Compare>
BinaryTree<K, T, Compare> BinaryTree<K, T, Compare>::FromString(const std::string &s,
                                                          const std::string &format, bool search,
                                                        Compare compare) {
    const TreeFormat f(format);
    BinaryTree tree(search, compare);
    struct Task {
        UnqPtr<Node<K, T>> *slot = nullptr;
        Node<K, T> *node = nullptr;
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
    tree.ValidateReadTree();
    return tree;
}

template <class K, class T, class Compare>
BinaryTree<K, T, Compare> BinaryTree<K, T, Compare>::FromString(const std::string &s,
                                                          TraversalOrder order, bool search, Compare compare) {
    return FromString(s, TreeFormat::ForOrder(order), search, compare);
}

template <class K, class T, class Compare> std::string BinaryTree<K, T, Compare>::ToParentList() const {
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
BinaryTree<K, T, Compare> BinaryTree<K, T, Compare>::FromParentList(const std::string &s, bool search,
                                                               Compare compare) {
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
