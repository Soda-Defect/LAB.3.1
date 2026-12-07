#include "TestSupport.h"

namespace TreeTests {

TEST(SearchTreeTests, MaintainsOrderAndRejectsDuplicateKey) {
    RecordProperty("description", "Дерево поиска: вставка, повторы и проверка порядка");
    BinaryTree<int, int> t(true);
    for (int v : {8, 4, 12, 10, 14})
        t.Insert(v, v);
    ASSERT_THROW(t.Insert(4, 400), OperationException);
    ASSERT_TRUE(t.ValidateSearch() && t.Count() == 5 && t.Get(4) == 4);
    ASSERT_TRUE(t.Contains(4) && !t.Contains(6));
    ASSERT_TRUE(t.Erase(4) && !t.Contains(4));
    ASSERT_THROW(t.InsertAt("LL", 2, 2), OperationException);
}

TEST(SearchTreeTests, ErasesNodesWithDifferentChildCounts) {
    RecordProperty("description", "Дерево поиска: удаление узлов с разным числом детей");
    auto t = Example(true);
    for (int v : {8, 2, 4, 12, 10, 6, 14}) {
        ASSERT_TRUE(t.Erase(v));
        ASSERT_TRUE(t.ValidateSearch());
        ASSERT_FALSE(t.Contains(v));
    }
    ASSERT_TRUE(t.Empty());
}

TEST(SearchTreeTests, BalancesLongChain) {
    RecordProperty("description", "Дерево поиска: уменьшение высоты при балансировке");
    BinaryTree<int, int> t(true);
    for (int i = 0; i < 1000; ++i)
        t.Insert(i, i);
    ASSERT_EQ(t.Height(), 1000);
    const auto before = t.Values(TraversalOrder::LKR);
    t.Balance();
    ASSERT_TRUE(t.Height() <= 10 && t.ValidateSearch());
    ExpectSame(before, t.Values(TraversalOrder::LKR));
}

TEST(SearchTreeTests, BalancesEqualValues) {
    RecordProperty("description", "Дерево поиска: балансировка одинаковых значений");
    BinaryTree<int, int> t(true);
    for (int i = 0; i < 100; ++i)
        t.Insert(i, 3);
    t.Balance();
    ASSERT_TRUE(t.ValidateSearch() && t.Height() <= 7);
    for (int i = 0; i < 100; ++i)
        ASSERT_TRUE(t.Get(i) == 3 && t.Erase(i));
    ASSERT_TRUE(t.Empty());
}

TEST(SearchTreeTests, PreservesSearchOrderAcrossOperations) {
    RecordProperty("description", "Преобразование, фильтр и слияние сохраняют порядок ключей");
    auto t = Example(true);
    auto m = t.Map([](int x) { return -x; });
    ASSERT_TRUE(m.IsSearchTree() && m.ValidateSearch());
    ExpectSame(m.Keys(), t.Keys());
    auto w = t.Where([](int key, int) { return key > 5; });
    ASSERT_TRUE(w.IsSearchTree() && w.ValidateSearch());
    BinaryTree<int, int> other;
    other.Insert(5, 50);
    auto b = t + other;
    ASSERT_TRUE(b.Count() == 8 && b.Get(5) == 50 && b.ValidateSearch());
}

TEST(SearchTreeTests, OrdersByKey) {
    RecordProperty("description", "Упорядочивание по ключам при противоположном порядке значений");
    BinaryTree<int, std::string> tree(true);
    tree.Insert(20, "а");
    tree.Insert(10, "я");
    tree.Insert(30, "б");
    ASSERT_TRUE(tree.NodeAt("L").key == 10 && tree.AtPath("L") == "я");
    ASSERT_TRUE(tree.NodeAt("R").key == 30 && tree.Get(20) == "а");
    ASSERT_TRUE(tree.ValidateSearch() && tree.FindPath(10) == "L");
    ASSERT_FALSE(tree.Contains(99));
    ASSERT_THROW(tree.Get(99), PathException);
}

TEST(SearchTreeTests, UpdatesValueWithoutChangingShape) {
    RecordProperty("description", "Изменение значения не меняет ключи, форму и режим дерева");
    auto tree = Example(true);
    const auto keys = tree.Keys();
    const auto path = tree.FindPath(4);
    tree.SetValue(4, -999);
    ExpectSame(keys, tree.Keys());
    ASSERT_TRUE(tree.Get(4) == -999 && tree.FindPath(4) == path && tree.ValidateSearch());
    ASSERT_FALSE(tree.Contains(-999));
    ASSERT_THROW(tree.SetValue(100, 1), PathException);
    ASSERT_EQ(tree.Count(), 7);
}

TEST(SearchTreeTests, RejectsDuplicateKeysAcceptsEqualValues) {
    RecordProperty("description", "Повтор ключа отклоняется, одинаковые значения допускаются");
    for (bool search : {false, true}) {
        BinaryTree<int, std::string> tree(search);
        tree.Insert(5, "одинаково");
        tree.Insert(2, "одинаково");
        ICollection<int, std::string> &collection = tree;
        ASSERT_THROW(collection.Add(2, "другие данные"), OperationException);
        ASSERT_TRUE(tree.Count() == 2 && tree.Get(2) == "одинаково" && tree.Get(5) == "одинаково");
        const auto entries = tree.LevelEntries();
        DynamicArray<BinaryTree<int, std::string>::Entry> input(3);
        input[0] = entries.At(0);
        input[1] = entries.At(1);
        input[2] = {5, "другие данные"};
        ASSERT_THROW(tree = tree.FromLevelOrder(input, search), OperationException);
        ExpectSame(tree.LevelEntries(), entries);
    }
    BinaryTree<int, std::string> tree;
    tree.InsertAt("", 0, "корень");
    tree.InsertAt("L", 1, "ветка");
    tree.InsertAt("R", 5, "правый");
    ASSERT_THROW(tree.InsertAt("LL", 5, "левый глубокий"), OperationException);
    ASSERT_TRUE(tree.Count() == 3 && tree.Get(5) == "правый" && tree.FindPath(5) == "R");
}

TEST(SearchTreeTests, MovesSuccessorPairOnErase) {
    RecordProperty("description", "Удаление узла переносит ключ и данные преемника вместе");
    BinaryTree<int, std::string> tree(true);
    for (int key : {20, 10, 40, 30, 50, 25, 35})
        tree.Insert(key, "данные " + std::to_string(key));
    ASSERT_TRUE(tree.Erase(20) && tree.Root()->key == 25 && tree.ValidateSearch());
    for (int key : {10, 40, 30, 50, 25, 35})
        ASSERT_EQ(tree.Get(key), "данные " + std::to_string(key));
    BinaryTree<int, std::string> ordinary;
    ordinary.Insert(1, "корень");
    ordinary.Insert(2, "левый");
    ordinary.Insert(3, "правый");
    ASSERT_TRUE(ordinary.Erase(1) && ordinary.Root()->key == 3 && ordinary.Get(3) == "правый");
    ASSERT_TRUE(ordinary.Get(2) == "левый" && !ordinary.Contains(1));
}

TEST(SearchTreeTests, PreservesPairsAcrossOperations) {
    RecordProperty("description", "Балансировка, копирование и слияние сохраняют пары");
    BinaryTree<int, int> tree(true);
    for (int i = 0; i < 80; ++i)
        tree.Insert(i, 1000 - i);
    const auto pairs = tree.Entries(TraversalOrder::LKR);
    tree.Balance();
    ExpectSame(pairs, tree.Entries(TraversalOrder::LKR));
    auto copy = tree;
    copy.SetValue(20, 1);
    ASSERT_TRUE(tree.Get(20) == 980 && copy.Get(20) == 1);
    ASSERT_THROW(tree.Merge(copy), OperationException);
    BinaryTree<int, int> tail;
    tail.Insert(80, 920);
    auto merged = tree.Merge(tail);
    ASSERT_TRUE(merged.Count() == 81 && merged.ValidateSearch());
    for (int i = 0; i < 81; ++i)
        ASSERT_EQ(merged.Get(i), 1000 - i);
}

TEST(SearchTreeTests, MapsValuesOnly) {
    RecordProperty("description", "Преобразование меняет только данные и сохраняет тип ключа");
    BinaryTree<std::string, int> tree(true);
    tree.Insert("Б", 9);
    tree.Insert("А", 200);
    tree.Insert("В", -1);
    auto mapped = tree.Map([](int value) { return std::to_string(-value); });
    ExpectSame(mapped.Keys(), tree.Keys());
    ASSERT_TRUE(mapped.IsSearchTree() && mapped.ValidateSearch());
    ASSERT_TRUE(mapped.Get("А") == "-200" && tree.Get("А") == 200);
    ASSERT_EQ((BinaryTree<std::string, std::string>::FromString(mapped.ToString(),
                                                           "{K}(L)[R]", true)), mapped);
}

TEST(SearchTreeTests, UsesCustomComparator) {
    RecordProperty("description", "Пользовательский компаратор сравнивает только ключи");
    struct Compare {
        bool descending = true;
        bool operator()(int a, int b) const { return descending ? a > b : a < b; }
    };
    BinaryTree<int, Student, Compare> tree(true, Compare{true});
    tree.Insert(1, {999, "Первый", "2005", "Б1"});
    tree.Insert(3, {1, "Третий", "2005", "Б1"});
    tree.Insert(2, {10, "Второй", "2005", "Б1"});
    ASSERT_TRUE(tree.NodeAt("L").key == 3 && tree.ValidateSearch());
    auto mapped = tree.Map([](const Student &s) { return s.name; });
    ASSERT_TRUE(mapped.ValidateSearch() && mapped.Get(3) == "Третий");
    auto filtered = tree.Where([](int key, const Student &) { return key >= 2; });
    ASSERT_TRUE(filtered.ValidateSearch() && filtered.Count() == 2);
    mapped.Balance();
    ASSERT_EQ(mapped.Keys(TraversalOrder::LKR).At(0), 3);
    BinaryTree<int, Student, Compare> ascending(true, Compare{false});
    ascending.Insert(2, {20, "Данные", "2000", "Б1"});
    ascending.Insert(1, {100, "Другие", "2000", "Б1"});
    ASSERT_EQ((BinaryTree<int, Student, Compare>::FromString(ascending.ToString(), "{K}(L)[R]",
                                                        true, Compare{false})), ascending);
    ASSERT_EQ((BinaryTree<int, Student, Compare>::FromParentList(ascending.ToParentList(), true,
                                                            Compare{false})), ascending);
}

TEST(SearchTreeTests, UsesComparatorEquivalence) {
    RecordProperty("description", "Эквивалентность ключей для поиска и вставки определяется компаратором");
    struct DecadeLess {
        bool operator()(int a, int b) const { return a / 10 < b / 10; }
    };
    for (bool search : {false, true}) {
        BinaryTree<int, std::string, DecadeLess> tree(search);
        tree.Insert(21, "данные");
        ASSERT_THROW(tree.Insert(29, "повтор"), OperationException);
        ASSERT_TRUE(tree.Contains(29) && tree.Get(25) == "данные");
        tree.SetValue(20, "новые");
        ASSERT_TRUE(tree.Root()->key == 21 && tree.Get(28) == "новые");
        ASSERT_TRUE(tree.Erase(27) && tree.Empty());
    }
}

TEST(SearchTreeTests, FiltersByPairAndReducesValues) {
    RecordProperty("description", "Фильтр получает ключ и данные, свёртка получает значения");
    BinaryTree<int, int> tree(true);
    tree.Insert(1, 100);
    tree.Insert(2, -1000);
    tree.Insert(3, 7);
    auto filtered = tree.Where([](int key, int value) { return key >= 2 && value < 0; });
    ASSERT_TRUE(filtered.Count() == 1 && filtered.Get(2) == -1000);
    ASSERT_EQ(tree.Reduce(0, [](int sum, int value) { return sum + value; }), -893);
    ASSERT_EQ(tree.Values(TraversalOrder::LKR).At(0), 100);
}

}
