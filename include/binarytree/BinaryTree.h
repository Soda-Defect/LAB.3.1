#ifndef BINARYTREE_H
#define BINARYTREE_H

#include <algorithm>
#include <functional>
#include <limits>
#include <string>
#include <utility>
#include "containers/DynamicArray.h"
#include "containers/LinkedList.h"
#include "common/KeyLess.h"
#include "containers/ICollection.h"
#include "TraversalOrder.h"
#include "smart_pointer/UnqPtr.h"
#include "TreeEnumerator.h"
#include "TreeFormat.h"
#include "ThreadedTree.h"
#include "StringAlgorithms.h"

template <class K, class T, class Compare = KeyLess<K>>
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

    static void DestroySubtree(UnqPtr<Node> root) noexcept{
        while (root) {
            if (root->left) {
                UnqPtr<Node> left = std::move(root->left);
                root->left = std::move(left->right);
                left->right = std::move(root);
                root = std::move(left);
            } else {
                UnqPtr<Node> old = std::move(root);
                root = std::move(old->right);
            }
        }
    }
    static bool AreSubtreesEqual(const Node *a, const Node *b) {
        LinkedList<std::pair<const Node *, const Node *>> stack;
        stack.push_back({a, b});
        while (!stack.IsEmpty()) {
            const auto [first, second] = stack.pop_back();
            if (!first || !second) {
                if (first != second)
                    return false;
                continue;
            }
            if (!(first->key == second->key) || !(first->value == second->value))
                return false;
            stack.push_back({first->left.Get(), second->left.Get()});
            stack.push_back({first->right.Get(), second->right.Get()});
        }
        return true;
    }
    static UnqPtr<Node> BuildBalancedSubtree(const DynamicArray<const Node *> &nodes, int begin, int end){
        if (begin == end)
            return {};
        const int mid = begin + (end - begin) / 2;
        auto node = make_unq<Node>(
            nodes.At(mid)->key,
            nodes.At(mid)->value
        );
        node->left = BuildBalancedSubtree(nodes, begin, mid);
        node->right = BuildBalancedSubtree(nodes, mid + 1, end);
        return node;
    }

    bool EqualKey(const K &a, const K &b) const {
        return !less_(a, b) && !less_(b, a);
    }
    void ValidateReadTree() const;
    BinaryTree CopySubtree(const Node *source) const {
        BinaryTree result(less_);
        if (!source)
            return result;
        result.root_ = make_unq<Node>(source->key, source->value);
        LinkedList<std::pair<const Node&, Node&>> stack;
        stack.push_back({*source, *result.root_});
        while (!stack.IsEmpty()) {
            auto [src, dst] = stack.pop_back();
            ++result.countNodes;
            if (src.right) {
                dst.right = make_unq<Node>(src.right->key, src.right->value);
                stack.push_back({*src.right, *dst.right});
            }
            if (src.left) {
                dst.left = make_unq<Node>(src.left->key, src.left->value);
                stack.push_back({*src.left, *dst.left});
            }
        }
        return result;
    }
  public:
    explicit BinaryTree(Compare compare = Compare{})
        : less_(compare) {}
    BinaryTree(const BinaryTree &other)
        : BinaryTree(other.CopySubtree(other.root_.Get())) {}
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
        DestroySubtree(std::move(root_));
        countNodes = 0;
    }

    const Node &GetNodeByPath(const std::string &path) const {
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
    const T &ValueAtRelativePath(const std::string &base, const std::string &relative) const {
        GetNodeByPath(base);
        return GetNodeByPath(ResolvePath(base, relative)).value;
    }
    void Add(const K &key, const T &value) override {
        Insert(key, value);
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
    DynamicArray<const Node *> GetNodes(TraversalOrder order = TraversalOrder::KLR) const {
        const std::string tokens = TraversalOrderToString(order);
        DynamicArray<const Node *> result(countNodes);
        if (!root_)
            return result;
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
    std::string FindPathByKey(const K &key) const {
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
    BinaryTree ExtractSubtree(const K &key) const {
        const auto *node = FindNode(key);
        if (!node)
            throw PathException("Ключ не найден");
        return CopySubtree(node);
    }
    bool ContainsSubtree(const BinaryTree &subtree) const {
        if (subtree.Empty())
            return true;
        const auto *node = FindNode(subtree.root_->key);
        return node && AreSubtreesEqual(node, subtree.root_.Get());
    }
    bool operator==(const BinaryTree &other) const {
        return countNodes == other.countNodes && AreSubtreesEqual(root_.Get(), other.root_.Get());
    }
    bool operator!=(const BinaryTree &other) const {
        return !(*this == other);
    }
    BinaryTree &operator+=(const Node &node) {
        Insert(node.key, node.value);
        return *this;
    }
    BinaryTree operator+(const BinaryTree &other) const {
        return Merge(other);
    }
    int Height() const {
        if (!root_)
            return 0;
        LinkedList<std::pair<const Node *, int>> stack;
        stack.push_back({root_.Get(), 1});
        int h = 0;
        while (!stack.IsEmpty()) {
            const auto [node, depth] = stack.pop_back();
            h = std::max(h, depth);
            if (node->left)
                stack.push_back({node->left.Get(), depth + 1});
            if (node->right)
                stack.push_back({node->right.Get(), depth + 1});
        }
        return h;
    }
    bool IsValidSearchTree() const {
        const auto nodes = GetNodes(TraversalOrder::LKR);
        for (int i = 1; i < nodes.GetSize(); ++i)
            if (!less_(nodes.At(i - 1)->key, nodes.At(i)->key))
                return false;
        return true;
    }
    void Balance() {
        if (countNodes <= 1)
            return;
        const auto nodes = GetNodes(TraversalOrder::LKR);
        auto root = BuildBalancedSubtree(nodes, 0, nodes.GetSize());
        DestroySubtree(std::move(root_));
        root_ = std::move(root);
    }
    template <class R>
    BinaryTree<K, R, Compare> Map(const std::function<R(const T&)>& function) const  {
        BinaryTree<K, R, Compare> result(less_);
        using ResultNode = typename BinaryTree<K, R, Compare>::Node;
        if (!root_)
            return result;
        result.root_ = make_unq<ResultNode>(root_->key, function(root_->value));
        LinkedList<std::pair<const Node& , ResultNode&>> stack;
        stack.push_back({*root_, *result.root_});
        while (!stack.IsEmpty()) {
            auto [src, dst] = stack.pop_back();
            ++result.countNodes;
            if (src.left){
                dst.left = make_unq<ResultNode>(src.left->key, function(src.left->value));
                stack.push_back({*src.left, *dst.left});
            }
            if (src.right){
                dst.right = make_unq<ResultNode>(src.right->key, function(src.right->value));
                stack.push_back({*src.right, *dst.right});
            }
        }
        return result;
    }
    template <class Predicate>
    BinaryTree Where(Predicate predicate) const {
        const auto nodes = GetNodes(TraversalOrder::LKR);
        DynamicArray<const Node *> filtered;
        for (int i = 0; i < nodes.GetSize(); ++i){
            const auto *node = nodes.At(i);
            if (predicate(node->key, node->value))
                filtered.push_back(node);
        }
        BinaryTree result(less_);
        result.root_ = BuildBalancedSubtree(filtered, 0, filtered.GetSize());
        result.countNodes = filtered.GetSize();
        return result;
    }
    template <class R, class F>
    R Reduce(R initial, F function, TraversalOrder order = TraversalOrder::KLR) const {
        const auto nodes = GetNodes(order);
        for (int i = 0; i < nodes.GetSize(); ++i)
            initial = function(initial, nodes.At(i)->value);
        return initial;
    }
    BinaryTree Merge(const BinaryTree &other) const {
        if (other.countNodes > std::numeric_limits<int>::max() - countNodes)
            throw SizeException("Результат слияния слишком большой");
        const auto a = GetNodes(TraversalOrder::LKR);
        const auto b = other.GetNodes(TraversalOrder::LKR);
        DynamicArray<const Node *> nodes(countNodes + other.countNodes);
        int i = 0, j = 0, k = 0;
        while (i < a.GetSize() && j < b.GetSize()) {
            if (less_(a.At(i)->key, b.At(j)->key))
                nodes[k++] = a.At(i++);
            else if (less_(b.At(j)->key, a.At(i)->key))
                nodes[k++] = b.At(j++);
            else
                throw OperationException("Ключ уже существует");
        }
        while (i < a.GetSize())
            nodes[k++] = a.At(i++);
        while (j < b.GetSize())
            nodes[k++] = b.At(j++);
        BinaryTree result(less_);
        result.root_ = BuildBalancedSubtree(nodes, 0, nodes.GetSize());
        result.countNodes = nodes.GetSize();
        return result;
    }
    UnqPtr<IEnumerator<T>> GetEnumerator() const override {
        return GetEnumerator(TraversalOrder::KLR);
    }
    UnqPtr<IEnumerator<T>> GetEnumerator(TraversalOrder order) const {
        const auto nodes = GetNodes(order);
        DynamicArray<T> values(nodes.GetSize());
        for (int i = 0; i < nodes.GetSize(); ++i)
            values[i] = nodes.At(i)->value;
        return make_unq<TreeEnumerator<T>>(std::move(values));
    }

    std::string ToString(const std::string &format = "{K}(L)[R]") const;
    std::string ToString(TraversalOrder order) const;
    static BinaryTree FromString(const std::string &s, const std::string &format = "{K}(L)[R]",
                                 Compare compare = Compare{});
    static BinaryTree FromString(const std::string &s, TraversalOrder order,
                                 Compare compare = Compare{});
    std::string ToParentList() const;
    static BinaryTree FromParentList(const std::string &s, Compare compare = Compare{});
    ThreadedTree<K, T> CreateThreadedTree(TraversalOrder order = TraversalOrder::LKR) const {
        return ThreadedTree<K, T>::BuildThreadedTree(GetNodes(order), order);
    }
};

#include "BinaryTreeSerialization.h"

#endif
