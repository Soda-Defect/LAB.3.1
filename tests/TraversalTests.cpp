#include "TestSupport.h"

namespace TreeTests {
void RunTraversalTests(const TestCase &test) {
    const int orders[6][7] = {{8, 4, 2, 6, 12, 10, 14}, {8, 12, 14, 10, 4, 6, 2},
                              {2, 6, 4, 10, 14, 12, 8}, {2, 4, 6, 8, 10, 12, 14},
                              {14, 10, 12, 6, 2, 4, 8}, {14, 12, 10, 8, 6, 4, 2}};
    for (int o = 0; o < 6; ++o)
        test(std::string("Обход ") + OrderNames[o], [&, o] {
            auto actual = Example().Values(static_cast<TraversalOrder>(o));
            for (int i = 0; i < 7; ++i)
                Check(actual[i] == orders[o][i]);
        });
    for (int o = 0; o < 6; ++o)
        test(std::string("Прошивка: переходы и порядок посещения, обход ") + OrderNames[o], [&, o] {
            auto tree = Example();
            const auto order = static_cast<TraversalOrder>(o);
            const auto threaded = tree.Thread(order);
            const int count = tree.Count();
            for (int i = 0; i < count; ++i) {
                const auto &link = threaded.nodes.At(i);
                if (link.leftIsThread)
                    Check(link.left == i - 1);
                if (link.rightIsThread)
                    Check(link.right == (i + 1 < count ? i + 1 : -1));
            }

            int current = threaded.first;
            int visited = 0;
            bool usedRightThread = false;
            bool usedLeftChild = false;
            bool usedParent = false;
            threaded.Traverse(
                [&](int index, const ThreadLink<int, int> &link) {
                    Check(index == current);
                    Check(visited < count && link.value == orders[o][visited]);
                    ++visited;
                },
                [&](int from, int to, ThreadMove move) {
                    Check(from == current);
                    const auto &link = threaded.nodes.At(from);
                    switch (move) {
                    case ThreadMove::LeftChild:
                        Check(!link.leftIsThread && link.left == to);
                        usedLeftChild = true;
                        break;
                    case ThreadMove::RightChild:
                        Check(!link.rightIsThread && link.right == to);
                        break;
                    case ThreadMove::RightThread:
                        Check(link.rightIsThread && link.right == to);
                        usedRightThread = true;
                        break;
                    case ThreadMove::Parent:
                        Check(link.parent == to);
                        usedParent = true;
                        break;
                    }
                    current = to;
                });
            Check(visited == count && usedRightThread);
            if (order == TraversalOrder::LKR)
                Check(usedLeftChild);
            if (order == TraversalOrder::LRK)
                Check(usedParent);

            const auto expected = tree.Values(order);
            tree.Clear();
            Same(threaded.Values(), expected);
        });
    test("Пустая прошивка и правила работы перечислителя", [] {
        BinaryTree<int, int> empty;
        Check(empty.Thread().first == -1);
        Check(empty.Thread().Values().GetSize() == 0);
        auto e = Example().GetEnumerator(TraversalOrder::LKR);
        Throws<IndexOutOFBoundsException>([&] { e->Current(); });
        int n = 0;
        while (e->MoveNext()) {
            ++n;
            Check(e->Current().key == 2 * n && e->Current().value == 2 * n);
        }
        Check(n == 7 && !e->MoveNext());
        Throws<IndexOutOFBoundsException>([&] { e->Current(); });
        e->Reset();
        Check(e->MoveNext() && e->Current().key == 2);
    });
    test("Снимки пар перечислителя и прошивки независимы от дерева", [] {
        BinaryTree<int, std::string> tree;
        tree.Insert(7, "семь");
        tree.Insert(1, "один");
        auto enumerator = tree.GetEnumerator();
        auto threaded = tree.Thread();
        const auto entries = tree.Entries(TraversalOrder::LKR);
        tree.SetValue(7, "изменено");
        tree.Clear();
        Check(enumerator->MoveNext() && enumerator->Current().key == 7 &&
              enumerator->Current().value == "семь");
        Same(threaded.Entries(), entries);
    });
}
}
