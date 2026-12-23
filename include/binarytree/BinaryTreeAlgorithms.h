#ifndef BINARYTREEALGORITHMS_H
#define BINARYTREEALGORITHMS_H

template <class NodeType>
int Destroy(UnqPtr<NodeType> root) noexcept {
    int removed = 0;
    while (root) {
        if (root->left) {
            UnqPtr<NodeType> left = std::move(root->left);
            root->left = std::move(left->right);
            left->right = std::move(root);
            root = std::move(left);
        } else {
            UnqPtr<NodeType> old = std::move(root);
            root = std::move(old->right);
            ++removed;
        }
    }
    return removed;
}

template <class NodeType>
bool SameNodes(const NodeType *a, const NodeType *b) {
    struct Pair {
        const NodeType *a = nullptr;
        const NodeType *b = nullptr;
    };
    LinkedList<Pair> stack;
    stack.push_back({a, b});
    while (!stack.IsEmpty()) {
        const auto p = stack.pop_back();
        if (!p.a || !p.b) {
            if (p.a != p.b)
                return false;
            continue;
        }
        if (!(p.a->key == p.b->key) || !(p.a->value == p.b->value))
            return false;
        stack.push_back({p.a->left.Get(), p.b->left.Get()});
        stack.push_back({p.a->right.Get(), p.b->right.Get()});
    }
    return true;
}

template <class NodeType, class K, class T>
UnqPtr<NodeType> BuildBalancedNodes(
    const DynamicArray<KeyValue<K, T>> &values,
    int begin, int end) {

    if (begin == end)
        return {};

    const int mid = begin + (end - begin) / 2;

    auto node = make_unq<NodeType>(
        values.At(mid).key,
        values.At(mid).value
    );

    node->left = BuildBalancedNodes<NodeType>(values, begin, mid);
    node->right = BuildBalancedNodes<NodeType>(values, mid + 1, end);

    return node;
}

inline std::string ResolvePath(const std::string &base, const std::string &relative) {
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

#endif