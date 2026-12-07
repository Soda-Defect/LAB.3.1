#include "TestSupport.h"
#include <random>

namespace TreeTests {
void RunStressTests(const TestCase &test) {
    test("Случайные операции дерева поиска: сверка с множеством ключей", [] {
        BinaryTree<int, int> t(true);
        DynamicArray<bool> present(101, false);
        std::mt19937 rng(12345);
        int total = 0;
        for (int i = 0; i < 5000; ++i) {
            int v = static_cast<int>(rng() % 101);
            if (rng() % 2) {
                if (present[v])
                    Throws<OperationException>([&] { t.Insert(v, v); });
                else {
                    t.Insert(v, v);
                    present[v] = true;
                    ++total;
                }
            } else {
                Check(t.Erase(v) == present[v]);
                if (present[v]) {
                    present[v] = false;
                    --total;
                }
            }
            if (i % 100 == 0) {
                Check(t.ValidateSearch() && t.Count() == total);
                for (int j = 0; j < 101; ++j)
                    Check(t.Contains(j) == present[j]);
            }
        }
    });
    test("Цепочка из 20 000 узлов: чтение, копирование, обход и очистка", [] {
        const int n = 20000;
        std::string s;
        for (int i = 0; i < n; ++i) {
            const auto pair = ValueCodec<KeyValue<int, int>>::Encode({i, 1});
            s += "{" + std::to_string(pair.size()) + ":" + pair + "}(#)[";
        }
        s += "#";
        s.append(n, ']');
        auto t = BinaryTree<int, int>::FromString(s);
        Check(t.Count() == n && t.Height() == n);
        auto clone = t;
        Check(clone == t && clone.Values().GetSize() == n);
        Check(clone.ToString() == s);
        t.Clear();
        Check(t.Empty() && clone.Count() == n);
    });
    test("Полное дерево из 100 000 узлов", [] {
        DynamicArray<KeyValue<int, int>> values(100000);
        for (int i = 0; i < values.GetSize(); ++i)
            values[i] = {i, i};
        auto t = BinaryTree<int, int>::FromLevelOrder(values);
        Check(t.Count() == 100000 && t.Height() == 17);
        Check(t.Reduce(0LL, [](long long a, int b) { return a + b; }) == 4999950000LL);
        Check(t.Map([](int x) { return x + 1; }).Count() == 100000);
    });
}
}
