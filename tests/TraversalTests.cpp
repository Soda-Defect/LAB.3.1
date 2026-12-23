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
    const auto tree = Example();
    const auto actual = tree.GetNodes(static_cast<TraversalOrder>(parameter));
    ASSERT_EQ(actual.GetSize(), 7);
    for (int i = 0; i < actual.GetSize(); ++i)
        EXPECT_EQ(actual.At(i)->value, expectedValues[parameter][i]) << "Индекс " << i;
}

TEST_P(TraversalOrderTests, FollowsThreadedLinks) {
    const int parameter = GetParam();
    RecordProperty("description", std::string("Прошивка: переходы и порядок посещения, обход ") +
                                      OrderNames[parameter]);
    auto tree = Example();
    const auto order = static_cast<TraversalOrder>(parameter);
    const auto threaded = tree.CreateThreadedTree(order);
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

    const auto nodes = tree.GetNodes(order);
    DynamicArray<int> expected(nodes.GetSize());
    for (int i = 0; i < nodes.GetSize(); ++i)
        expected[i] = nodes.At(i)->value;
    tree.Clear();
    ExpectSame(threaded.Values(), expected);
}

INSTANTIATE_TEST_SUITE_P(AllOrders, TraversalOrderTests, testing::Range(0, 6), OrderParameterName);

TEST(TraversalTests, HandlesEmptyThreadAndEnumeratorState) {
    RecordProperty("description", "Пустая прошивка и правила работы перечислителя");
    BinaryTree<int, int> empty;
    ASSERT_EQ(empty.CreateThreadedTree().first, -1);
    ASSERT_EQ(empty.CreateThreadedTree().Values().GetSize(), 0);
    auto e = Example().GetEnumerator(TraversalOrder::LKR);
    ASSERT_THROW(e->Current(), IndexOutOFBoundsException);
    int n = 0;
    while (e->MoveNext()) {
        ++n;
        ASSERT_EQ(e->Current(), 2 * n);
    }
    ASSERT_TRUE(n == 7 && !e->MoveNext());
    ASSERT_THROW(e->Current(), IndexOutOFBoundsException);
    e->Reset();
    ASSERT_TRUE(e->MoveNext() && e->Current() == 2);
}

TEST(TraversalTests, PreservesSnapshotsAfterChanges) {
    RecordProperty("description", "Снимки значений перечислителя и узлов прошивки независимы от дерева");
    BinaryTree<int, std::string> tree;
    tree.Insert(7, "семь");
    tree.Insert(1, "один");
    auto enumerator = tree.GetEnumerator();
    auto threaded = tree.CreateThreadedTree();
    const auto nodes1 = tree.GetNodes(TraversalOrder::LKR);
    DynamicArray<int> keys(nodes1.GetSize());
    for (int i = 0; i < nodes1.GetSize(); ++i)
        keys[i] = nodes1.At(i)->key;
    const auto nodes = tree.GetNodes(TraversalOrder::LKR);
    DynamicArray<std::string> values(nodes.GetSize());
    for (int i = 0; i < nodes.GetSize(); ++i)
        values[i] = nodes.At(i)->value;
    tree.SetValue(7, "изменено");
    tree.Clear();
    ASSERT_TRUE(enumerator->MoveNext() && enumerator->Current() == "семь");
    ASSERT_TRUE(enumerator->MoveNext() && enumerator->Current() == "один");
    ASSERT_FALSE(enumerator->MoveNext());
    int position = 0;
    threaded.Traverse([&](int, const auto &link) {
        ASSERT_LT(position, keys.GetSize());
        EXPECT_EQ(link.key, keys.At(position));
        EXPECT_EQ(link.value, values.At(position));
        ++position;
    }, [](int, int, ThreadMove) {});
    EXPECT_EQ(position, keys.GetSize());
}

}
