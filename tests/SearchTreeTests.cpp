#include "TestSupport.h"
#include "types/Student.h"

namespace TreeTests {

TEST(SearchTreeTests, InsertsRootExactlyOnce) {
    RecordProperty("description", "Первая вставка создаёт один корень, повтор ключа сохраняет его данные");
    BinaryTree<int, int> tree;
    ASSERT_NO_THROW(tree.Insert(8, 80));
    ASSERT_NE(tree.Root(), nullptr);
    EXPECT_EQ(tree.Root()->key, 8);
    EXPECT_EQ(tree.Count(), 1);
    EXPECT_EQ(tree.Height(), 1);
    EXPECT_EQ(tree.FindPathByKey(8), "");
    EXPECT_THROW(tree.Insert(8, 800), OperationException);
    EXPECT_EQ(tree.Count(), 1);
    EXPECT_EQ(tree.Get(8), 80);
    EXPECT_TRUE(tree.IsValidSearchTree());
}

TEST(SearchTreeTests, MaintainsOrderAndRejectsDuplicateKey) {
    RecordProperty("description", "Дерево поиска: вставка, повторы и проверка порядка");
    BinaryTree<int, int> t;
    for (int v : {8, 4, 12, 10, 14})
        t.Insert(v, v);
    ASSERT_THROW(t.Insert(4, 400), OperationException);
    ASSERT_TRUE(t.IsValidSearchTree() && t.Count() == 5 && t.Get(4) == 4);
    ASSERT_TRUE(t.Contains(4) && !t.Contains(6));
    ASSERT_TRUE(t.Erase(4) && !t.Contains(4));
}

TEST(SearchTreeTests, ErasesNodesWithDifferentChildCounts) {
    RecordProperty("description", "Дерево поиска: удаление узлов с разным числом детей");
    auto t = Example();
    for (int v : {8, 2, 4, 12, 10, 6, 14}) {
        ASSERT_TRUE(t.Erase(v));
        ASSERT_TRUE(t.IsValidSearchTree());
        ASSERT_FALSE(t.Contains(v));
    }
    ASSERT_TRUE(t.Empty());
}

TEST(SearchTreeTests, BalancesLongChain) {
    RecordProperty("description", "Дерево поиска: уменьшение высоты при балансировке");
    BinaryTree<int, int> t;
    for (int i = 0; i < 1000; ++i)
        t.Insert(i, i);
    ASSERT_EQ(t.Height(), 1000);
    const auto nodes = t.GetNodes(TraversalOrder::LKR);
    DynamicArray<int> before(nodes.GetSize());
    for (int i = 0; i < nodes.GetSize(); ++i)
        before[i] = nodes.At(i)->value;
    t.Balance();
    ASSERT_TRUE(t.Height() <= 10 && t.IsValidSearchTree());
    const auto nodes2 = t.GetNodes(TraversalOrder::LKR);
    DynamicArray<int> after(nodes2.GetSize());
    for (int i = 0; i < nodes2.GetSize(); ++i)
        after[i] = nodes2.At(i)->value;
    ExpectSame(before, after);
}

TEST(SearchTreeTests, BalancesEqualValues) {
    RecordProperty("description", "Дерево поиска: балансировка одинаковых значений");
    BinaryTree<int, int> t;
    for (int i = 0; i < 100; ++i)
        t.Insert(i, 3);
    t.Balance();
    ASSERT_TRUE(t.IsValidSearchTree() && t.Height() <= 7);
    for (int i = 0; i < 100; ++i)
        ASSERT_TRUE(t.Get(i) == 3 && t.Erase(i));
    ASSERT_TRUE(t.Empty());
}

TEST(SearchTreeTests, PreservesSearchOrderAcrossOperations) {
    RecordProperty("description", "Преобразование, фильтр и слияние сохраняют порядок ключей");
    auto t = Example();
    auto m = t.Map<int>([](int x) { return -x; });
    ASSERT_TRUE(m.IsValidSearchTree());
    const auto nodes1 = m.GetNodes();
    DynamicArray<int> keys1(nodes1.GetSize());
    for (int i = 0; i < nodes1.GetSize(); ++i)
        keys1[i] = nodes1.At(i)->key;
    const auto nodes2 = t.GetNodes();
    DynamicArray<int> keys2(nodes2.GetSize());
    for (int i = 0; i < nodes2.GetSize(); ++i)
        keys2[i] = nodes2.At(i)->key;
    ExpectSame(keys1, keys2);
    auto w = t.Where([](int key, int) { return key > 5; });
    ASSERT_TRUE(w.IsValidSearchTree());
    BinaryTree<int, int> other;
    other.Insert(5, 50);
    auto b = t + other;
    ASSERT_TRUE(b.Count() == 8 && b.Get(5) == 50 && b.IsValidSearchTree());
}

TEST(SearchTreeTests, OrdersByKey) {
    RecordProperty("description", "Упорядочивание по ключам при противоположном порядке значений");
    BinaryTree<int, std::string> tree;
    tree.Insert(20, "а");
    tree.Insert(10, "я");
    tree.Insert(30, "б");
    ASSERT_TRUE(tree.GetNodeByPath("L").key == 10 && tree.GetNodeByPath("L").value == "я");
    ASSERT_TRUE(tree.GetNodeByPath("R").key == 30 && tree.Get(20) == "а");
    ASSERT_TRUE(tree.IsValidSearchTree() && tree.FindPathByKey(10) == "L");
    ASSERT_FALSE(tree.Contains(99));
    ASSERT_THROW(tree.Get(99), PathException);
}

TEST(SearchTreeTests, UpdatesValueWithoutChangingShape) {
    RecordProperty("description", "Изменение значения сохраняет ключи и форму дерева поиска");
    auto tree = Example();
    const auto nodes1 = tree.GetNodes();
    DynamicArray<int> keys1(nodes1.GetSize());
    for (int i = 0; i < nodes1.GetSize(); ++i)
        keys1[i] = nodes1.At(i)->key;
    const auto path = tree.FindPathByKey(4);
    tree.SetValue(4, -999);
    const auto nodes2 = tree.GetNodes();
    DynamicArray<int> keys2(nodes2.GetSize());
    for (int i = 0; i < nodes2.GetSize(); ++i)
        keys2[i] = nodes2.At(i)->key;
    ExpectSame(keys1, keys2);
    ASSERT_TRUE(tree.Get(4) == -999 && tree.FindPathByKey(4) == path && tree.IsValidSearchTree());
    ASSERT_FALSE(tree.Contains(-999));
    ASSERT_THROW(tree.SetValue(100, 1), PathException);
    ASSERT_EQ(tree.Count(), 7);
}

TEST(SearchTreeTests, RejectsDuplicateKeysAcceptsEqualValues) {
    RecordProperty("description", "Повтор ключа отклоняется, одинаковые значения допускаются");
    BinaryTree<int, std::string> tree;
    tree.Insert(5, "одинаково");
    tree.Insert(2, "одинаково");
    ICollection<int, std::string> &collection = tree;
    ASSERT_THROW(collection.Add(2, "другие данные"), OperationException);
    ASSERT_TRUE(tree.Count() == 2 && tree.Get(2) == "одинаково" && tree.Get(5) == "одинаково");
    const auto before = tree;
    ASSERT_THROW(tree.Insert(5, "другие данные"), OperationException);
    EXPECT_EQ(tree, before);
}

TEST(SearchTreeTests, MovesSuccessorPairOnErase) {
    RecordProperty("description", "При удалении корня сохраняются данные преемника и его правое поддерево");
    BinaryTree<int, std::string> tree;
    for (int key : {20, 10, 40, 30, 50, 25, 35, 27})
        tree.Insert(key, "данные " + std::to_string(key));
    ASSERT_TRUE(tree.Erase(20));
    ASSERT_NE(tree.Root(), nullptr);
    EXPECT_EQ(tree.Root()->key, 25);
    EXPECT_EQ(tree.GetNodeByPath("RLL").key, 27);
    EXPECT_EQ(tree.Count(), 7);
    EXPECT_FALSE(tree.Contains(20));
    EXPECT_TRUE(tree.IsValidSearchTree());
    for (int key : {10, 40, 30, 50, 25, 35, 27})
        ASSERT_EQ(tree.Get(key), "данные " + std::to_string(key));
}

TEST(SearchTreeTests, PromotesOnlyChildOnRootErase) {
    RecordProperty("description", "Единственный левый или правый ребёнок заменяет удалённый корень");
    for (int step : {-1, 1}) {
        SCOPED_TRACE(step);
        BinaryTree<int, std::string> tree;
        tree.Insert(2, "корень");
        tree.Insert(2 + step, "ребёнок");
        tree.Insert(2 + 2 * step, "внук");
        ASSERT_TRUE(tree.Erase(2));
        ASSERT_NE(tree.Root(), nullptr);
        EXPECT_EQ(tree.Root()->key, 2 + step);
        EXPECT_EQ(tree.Root()->value, "ребёнок");
        EXPECT_EQ(tree.GetNodeByPath(step < 0 ? "L" : "R").value, "внук"); 
        EXPECT_EQ(tree.Count(), 2);
        EXPECT_FALSE(tree.Contains(2));
        EXPECT_TRUE(tree.IsValidSearchTree());
    }
}

TEST(SearchTreeTests, PreservesPairsAcrossOperations) {
    RecordProperty("description", "Балансировка, копирование и слияние сохраняют пары");
    BinaryTree<int, int> tree;
    for (int i = 0; i < 80; ++i)
        tree.Insert(i, 1000 - i);
    const auto nodes1 = tree.GetNodes(TraversalOrder::LKR);
    DynamicArray<int> keys1(nodes1.GetSize());
    for (int i = 0; i < nodes1.GetSize(); ++i)
        keys1[i] = nodes1.At(i)->key;
    const auto nodes2 = tree.GetNodes(TraversalOrder::LKR);
    DynamicArray<int> values(nodes2.GetSize());
    for (int i = 0; i < nodes2.GetSize(); ++i)
        values[i] = nodes2.At(i)->value;
    tree.Balance();
    const auto nodes3 = tree.GetNodes(TraversalOrder::LKR);
    DynamicArray<int> aftervalues(nodes3.GetSize());
    for (int i = 0; i < nodes3.GetSize(); ++i)
        aftervalues[i] = nodes3.At(i)->value;
    const auto nodes4 = tree.GetNodes(TraversalOrder::LKR);
    DynamicArray<int> keys2(nodes4.GetSize());
    for (int i = 0; i < nodes4.GetSize(); ++i)
        keys2[i] = nodes4.At(i)->key;
    ExpectSame(keys1, keys2);
    ExpectSame(values, aftervalues);
    auto copy = tree;
    copy.SetValue(20, 1);
    ASSERT_TRUE(tree.Get(20) == 980 && copy.Get(20) == 1);
    ASSERT_THROW(tree.Merge(copy), OperationException);
    BinaryTree<int, int> tail;
    tail.Insert(80, 920);
    auto merged = tree.Merge(tail);
    ASSERT_TRUE(merged.Count() == 81 && merged.IsValidSearchTree());
    for (int i = 0; i < 81; ++i)
        ASSERT_EQ(merged.Get(i), 1000 - i);
}

TEST(SearchTreeTests, MapsValuesOnly) {
    RecordProperty("description", "Преобразование меняет только данные и сохраняет тип ключа");
    BinaryTree<std::string, int> tree;
    tree.Insert("Б", 9);
    tree.Insert("А", 200);
    tree.Insert("В", -1);
    auto mapped = tree.Map<std::string>([](int value) { return std::to_string(-value); });
    const auto nodes = tree.GetNodes();
    DynamicArray<std::string> keys(nodes.GetSize());
    for (int i = 0; i < nodes.GetSize(); ++i)
        keys[i] = nodes.At(i)->key;
    const auto nodesmap = mapped.GetNodes();
    DynamicArray<std::string> keysmap(nodes.GetSize());
    for (int i = 0; i < nodesmap.GetSize(); ++i)
        keysmap[i] = nodesmap.At(i)->key;
    ExpectSame(keysmap, keys);
    ASSERT_TRUE(mapped.IsValidSearchTree());
    ASSERT_TRUE(mapped.Get("А") == "-200" && tree.Get("А") == 200);
    ASSERT_EQ((BinaryTree<std::string, std::string>::FromString(mapped.ToString(), "{K}(L)[R]")), mapped);
}

TEST(SearchTreeTests, UsesCustomComparator) {
    RecordProperty("description", "Пользовательский компаратор сравнивает только ключи");
    struct Compare {
        bool descending = false;
        bool operator()(int a, int b) const { return descending ? a > b : a < b; }
    };
    using Tree = BinaryTree<int, Student, Compare>;
    Tree tree(Compare{true});
    tree.Insert(1, {999, "Первый", "2005", "Б1"});
    tree.Insert(3, {1, "Третий", "2005", "Б1"});
    tree.Insert(2, {10, "Второй", "2005", "Б1"});
    ASSERT_TRUE(tree.GetNodeByPath("L").key == 3 && tree.IsValidSearchTree());
    auto mapped = tree.Map<std::string>([](const Student &s) { return s.name; });
    ASSERT_TRUE(mapped.IsValidSearchTree() && mapped.Get(3) == "Третий");
    auto filtered = tree.Where([](int key, const Student &) { return key >= 2; });
    ASSERT_TRUE(filtered.IsValidSearchTree() && filtered.Count() == 2);
    EXPECT_EQ(filtered.GetNodes(TraversalOrder::LKR).At(0)->key, 3);
    mapped.Balance();
    ASSERT_EQ(mapped.GetNodes(TraversalOrder::LKR).At(0)->key, 3);
    Tree ascending(Compare{false});
    ascending.Insert(2, {20, "Данные", "2000", "Б1"});
    ascending.Insert(1, {100, "Другие", "2000", "Б1"});
    EXPECT_EQ(Tree::FromString(tree.ToString(), "{K}(L)[R]", Compare{true}), tree);
    EXPECT_EQ(Tree::FromParentList(tree.ToParentList(), Compare{true}), tree);
    EXPECT_EQ(Tree::FromString(ascending.ToString(), "{K}(L)[R]", Compare{false}), ascending);
    EXPECT_EQ(Tree::FromParentList(ascending.ToParentList(), Compare{false}), ascending);
}

TEST(SearchTreeTests, UsesComparatorEquivalence) {
    RecordProperty("description", "Эквивалентность ключей для поиска и вставки определяется компаратором");
    struct DecadeLess {
        bool operator()(int a, int b) const { return a / 10 < b / 10; }
    };
    BinaryTree<int, std::string, DecadeLess> tree;
    tree.Insert(21, "данные");
    ASSERT_THROW(tree.Insert(29, "повтор"), OperationException);
    ASSERT_TRUE(tree.Contains(29) && tree.Get(25) == "данные");
    tree.SetValue(20, "новые");
    ASSERT_TRUE(tree.Root()->key == 21 && tree.Get(28) == "новые");
    BinaryTree<int, std::string, DecadeLess> other;
    other.Insert(29, "другая пара");
    EXPECT_THROW(tree.Merge(other), OperationException);
    EXPECT_EQ(tree.Get(21), "новые");
    EXPECT_EQ(other.Get(29), "другая пара");
    ASSERT_TRUE(tree.Erase(27) && tree.Empty());
}

TEST(SearchTreeTests, FiltersByPairAndReducesValues) {
    RecordProperty("description", "Фильтр получает ключ и данные, свёртка получает значения");
    BinaryTree<int, int> tree;
    tree.Insert(1, 100);
    tree.Insert(2, -1000);
    tree.Insert(3, 7);
    auto filtered = tree.Where([](int key, int value) { return key >= 2 && value < 0; });
    ASSERT_TRUE(filtered.Count() == 1 && filtered.Get(2) == -1000);
    ASSERT_EQ(tree.Reduce(0, [](int sum, int value) { return sum + value; }), -893);
    const auto nodes = tree.GetNodes(TraversalOrder::LKR);
    ASSERT_EQ(nodes.At(0)->value, 100);
}

}
