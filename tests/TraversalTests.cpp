#include "TestSupport.h"

namespace TreeTests {

namespace {
constexpr int expectedValues[][7] = {
    {8, 4, 2, 6, 12, 10, 14},
    {8, 12, 14, 10, 4, 6, 2},
    {2, 6, 4, 10, 14, 12, 8},
    {2, 4, 6, 8, 10, 12, 14},
    {14, 10, 12, 6, 2, 4, 8},
    {14, 12, 10, 8, 6, 4, 2},
};
}

class TraversalOrderTests : public testing::TestWithParam<int> {};

TEST_P(TraversalOrderTests, VisitsNodesInSelectedOrder) {
    const int parameter = GetParam();
    RecordProperty("description", std::string("Обход ") + OrderNames[parameter]);
    const auto actual = Example().Values(static_cast<TraversalOrder>(parameter));
    ASSERT_EQ(actual.GetSize(), 7);
    for (int i = 0; i < actual.GetSize(); ++i)
        EXPECT_EQ(actual.At(i), expectedValues[parameter][i]) << "Индекс " << i;
}

TEST_P(TraversalOrderTests, FollowsThreadedLinks) {
    const int parameter = GetParam();
    RecordProperty("description", std::string("Прошивка: переходы и порядок посещения, обход ") +
                                      OrderNames[parameter]);
    auto tree = Example();
    const auto order = static_cast<TraversalOrder>(parameter);
    const auto threaded = tree.Thread(order);
    const int count = tree.Count();
    for (int i = 0; i < count; ++i) {
        const auto &link = threaded.nodes.At(i);
        if (link.leftIsThread) {
            EXPECT_EQ(link.left, i - 1);
        }
        if (link.rightIsThread) {
            EXPECT_EQ(link.right, i + 1 < count ? i + 1 : -1);
        }
    }

    int current = threaded.first;
    int visited = 0;
    bool usedRightThread = false;
    bool usedLeftChild = false;
    bool usedParent = false;
    threaded.Traverse(
        [&](int index, const ThreadLink<int, int> &link) {
            EXPECT_EQ(index, current);
            ASSERT_LT(visited, count);
            EXPECT_EQ(link.value, expectedValues[parameter][visited]);
            ++visited;
        },
        [&](int from, int to, ThreadMove move) {
            EXPECT_EQ(from, current);
            const auto &link = threaded.nodes.At(from);
            switch (move) {
            case ThreadMove::LeftChild:
                EXPECT_FALSE(link.leftIsThread);
                EXPECT_EQ(link.left, to);
                usedLeftChild = true;
                break;
            case ThreadMove::RightChild:
                EXPECT_FALSE(link.rightIsThread);
                EXPECT_EQ(link.right, to);
                break;
            case ThreadMove::RightThread:
                EXPECT_TRUE(link.rightIsThread);
                EXPECT_EQ(link.right, to);
                usedRightThread = true;
                break;
            case ThreadMove::Parent:
                EXPECT_EQ(link.parent, to);
                usedParent = true;
                break;
            }
            current = to;
        });
    EXPECT_EQ(visited, count);
    EXPECT_TRUE(usedRightThread);
    if (order == TraversalOrder::LKR) {
        EXPECT_TRUE(usedLeftChild);
    }
    if (order == TraversalOrder::LRK) {
        EXPECT_TRUE(usedParent);
    }

    const auto expected = tree.Values(order);
    tree.Clear();
    ExpectSame(threaded.Values(), expected);
}

INSTANTIATE_TEST_SUITE_P(AllOrders, TraversalOrderTests, testing::Range(0, 6), OrderParameterName);

TEST(TraversalTests, HandlesEmptyThreadAndEnumeratorState) {
    RecordProperty("description", "Пустая прошивка и правила работы перечислителя");
    BinaryTree<int, int> empty;
    ASSERT_EQ(empty.Thread().first, -1);
    ASSERT_EQ(empty.Thread().Values().GetSize(), 0);
    auto e = Example().GetEnumerator(TraversalOrder::LKR);
    ASSERT_THROW(e->Current(), IndexOutOFBoundsException);
    int n = 0;
    while (e->MoveNext()) {
        ++n;
        ASSERT_TRUE(e->Current().key == 2 * n && e->Current().value == 2 * n);
    }
    ASSERT_TRUE(n == 7 && !e->MoveNext());
    ASSERT_THROW(e->Current(), IndexOutOFBoundsException);
    e->Reset();
    ASSERT_TRUE(e->MoveNext() && e->Current().key == 2);
}

TEST(TraversalTests, PreservesSnapshotsAfterChanges) {
    RecordProperty("description", "Снимки пар перечислителя и прошивки независимы от дерева");
    BinaryTree<int, std::string> tree;
    tree.Insert(7, "семь");
    tree.Insert(1, "один");
    auto enumerator = tree.GetEnumerator();
    auto threaded = tree.Thread();
    const auto entries = tree.Entries(TraversalOrder::LKR);
    tree.SetValue(7, "изменено");
    tree.Clear();
    ASSERT_TRUE(enumerator->MoveNext() && enumerator->Current().key == 7 &&
          enumerator->Current().value == "семь");
    ExpectSame(threaded.Entries(), entries);
}

TEST(TraversalTests, ThreadsEveryShapeUpToSixKeys) {
    RecordProperty("description", "Все 720 порядков вставки шести ключей и шесть вариантов прошивки");
    int keys[] = {1, 2, 3, 4, 5, 6};
    do {
        BinaryTree<int, int> tree;
        for (int key : keys)
            tree.Insert(key, -key);
        for (int index = 0; index < 6; ++index) {
            const auto order = static_cast<TraversalOrder>(index);
            const auto thread = tree.Thread(order);
            const auto result = thread.Values();
            const auto nodes = tree.Nodes(order);
            int i = 0;
            const auto tokens = OrderTokens(order);
            const auto check = [&](auto &self, const Node<int, int> *node) -> void {
                if (!node)
                    return;
                for (char token : tokens) {
                    if (token == 'K') {
                        ASSERT_LT(i, tree.Count());
                        EXPECT_EQ(nodes[i], node);
                        EXPECT_EQ(result[i], node->value);
                        const auto &link = thread.nodes[i];
                        if (node->left) {
                            ASSERT_FALSE(link.leftIsThread);
                            EXPECT_EQ(nodes[link.left], node->left.Get());
                            EXPECT_EQ(thread.nodes[link.left].parent, i);
                        } else {
                            EXPECT_TRUE(link.leftIsThread);
                            EXPECT_EQ(link.left, i - 1);
                        }
                        if (node->right) {
                            ASSERT_FALSE(link.rightIsThread);
                            EXPECT_EQ(nodes[link.right], node->right.Get());
                            EXPECT_EQ(thread.nodes[link.right].parent, i);
                        } else {
                            EXPECT_TRUE(link.rightIsThread);
                            EXPECT_EQ(link.right, i == 5 ? -1 : i + 1);
                        }
                        ++i;
                    } else {
                        self(self, token == 'L' ? node->left.Get() : node->right.Get());
                    }
                }
            };
            check(check, tree.Root());
            ASSERT_EQ(i, 6);
        }
    } while (std::next_permutation(std::begin(keys), std::end(keys)));
}

TEST(TraversalTests, DetectsBrokenThreads) {
    RecordProperty("description", "Цикл и недопустимый индекс в прошивке вызывают исключение");
    auto thread = Example().Thread();
    thread.nodes[0].right = 0;
    EXPECT_THROW(thread.Values(), OperationException);
    thread.nodes[0].right = -2;
    EXPECT_THROW(thread.Values(), OperationException);
}

}
