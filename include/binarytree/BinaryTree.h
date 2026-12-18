#ifndef BINARYTREE_H
#define BINARYTREE_H

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>
#include "common/ValueLess.h"
#include "containers/ICollection.h"
#include "BinaryTreeAlgorithms.h"
#include "TreeEnumerator.h"
#include "ThreadedTree.h"

template <class K, class T, class Compare = ValueLess<K>>
class BinaryTree : public ICollection<K, T> {
  public:
    using Entry = KeyValue<K, T>;

  private:
    template <class, class, class> friend class BinaryTree;
    UnqPtr<Node<K, T>> root_;
    int count_ = 0;
    Compare less_{};

    static void CheckKey(const K &key) {
        if constexpr (std::is_floating_point_v<K>) {
            if (!std::isfinite(key))
                throw InvalidArgumentException("Ключ должен быть конечным числом");
        } else if constexpr (std::is_same_v<K, std::complex<double>>) {
            if (!std::isfinite(key.real()) || !std::isfinite(key.imag()))
                throw InvalidArgumentException("Обе части ключа должны быть конечными");
        }
    }

    void ValidateReadTree() const;
    void CheckGrowth() const {
        if (count_ == std::numeric_limits<int>::max())
            throw SizeException("Слишком много узлов дерева");
    }

    template <class N, class Step>
    N *Search(N *node, const K &key, Step step) const {
        CheckKey(key);
        while (node) {
            if (less_(key, node->key)) {
                step(node, 'L');
                node = node->left.Get();
            } else if (less_(node->key, key)) {
                step(node, 'R');
                node = node->right.Get();
            } else {
                return node;
            }
        }
        return nullptr;
    }

    struct Position {
        Node<K, T> *parent = nullptr;
        char side = 'K';
        Node<K, T> *node = nullptr;
    };

    Position Locate(const K &key) {
        Position position;
        position.node = Search(root_.Get(), key, [&](auto node, char direction) {
            position.parent = node;
            position.side = direction;
        });
        return position;
    }

    Node<K, T> *Attach(Node<K, T> *parent, char side, UnqPtr<Node<K, T>> node) {
        auto result = node.Get();
        if (!parent)
            root_ = std::move(node);
        else if (side == 'L')
            parent->left = std::move(node);
        else
            parent->right = std::move(node);
        return result;
    }

    template <class F>
    auto Transform(const Node<K, T> *source, F function) const {
        using U = std::decay_t<std::invoke_result_t<F &, const T &>>;
        BinaryTree<K, U, Compare> result(less_);
        if (!source)
            return result;
        struct Branch {
            const Node<K, T> *source;
            Node<K, U> *parent;
            char side;
        };
        DynamicArray<Branch> pending;
        pending.push_back({source, nullptr, 'K'});
        while (!pending.is_empty()) {
            auto [current, parent, side] = pending.pop_back();
            auto copy = result.Attach(parent, side,
                make_unq<Node<K, U>>(current->key, function(current->value)));
            ++result.count_;
            if (current->right)
                pending.push_back({current->right.Get(), copy, 'R'});
            if (current->left)
                pending.push_back({current->left.Get(), copy, 'L'});
        }
        return result;
    }

    BinaryTree CopyFrom(const Node<K, T> *source) const {
        return Transform(source, [](const T &value) -> const T & { return value; });
    }

    template <class U, class Select>
    DynamicArray<U> Collect(TraversalOrder order, Select select) const {
        DynamicArray<U> result(count_);
        int i = 0;
        tree_detail::Traverse(Root(), order, [&](auto node, int) { result[i++] = select(node); });
        return result;
    }

    static BinaryTree FromSorted(const DynamicArray<Entry> &entries, const Compare &less) {
        BinaryTree tree(less);
        tree.root_ = tree_detail::BuildBalancedNodes(entries, 0, entries.GetSize());
        tree.count_ = entries.GetSize();
        return tree;
    }

  public:
    explicit BinaryTree(Compare compare = Compare{}) : less_(std::move(compare)) {}
    BinaryTree(const BinaryTree &other) : BinaryTree(other.CopyFrom(other.Root())) {}
    BinaryTree(BinaryTree &&other) noexcept(std::is_nothrow_move_constructible_v<Compare>)
        : root_(std::move(other.root_)), count_(std::exchange(other.count_, 0)),
          less_(std::move(other.less_)) {}
    BinaryTree &operator=(BinaryTree other) {
        Swap(other);
        return *this;
    }
    ~BinaryTree() override {
        Clear();
    }
    void Swap(BinaryTree &other) noexcept(std::is_nothrow_swappable_v<Compare>) {
        std::swap(less_, other.less_);
        root_.Swap(other.root_);
        std::swap(count_, other.count_);
    }
    int Count() const noexcept override { return count_; }
    bool Empty() const noexcept { return count_ == 0; }
    const Node<K, T> *Root() const noexcept { return root_.Get(); }
    void Clear() noexcept override {
        tree_detail::Destroy(std::move(root_));
        count_ = 0;
    }
    const Node<K, T> &NodeAt(const std::string &path) const {
        DynamicArray<const Node<K, T> *> nodes(1, Root());
        tree_detail::FollowPath(nodes, path);
        return *nodes.Back();
    }
    const T &AtPath(const std::string &path) const {
        return NodeAt(path).value;
    }
    const T &AtRelativePath(const std::string &base, const std::string &relative) const {
        DynamicArray<const Node<K, T> *> nodes(1, Root());
        tree_detail::FollowPath(nodes, base);
        tree_detail::FollowPath(nodes, relative);
        return nodes.Back()->value;
    }
    void Add(const K &key, const T &value) override { Insert(key, value); }
    void Insert(const Entry &entry) { Insert(entry.key, entry.value); }
    void Insert(const K &key, const T &value) {
        CheckGrowth();
        const auto [parent, side, node] = Locate(key);
        if (node)
            throw OperationException("Ключ уже существует");
        Attach(parent, side, make_unq<Node<K, T>>(key, value));
        ++count_;
    }

    DynamicArray<const Node<K, T> *> Nodes(TraversalOrder order = TraversalOrder::KLR) const {
        return Collect<const Node<K, T> *>(order, [](auto n) { return n; });
    }
    DynamicArray<T> Values(TraversalOrder order = TraversalOrder::KLR) const {
        return Collect<T>(order, [](auto n) -> const T & { return n->value; });
    }
    DynamicArray<Entry> Entries(TraversalOrder order = TraversalOrder::KLR) const {
        return Collect<Entry>(order, [](auto n) { return Entry{n->key, n->value}; });
    }
    DynamicArray<K> Keys(TraversalOrder order = TraversalOrder::KLR) const {
        return Collect<K>(order, [](auto n) -> const K & { return n->key; });
    }
    DynamicArray<Entry> LevelEntries() const {
        DynamicArray<Entry> result(count_);
        if (!root_)
            return result;
        DynamicArray<const Node<K, T> *> queue(count_);
        queue[0] = Root();
        int end = 1;
        for (int i = 0; i < end; ++i) {
            const auto n = queue[i];
            result[i] = {n->key, n->value};
            if (n->left)
                queue[end++] = n->left.Get();
            if (n->right)
                queue[end++] = n->right.Get();
        }
        return result;
    }

    static BinaryTree FromEntries(DynamicArray<Entry> values, Compare less = Compare{}) {
        for (const auto &entry : values)
            CheckKey(entry.key);
        if (values.GetSize() > 1) {
            const auto before = [&](const Entry &a, const Entry &b) { return less(a.key, b.key); };
            if (!std::is_sorted(values.begin(), values.end(), before))
                std::sort(values.begin(), values.end(), before);
            for (int i = 1; i < values.GetSize(); ++i)
                if (!before(values[i - 1], values[i]))
                    throw OperationException("Ключ уже существует");
        }
        return FromSorted(values, less);
    }
    static BinaryTree FromLevelOrder(const DynamicArray<Entry> &values, Compare less = Compare{}) {
        return FromEntries(values, less);
    }

    const Node<K, T> *FindNode(const K &key) const {
        return Search(Root(), key, [](auto, char) {});
    }
    bool Contains(const K &key) const override { return FindNode(key) != nullptr; }
    const T &Get(const K &key) const override {
        const auto node = FindNode(key);
        if (!node)
            throw PathException("Ключ не найден");
        return node->value;
    }
    void SetValue(const K &key, const T &value) override {
        auto node = Locate(key).node;
        if (!node)
            throw PathException("Ключ не найден");
        node->value = value;
    }
    std::string FindPath(const K &key) const {
        std::string path;
        if (!Search(Root(), key, [&](auto, char side) { path += side; }))
            throw PathException("Ключ не найден");
        return path;
    }
    bool Remove(const K &key) override { return Erase(key); }
    bool Erase(const K &key) {
        const auto [parent, side, node] = Locate(key);
        if (!node)
            return false;
        Attach(parent, side, tree_detail::Replacement(node));
        --count_;
        return true;
    }
    int RemoveSubtree(const std::string &path) {
        DynamicArray<Node<K, T> *> nodes(1, root_.Get());
        tree_detail::FollowPath(nodes, path);
        auto node = nodes.pop_back();
        if (nodes.is_empty()) {
            const int removed = count_;
            Clear();
            return removed;
        }
        auto parent = nodes.Back();
        auto branch = node == parent->left.Get() ? std::move(parent->left) : std::move(parent->right);
        const int removed = tree_detail::Destroy(std::move(branch));
        count_ -= removed;
        return removed;
    }
    BinaryTree SubtreeAt(const std::string &path) const {
        DynamicArray<const Node<K, T> *> nodes(1, Root());
        tree_detail::FollowPath(nodes, path);
        return CopyFrom(nodes.Back());
    }
    BinaryTree Subtree(const K &key) const {
        const auto node = FindNode(key);
        if (!node)
            throw PathException("Ключ не найден");
        return CopyFrom(node);
    }
    bool ContainsSubtree(const BinaryTree &subtree) const {
        if (subtree.Empty())
            return true;
        return subtree.count_ <= count_ &&
               tree_detail::SameNodes(FindNode(subtree.root_->key), subtree.Root());
    }
    bool operator==(const BinaryTree &other) const {
        return count_ == other.count_ && tree_detail::SameNodes(Root(), other.Root());
    }
    bool operator!=(const BinaryTree &other) const { return !(*this == other); }
    BinaryTree &operator+=(const Entry &entry) {
        Insert(entry);
        return *this;
    }
    BinaryTree operator+(const BinaryTree &other) const { return Merge(other); }
    int Height() const {
        int height = 0;
        tree_detail::Traverse(Root(), TraversalOrder::KLR,
            [&](auto, int depth) { height = std::max(height, depth); });
        return height;
    }
    bool ValidateSearch() const {
        const Node<K, T> *previous = nullptr;
        bool valid = true;
        tree_detail::Traverse(Root(), TraversalOrder::LKR, [&](auto node, int) {
            if (previous && !less_(previous->key, node->key))
                valid = false;
            previous = node;
        });
        return valid;
    }
    void Balance() {
        auto balanced = FromSorted(Entries(TraversalOrder::LKR), less_);
        root_.Swap(balanced.root_);
    }
    template <class F>
    auto Map(F function) const {
        return Transform(Root(), std::move(function));
    }
    template <class Predicate>
    BinaryTree Where(Predicate predicate) const {
        DynamicArray<Entry> filtered;
        tree_detail::Traverse(Root(), TraversalOrder::LKR, [&](auto node, int) {
            if (predicate(node->key, node->value))
                filtered.push_back({node->key, node->value});
        });
        return FromSorted(filtered, less_);
    }
    template <class R, class F>
    R Reduce(R initial, F function, TraversalOrder order = TraversalOrder::KLR) const {
        tree_detail::Traverse(Root(), order, [&](auto node, int) {
            initial = function(initial, node->value);
        });
        return initial;
    }
    BinaryTree Merge(const BinaryTree &other) const {
        if (other.count_ > std::numeric_limits<int>::max() - count_)
            throw SizeException("Результат слияния слишком большой");
        auto a = Entries(TraversalOrder::LKR);
        auto b = other.Entries(TraversalOrder::LKR);
        const auto before = [&](const Entry &x, const Entry &y) { return less_(x.key, y.key); };
        if (b.GetSize() > 1 && !std::is_sorted(b.begin(), b.end(), before))
            std::sort(b.begin(), b.end(), before);
        DynamicArray<Entry> merged;
        merged.Reserve(count_ + other.count_);
        int i = 0, j = 0;
        while (i < count_ || j < other.count_) {
            const auto &next = j == other.count_ || (i < count_ && before(a[i], b[j]))
                             ? a[i++] : b[j++];
            if (!merged.is_empty() && !before(merged.Back(), next))
                throw OperationException("Ключ уже существует");
            merged.push_back(next);
        }
        return FromSorted(merged, less_);
    }
    UnqPtr<IEnumerator<Entry>> GetEnumerator() const override {
        return GetEnumerator(TraversalOrder::KLR);
    }
    UnqPtr<IEnumerator<Entry>> GetEnumerator(TraversalOrder order) const {
        return make_unq<TreeEnumerator<Entry>>(Entries(order));
    }

    std::string ToString(const std::string &format = "{K}(L)[R]") const;
    std::string ToString(TraversalOrder order) const;
    static BinaryTree FromString(const std::string &s, const std::string &format = "{K}(L)[R]",
                                 Compare compare = Compare{});
    static BinaryTree FromString(const std::string &s, TraversalOrder order,
                                 Compare compare = Compare{});
    std::string ToParentList() const;
    static BinaryTree FromParentList(const std::string &s, Compare compare = Compare{});
    ThreadedTree<K, T> Thread(TraversalOrder order = TraversalOrder::LKR) const {
        return ThreadedTree<K, T>::FromNodes(Nodes(order), order);
    }
};

#include "BinaryTreeSerialization.h"

#endif
