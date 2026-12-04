#ifndef BINARYTREEALGORITHMS_H
#define BINARYTREEALGORITHMS_H

template <class K, class T, class Compare>
template <class F>
auto BinaryTree<K, T, Compare>::Map(F function) const
    -> BinaryTree<K, std::decay_t<decltype(function(std::declval<const T &>()))>, Compare> {
    using U = std::decay_t<decltype(function(std::declval<const T &>()))>;
    BinaryTree<K, U, Compare> result(search_, less_);
    struct Work {
        const Node<K, T> *src = nullptr;
        UnqPtr<Node<K, U>> *dst = nullptr;
    };
    LinkedList<Work> stack;
    if (root_)
        stack.push_back({root_.Get(), &result.root_});
    while (!stack.IsEmpty()) {
        auto w = stack.pop_back();
        *w.dst = make_unq<Node<K, U>>(w.src->key, function(w.src->value));
        ++result.count_;
        if (w.src->right)
            stack.push_back({w.src->right.Get(), &(*w.dst)->right});
        if (w.src->left)
            stack.push_back({w.src->left.Get(), &(*w.dst)->left});
    }
    return result;
}

template <class K, class T, class Compare>
template <class Predicate>
BinaryTree<K, T, Compare> BinaryTree<K, T, Compare>::Where(Predicate predicate) const {
    const auto values = Entries();
    DynamicArray<Entry> filtered;
    filtered.Reserve(count_);
    for (int i = 0; i < values.GetSize(); ++i)
        if (predicate(values.At(i).key, values.At(i).value))
            filtered.push_back(values.At(i));
    return BuildFromEntries(filtered, search_, less_, false);
}

template <class K, class T, class Compare>
template <class R, class F>
R BinaryTree<K, T, Compare>::Reduce(R initial, F function, TraversalOrder order) const {
    const auto values = Values(order);
    for (int i = 0; i < values.GetSize(); ++i)
        initial = function(initial, values.At(i));
    return initial;
}

#endif