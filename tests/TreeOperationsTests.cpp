#include "TestSupport.h"

namespace TreeTests {

TEST(TreeOperationsTests, EmptyTree) {
    RecordProperty("description", "Пустое дерево и операции над ним");
    BinaryTree<int, int> t;
    ASSERT_TRUE(t.Count() == 0 && t.Height() == 0);
    EXPECT_TRUE(t.ValidateSearch());
    EXPECT_EQ(t.FindNode(3), nullptr);
    EXPECT_THROW(t.FindPath(3), PathException);
    ASSERT_TRUE(!t.Contains(3) && !t.Erase(3));
    ASSERT_EQ(t.ToString(), "#");
    ASSERT_EQ(t.Reduce(9, [](int a, int b) { return a + b; }), 9);
    ASSERT_TRUE(t.Map<int>([](int v) { return v; }).Empty());
    ASSERT_TRUE(t.ContainsSubtree(t));
    ASSERT_THROW(t.NodeAt("").value, PathException);
}

TEST(TreeOperationsTests, BalancesTreeAfterUnsortedInsertions) {
    RecordProperty("description", "Балансировка дерева поиска после неупорядоченных вставок");
    BinaryTree<int, int> tree;
    for (int key : {14, 6, 8, 2, 10, 4, 12})
        tree.Insert(key, -key);
    tree.Balance();
    ASSERT_TRUE(tree.ValidateSearch());
    EXPECT_EQ(tree.Count(), 7);
    EXPECT_EQ(tree.Height(), 3);
    EXPECT_EQ(tree.NodeAt("LR").value, -6);
    EXPECT_EQ(tree.NodeAt("RR").value, -14);
    const auto nodes = tree.Nodes(TraversalOrder::KLR);
    const int expected[] = {8, 4, 2, 6, 12, 10, 14};
    ASSERT_EQ(nodes.GetSize(), 7);
    for (int i = 0; i < nodes.GetSize(); ++i) {
        EXPECT_EQ(nodes.At(i)->key, expected[i]);
        EXPECT_EQ(nodes.At(i)->value, -expected[i]);
    }
}

TEST(TreeOperationsTests, ResolvesPaths) {
    RecordProperty("description", "Абсолютные, относительные пути и кириллица");
    auto t = Example();
    ASSERT_EQ(t.NodeAt("/Л/П").value, 6);
    ASSERT_EQ(t.ValueAtRelativePath("LL", "../../R/L"), 10);
    ASSERT_EQ(t.ValueAtRelativePath("LR", "."), 6);
    ASSERT_EQ(t.ValueAtRelativePath("L", "/RR"), 14);
    ASSERT_THROW(t.ValueAtRelativePath("", ".."), PathException);
    ASSERT_THROW(t.NodeAt("X").value, PathException);
    ASSERT_THROW(t.ValueAtRelativePath("LLLL", "/R"), PathException);
}

TEST(TreeOperationsTests, CopiesIndependently) {
    RecordProperty("description", "Глубокое копирование, присваивание и самоприсваивание");
    auto t = Example();
    auto b = t;
    b.Erase(4);
    ASSERT_TRUE(t.Count() == 7 && b.Count() == 6);
    b = t;
    b = b;
    ASSERT_EQ(b, t);
    auto c = std::move(b);
    ASSERT_TRUE(c == t && b.Empty());
}

TEST(TreeOperationsTests, ErasesRootAndLeaves) {
    RecordProperty("description", "Удаление корня, листа и отсутствующего ключа");
    auto t = Example();
    ASSERT_TRUE(t.Erase(8) && t.Count() == 6 && !t.Contains(8));
    ASSERT_TRUE(t.Erase(2) && t.Count() == 5);
    ASSERT_FALSE(t.Erase(100));
    BinaryTree<int, int> d;
    d.Insert(1, 1);
    ASSERT_TRUE(d.Erase(1) && d.Empty());
    d.Insert(1, 2);
    ASSERT_EQ(d.Get(1), 2);
}

TEST(TreeOperationsTests, RemovesSubtree) {
    RecordProperty("description", "Изменение количества узлов при удалении поддерева");
    auto t = Example();
    ASSERT_TRUE(t.RemoveSubtree("L") == 3 && t.Count() == 4);
    ASSERT_THROW(t.RemoveSubtree("L"), PathException);
    ASSERT_TRUE(t.RemoveSubtree("") == 4 && t.Empty());
}

TEST(TreeOperationsTests, ExtractsIndependentSubtree) {
    RecordProperty("description", "Независимость извлечённого поддерева");
    auto t = Example();
    auto s = t.Subtree(4);
    ASSERT_TRUE(s.Count() == 3 && s.NodeAt("R").value == 6);
    s.Erase(6);
    ASSERT_TRUE(t.Contains(6));
    ASSERT_THROW(t.Subtree(999), PathException);
}

TEST(TreeOperationsTests, MapsToNewType) {
    RecordProperty("description", "Преобразование сохраняет форму и допускает смену типа");
    auto t = Example();
    auto b = t.Map<std::string>([](int x) { return std::to_string(x) + "!"; });
    ASSERT_TRUE(b.Count() == 7 && b.NodeAt("LR").value == "6!");
    ASSERT_EQ(t.NodeAt("LR").value, 6);
}

TEST(TreeOperationsTests, FiltersAndPreservesSearchOrder) {
    RecordProperty("description", "Фильтрация по ключу сохраняет порядок дерева поиска");
    auto t = Example();
    auto b = t.Where([](int key, int) { return key > 6; });
    ASSERT_TRUE(b.Count() == 4 && b.Contains(8) && b.Contains(14) && !b.Contains(6));
    EXPECT_TRUE(b.ValidateSearch());
    EXPECT_EQ(b.Height(), 3);
    EXPECT_EQ(t.Count(), 7);
    ASSERT_TRUE(t.Where([](int, int) { return false; }).Empty());
}

TEST(TreeOperationsTests, ReducesInSelectedOrder) {
    RecordProperty("description", "Свёртка с выбранным обходом и начальным значением");
    auto t = Example();
    ASSERT_EQ(t.Reduce(1, [](int a, int b) { return a + b; }), 57);
    ASSERT_EQ(t.Reduce(
              std::string{}, [](std::string s, int v) { return s + std::to_string(v) + ","; },
              TraversalOrder::LKR), "2,4,6,8,10,12,14,");
}

TEST(TreeOperationsTests, MergesTrees) {
    RecordProperty("description", "Слияние, операторы и пустые операнды");
    auto a = Example();
    auto b = Example();
    b.SetValue(8, -8);
    ASSERT_THROW(a + b, OperationException);
    ASSERT_TRUE(a == Example() && b.Count() == 7 && b.Get(8) == -8);
    ASSERT_EQ((a + BinaryTree<int, int>{}).Count(), 7);
    BinaryTree<int, int> source;
    source.Insert(42, 42);
    source.Insert(41, 410);
    a += source.NodeAt("");
    source.SetValue(42, 100);
    ASSERT_THROW((a += source.NodeAt("")), OperationException);
    EXPECT_EQ(a.Get(42), 42);
    EXPECT_FALSE(a.Contains(41));
    ASSERT_TRUE(a.Contains(42));
    ASSERT_NE(a, Example());
}

TEST(TreeOperationsTests, MatchesFullSubtreeNode) {
    RecordProperty("description", "Вхождение поддерева учитывает ключи, данные и форму");
    auto tree = Example();
    auto subtree = tree.Subtree(4);
    ASSERT_TRUE(tree.ContainsSubtree(subtree));
    subtree.SetValue(4, 400);
    ASSERT_FALSE(tree.ContainsSubtree(subtree));
    BinaryTree<int, int> different;
    different.Insert(400, 4);
    different.Insert(200, 2);
    different.Insert(600, 6);
    ASSERT_FALSE(tree.ContainsSubtree(different));
    BinaryTree<int, int> chain;
    for (int key : {2, 4, 6})
        chain.Insert(key, key);
    EXPECT_FALSE(tree.ContainsSubtree(chain));
}

}
