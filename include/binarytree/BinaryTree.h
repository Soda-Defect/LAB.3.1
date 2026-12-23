#ifndef BINARYTREE_H
#define BINARYTREE_H

#include <algorithm>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include "containers/DynamicArray.h"
#include "containers/LinkedList.h"
#include "common/ValueLess.h"
#include "containers/ICollection.h"
#include "TraversalOrder.h"
#include "smart_pointer/UnqPtr.h"
#include "TreeEnumerator.h"
#include "TreeFormat.h"
#include "ThreadedTree.h"
#include "BinaryTreeAlgorithms.h"

template <class K, class T, class Compare = ValueLess<K>>
class BinaryTree : public ICollection<K, T> {
  private:
    template <class, class, class> friend class BinaryTree; 
    struct Node {
        K key;
        T value;
        UnqPtr<Node> left, right;
        explicit Node(const K &k = K{}, const T &v = T{}) : key(k), value(v) {}
    };
    UnqPtr<Node> root_;
    int countNodes = 0;
    Compare less_{};

    bool EqualKey(const K &a, const K &b) const {
        return !less_(a, b) && !less_(b, a);
    }
    void CheckUniqueEntries(const DynamicArray<Entry> &entries) const {
        for (int i = 1; i < entries.GetSize(); ++i) {
            if (EqualKey(entries.At(i - 1).key, entries.At(i).key))
                throw OperationException("Ключ уже существует");
        }
    }
    void ValidateReadTree() const;
    UnqPtr<Node> DetachSubtree(const std::string &path) {
        auto slot = std::ref(root_);
        for (char step : path) {
            if (!slot.get())
                throw PathException("Путь проходит через отсутствующий узел");
            auto &node = *slot.get();
            slot = std::ref(step == 'L' ? node.left : node.right);
        }
        if (!slot.get())
            throw PathException("Узел не существует");
        return std::move(slot.get());
    }

    //Лучше хранить пару. Название плохое у структуры
    template <class U, class F>
    BinaryTree<K, U, Compare> CopySubtree(const Node *source, F &&function) const {
        BinaryTree<K, U, Compare> result(less_);
        using ResultNode = typename BinaryTree<K, U, Compare>::Node;
        struct Work {
            const Node &src;
            UnqPtr<ResultNode> &dst;
        };
        LinkedList<Work> stack;
        if (source)
            stack.push_back({*source, result.root_});
        while (!stack.IsEmpty()) {
            auto w = stack.pop_back();
            w.dst = make_unq<ResultNode>(w.src.key, function(w.src.value));
            ++result.countNodes;
            if (w.src.right)
                stack.push_back({*w.src.right, w.dst->right});
            if (w.src.left)
                stack.push_back({*w.src.left, w.dst->left});
        }
        return result;
    }

    static BinaryTree BuildFromEntries(const DynamicArray<Entry> &values, const Compare &less, bool checkUnique) {
        BinaryTree tree(less);
        if (values.is_empty())
            return tree;
        DynamicArray<Entry> sorted(values);
        std::sort(&sorted[0], &sorted[0] + sorted.GetSize(),
                    [&](const Entry &a, const Entry &b) { return less(a.key, b.key); });
        if (checkUnique)
            tree.CheckUniqueEntries(sorted);
        tree.root_ = BuildBalancedNodes<Node>(sorted, 0, sorted.GetSize());
        tree.countNodes = sorted.GetSize();
        return tree;
    }

  public:
    explicit BinaryTree(Compare compare = Compare{})
        : less_(compare) {}
    BinaryTree(const BinaryTree &other)
        : BinaryTree(other.CopySubtree<T>(other.root_.Get(),
                    [](const T &value) -> const T & { return value; })) {}
    BinaryTree(BinaryTree &&other) noexcept
        : root_(std::move(other.root_)), countNodes(other.countNodes), less_(std::move(other.less_)) {
        other.countNodes = 0;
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
        std::swap(countNodes, other.countNodes);
        std::swap(less_, other.less_);
    }
    int Count() const noexcept override {
        return countNodes;
    }
    bool Empty() const noexcept {
        return countNodes == 0;
    }
    const Node *Root() const noexcept {
        return root_.Get();
    }
    void Clear() noexcept override {
        Destroy<Node>(std::move(root_));
        countNodes = 0;
    }

    const Node &NodeAt(const std::string &path) const {
        const auto canonical = ResolvePath("", path);
        const Node *n = root_.Get();
        for (char c : canonical) {
            if (!n)
                throw PathException("Узел не существует");
            n = c == 'L' ? n->left.Get() : n->right.Get();
        }
        if (!n)
            throw PathException("Узел не существует");
        return *n;
    }
    //Название говорит, что делает
    const T &AtPath(const std::string &path) const {
        return NodeAt(path).value;
    }
    const T &AtRelativePath(const std::string &base, const std::string &relative) const {
        NodeAt(base);
        return AtPath(ResolvePath(base, relative));
    }
    void Add(const K &key, const T &value) override {
        Insert(key, value);
    }
    void Insert(const Entry &entry) {
        Insert(entry.key, entry.value);
    }
    void Insert(const K &key, const T &value) {
        auto *slot = &root_;
        while (*slot) {
            if (less_(key, (*slot)->key))
                slot = &(*slot)->left;
            else if (less_((*slot)->key, key))
                slot = &(*slot)->right;
            else
                throw OperationException("Ключ уже существует");
        }
        *slot = make_unq<Node>(key, value);
        ++countNodes;
    }
    DynamicArray<const Node *> Nodes(TraversalOrder order = TraversalOrder::KLR) const {
        DynamicArray<const Node *> result(countNodes);
        if (!root_)
            return result;
        const std::string tokens = OrderTokens(order);
        int out = 0;
        LinkedList<std::pair<const Node *, bool>> stack;
        stack.push_back({root_.Get(), false});
        while (!stack.IsEmpty()) {
            const auto [node, visit] = stack.pop_back();
            if (visit) {
                result[out++] = node;
                continue;
            }
            for (int i = 2; i >= 0; --i) {
                if (tokens[i] == 'K')
                    stack.push_back({node, true});
                else {
                    const auto *child = tokens[i] == 'L' ? node->left.Get() : node->right.Get();
                    if (child)
                        stack.push_back({child, false});
                }
            }
        }
        return result;
    }
    //Nodes достаточно
    DynamicArray<T> Values(TraversalOrder order = TraversalOrder::KLR) const {
        const auto nodes = Nodes(order);
        DynamicArray<T> result(countNodes);
        for (int i = 0; i < countNodes; ++i)
            result[i] = nodes.At(i)->value;
        return result;
    }
    DynamicArray<Entry> Entries(TraversalOrder order = TraversalOrder::KLR) const {
        const auto nodes = Nodes(order);
        DynamicArray<Entry> result(countNodes);
        for (int i = 0; i < countNodes; ++i)
            result[i] = {nodes.At(i)->key, nodes.At(i)->value};
        return result;
    }
    DynamicArray<K> Keys(TraversalOrder order = TraversalOrder::KLR) const {
        const auto nodes = Nodes(order);
        DynamicArray<K> result(countNodes);
        for (int i = 0; i < countNodes; ++i)
            result[i] = nodes.At(i)->key;
        return result;
    }
    DynamicArray<Entry> LevelEntries() const {
        DynamicArray<Entry> result(countNodes);
        if (!root_)
            return result;
        DynamicArray<const Node *> queue(countNodes);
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
    static BinaryTree FromLevelOrder(const DynamicArray<Entry> &values, Compare less = Compare{}) {
        return BuildFromEntries(values, less, true);
    }

    const Node *FindNode(const K &key) const {
        const auto *n = root_.Get();
        while (n) {
            if (EqualKey(n->key, key))
                return n;
            n = less_(key, n->key) ? n->left.Get() : n->right.Get();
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
        auto *node = const_cast<Node *>(FindNode(key));
        if (!node)
            throw PathException("Ключ не найден");
        node->value = value;
    }
    std::string FindPath(const K &key) const {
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
    bool Remove(const K &key) override {
        return Erase(key);
    }
    bool Erase(const K &key) {
        if (!root_)
            return false;
        auto *slot = &root_;
        while (*slot && !EqualKey((*slot)->key, key))
            slot = less_(key, (*slot)->key) ? &(*slot)->left : &(*slot)->right;
        if (!*slot)
            return false;
        UnqPtr<Node> old = std::move(*slot);
        if (old->left && old->right) {
            auto *successor = &old->right;
            while ((*successor)->left)
                successor = &(*successor)->left;
            UnqPtr<Node> replacement = std::move(*successor);
            *successor = std::move(replacement->right);
            replacement->left = std::move(old->left);
            replacement->right = std::move(old->right);
            *slot = std::move(replacement);
        } else
            *slot = old->left ? std::move(old->left) : std::move(old->right);
        --countNodes;
        return true;
    }
    int RemoveSubtree(const std::string &path) {
        const int removed = Destroy<Node>(DetachSubtree(ResolvePath("", path)));
        countNodes -= removed;
        return removed;
    }
    BinaryTree SubtreeAt(const std::string &path) const {
        return CopySubtree<T>(&NodeAt(path), [](const T &value) -> const T & { return value; });
    }
    BinaryTree Subtree(const K &key) const {
        return SubtreeAt(FindPath(key));
    }
    bool ContainsSubtree(const BinaryTree &subtree) const {
        if (subtree.Empty())
            return true;
        const auto nodes = Nodes();
        for (int i = 0; i < nodes.GetSize(); ++i)
            if (SameNodes<Node>(nodes.At(i), subtree.root_.Get()))
                return true;
        return false;
    }
    bool operator==(const BinaryTree &other) const {
        return countNodes == other.countNodes && SameNodes<Node>(root_.Get(), other.root_.Get());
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
            const Node *n = nullptr;
            int depth = 0;
        };
        LinkedList<Work> stack;
        stack.push_back({root_.Get(), 1});
        int h = 0;
        while (!stack.IsEmpty()) {
            auto w = stack.pop_back();
            h = std::max(h, w.depth);
            if (w.n->left)
                stack.push_back({w.n->left.Get(), w.depth + 1});
            if (w.n->right)
                stack.push_back({w.n->right.Get(), w.depth + 1});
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
        auto values = Entries(TraversalOrder::LKR);
        auto root = BuildBalancedNodes<Node>(values, 0, values.GetSize());
        Destroy<Node>(std::move(root_));
        root_ = std::move(root);
    }
    template <class R>
    BinaryTree<K, R, Compare> Map(const std::function<R(const T&)>& function) const  {
        return CopySubtree<R>(root_.Get(), function);
    }
    template <class Predicate>
    BinaryTree Where(Predicate predicate) const {
        const auto values = Entries();
        DynamicArray<Entry> filtered;
        filtered.Reserve(countNodes);
        for (int i = 0; i < values.GetSize(); ++i)
            if (predicate(values.At(i).key, values.At(i).value))
                filtered.push_back(values.At(i));
        return BuildFromEntries(filtered, less_, false);
    }
    template <class R, class F>
    R Reduce(R initial, F function, TraversalOrder order = TraversalOrder::KLR) const {
        const auto values = Values(order);
        for (int i = 0; i < values.GetSize(); ++i)
            initial = function(initial, values.At(i));
        return initial;
    }
    BinaryTree Merge(const BinaryTree &other) const {
        if (other.countNodes > std::numeric_limits<int>::max() - countNodes)
            throw SizeException("Результат слияния слишком большой");
        const auto a = Entries(), b = other.Entries();
        DynamicArray<Entry> values(countNodes + other.countNodes);
        for (int i = 0; i < countNodes; ++i)
            values[i] = a.At(i);
        for (int i = 0; i < other.countNodes; ++i)
            values[countNodes + i] = b.At(i);
        return FromLevelOrder(values, less_);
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
