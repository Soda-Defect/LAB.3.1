#include "TestSupport.h"
#include <random>

namespace TreeTests {

TEST(StressTests, MatchesReferenceSet) {
    RecordProperty("description", "Случайные операции дерева поиска: сверка с множеством ключей");
    BinaryTree<int, int> t;
    DynamicArray<bool> present(101, false);
    std::mt19937 rng(12345);
    int total = 0;
    for (int i = 0; i < 5000; ++i) {
        int v = static_cast<int>(rng() % 101);
        if (rng() % 2) {
            if (present[v])
                ASSERT_THROW(t.Insert(v, v), OperationException);
            else {
                t.Insert(v, v);
                present[v] = true;
                ++total;
            }
        } else {
            ASSERT_EQ(t.Erase(v), present[v]);
            if (present[v]) {
                present[v] = false;
                --total;
            }
        }
        if ((i + 1) % 100 == 0) {
            SCOPED_TRACE(i);
            ASSERT_TRUE(t.IsValidSearchTree());
            ASSERT_EQ(t.Count(), total);
            const auto nodes = t.GetNodes(TraversalOrder::LKR);
            DynamicArray<int> keys(nodes.GetSize());
            for (int i = 0; i < nodes.GetSize(); ++i)
                keys[i] = nodes.At(i)->key;
            ASSERT_EQ(keys.GetSize(), total);
            int position = 0;
            for (int j = 0; j < 101; ++j) {
                ASSERT_EQ(t.Contains(j), present[j]);
                if (present[j]) {
                    ASSERT_EQ(keys.At(position), j);
                    ++position;
                }
            }
            ASSERT_EQ(position, total);
        }
    }
}

TEST(StressTests, HandlesDeepChain) {
    RecordProperty("description", "Цепочка из 20 000 узлов: чтение, копирование, обход и очистка");
    const int n = 20000;
    std::string s;
    for (int i = 0; i < n; ++i) {
        const auto pair = EncodeNodeData(i, 1);
        s += "{" + std::to_string(pair.size()) + ":" + pair + "}(#)[";
    }
    s += "#";
    s.append(n, ']');
    auto t = BinaryTree<int, int>::FromString(s);
    ASSERT_TRUE(t.Count() == n && t.Height() == n);
    ASSERT_TRUE(t.IsValidSearchTree());
    EXPECT_EQ(t.Get(n - 1), 1);
    auto clone = t;
    ASSERT_TRUE(clone == t && clone.GetNodes().GetSize() == n);
    ASSERT_EQ(clone.ToString(), s);
    t.Clear();
    ASSERT_TRUE(t.Empty() && clone.Count() == n);
}

TEST(StressTests, HandlesHundredThousandNodes) {
    RecordProperty("description", "Сбалансированное дерево поиска из 100 000 узлов");
    DynamicArray<int> keys(100000);
    for (int i = 0; i < keys.GetSize(); ++i)
        keys[i] = i;
    std::mt19937 rng(12345);
    std::shuffle(&keys[0], &keys[0] + keys.GetSize(), rng);
    BinaryTree<int, int> t;
    for (int i = 0; i < keys.GetSize(); ++i)
        t.Insert(keys.At(i), keys.At(i));
    t.Balance();
    ASSERT_TRUE(t.Count() == 100000 && t.Height() == 17);
    ASSERT_TRUE(t.IsValidSearchTree());
    ASSERT_EQ(t.Reduce(0LL, [](long long a, int b) { return a + b; }), 4999950000LL);
    ASSERT_EQ(t.Map<int>([](int x) { return x + 1; }).Count(), 100000);
}

}
