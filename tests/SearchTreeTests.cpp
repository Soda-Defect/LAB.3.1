#include "TestSupport.h"

namespace TreeTests {
void RunSearchTreeTests(const TestCase &test) {
    test("Дерево поиска: вставка, повторы и проверка порядка", [] {
        BinaryTree<int, int> t(true);
        for (int v : {8, 4, 12, 10, 14})
            t.Insert(v, v);
        Throws<OperationException>([&] { t.Insert(4, 400); });
        Check(t.ValidateSearch() && t.Count() == 5 && t.Get(4) == 4);
        Check(t.Contains(4) && !t.Contains(6));
        Check(t.Erase(4) && !t.Contains(4));
        Throws<OperationException>([&] { t.InsertAt("LL", 2, 2); });
    });
    test("Дерево поиска: удаление узлов с разным числом детей", [] {
        auto t = Example(true);
        for (int v : {8, 2, 4, 12, 10, 6, 14}) {
            Check(t.Erase(v));
            Check(t.ValidateSearch());
            Check(!t.Contains(v));
        }
        Check(t.Empty());
    });
    test("Дерево поиска: уменьшение высоты при балансировке", [] {
        BinaryTree<int, int> t(true);
        for (int i = 0; i < 1000; ++i)
            t.Insert(i, i);
        Check(t.Height() == 1000);
        const auto before = t.Values(TraversalOrder::LKR);
        t.Balance();
        Check(t.Height() <= 10 && t.ValidateSearch());
        Same(before, t.Values(TraversalOrder::LKR));
    });
    test("Дерево поиска: балансировка одинаковых значений", [] {
        BinaryTree<int, int> t(true);
        for (int i = 0; i < 100; ++i)
            t.Insert(i, 3);
        t.Balance();
        Check(t.ValidateSearch() && t.Height() <= 7);
        for (int i = 0; i < 100; ++i)
            Check(t.Get(i) == 3 && t.Erase(i));
        Check(t.Empty());
    });
    test("Преобразование, фильтр и слияние сохраняют порядок ключей", [] {
        auto t = Example(true);
        auto m = t.Map([](int x) { return -x; });
        Check(m.IsSearchTree() && m.ValidateSearch());
        Same(m.Keys(), t.Keys());
        auto w = t.Where([](int key, int) { return key > 5; });
        Check(w.IsSearchTree() && w.ValidateSearch());
        BinaryTree<int, int> other;
        other.Insert(5, 50);
        auto b = t + other;
        Check(b.Count() == 8 && b.Get(5) == 50 && b.ValidateSearch());
    });
    test("Упорядочивание по ключам при противоположном порядке значений", [] {
        BinaryTree<int, std::string> tree(true);
        tree.Insert(20, "а");
        tree.Insert(10, "я");
        tree.Insert(30, "б");
        Check(tree.NodeAt("L").key == 10 && tree.AtPath("L") == "я");
        Check(tree.NodeAt("R").key == 30 && tree.Get(20) == "а");
        Check(tree.ValidateSearch() && tree.FindPath(10) == "L");
        Check(!tree.Contains(99));
        Throws<PathException>([&] { tree.Get(99); });
    });
    test("Изменение значения не меняет ключи, форму и режим дерева", [] {
        auto tree = Example(true);
        const auto keys = tree.Keys();
        const auto path = tree.FindPath(4);
        tree.SetValue(4, -999);
        Same(keys, tree.Keys());
        Check(tree.Get(4) == -999 && tree.FindPath(4) == path && tree.ValidateSearch());
        Check(!tree.Contains(-999));
        Throws<PathException>([&] { tree.SetValue(100, 1); });
        Check(tree.Count() == 7);
    });
    test("Повтор ключа отклоняется, одинаковые значения допускаются", [] {
        for (bool search : {false, true}) {
            BinaryTree<int, std::string> tree(search);
            tree.Insert(5, "одинаково");
            tree.Insert(2, "одинаково");
            ICollection<int, std::string> &collection = tree;
            Throws<OperationException>([&] { collection.Add(2, "другие данные"); });
            Check(tree.Count() == 2 && tree.Get(2) == "одинаково" && tree.Get(5) == "одинаково");
            const auto entries = tree.LevelEntries();
            DynamicArray<BinaryTree<int, std::string>::Entry> input(3);
            input[0] = entries.At(0);
            input[1] = entries.At(1);
            input[2] = {5, "другие данные"};
            Throws<OperationException>([&] { tree = tree.FromLevelOrder(input, search); });
            Same(tree.LevelEntries(), entries);
        }
        BinaryTree<int, std::string> tree;
        tree.InsertAt("", 0, "корень");
        tree.InsertAt("L", 1, "ветка");
        tree.InsertAt("R", 5, "правый");
        Throws<OperationException>([&] { tree.InsertAt("LL", 5, "левый глубокий"); });
        Check(tree.Count() == 3 && tree.Get(5) == "правый" && tree.FindPath(5) == "R");
    });
    test("Удаление узла переносит ключ и данные преемника вместе", [] {
        BinaryTree<int, std::string> tree(true);
        for (int key : {20, 10, 40, 30, 50, 25, 35})
            tree.Insert(key, "данные " + std::to_string(key));
        Check(tree.Erase(20) && tree.Root()->key == 25 && tree.ValidateSearch());
        for (int key : {10, 40, 30, 50, 25, 35})
            Check(tree.Get(key) == "данные " + std::to_string(key));
        BinaryTree<int, std::string> ordinary;
        ordinary.Insert(1, "корень");
        ordinary.Insert(2, "левый");
        ordinary.Insert(3, "правый");
        Check(ordinary.Erase(1) && ordinary.Root()->key == 3 && ordinary.Get(3) == "правый");
        Check(ordinary.Get(2) == "левый" && !ordinary.Contains(1));
    });
    test("Балансировка, копирование и слияние сохраняют пары", [] {
        BinaryTree<int, int> tree(true);
        for (int i = 0; i < 80; ++i)
            tree.Insert(i, 1000 - i);
        const auto pairs = tree.Entries(TraversalOrder::LKR);
        tree.Balance();
        Same(pairs, tree.Entries(TraversalOrder::LKR));
        auto copy = tree;
        copy.SetValue(20, 1);
        Check(tree.Get(20) == 980 && copy.Get(20) == 1);
        Throws<OperationException>([&] { tree.Merge(copy); });
        BinaryTree<int, int> tail;
        tail.Insert(80, 920);
        auto merged = tree.Merge(tail);
        Check(merged.Count() == 81 && merged.ValidateSearch());
        for (int i = 0; i < 81; ++i)
            Check(merged.Get(i) == 1000 - i);
    });
    test("Преобразование меняет только данные и сохраняет тип ключа", [] {
        BinaryTree<std::string, int> tree(true);
        tree.Insert("Б", 9);
        tree.Insert("А", 200);
        tree.Insert("В", -1);
        auto mapped = tree.Map([](int value) { return std::to_string(-value); });
        Same(mapped.Keys(), tree.Keys());
        Check(mapped.IsSearchTree() && mapped.ValidateSearch());
        Check(mapped.Get("А") == "-200" && tree.Get("А") == 200);
        Check(BinaryTree<std::string, std::string>::FromString(mapped.ToString(),
                                                               "{K}(L)[R]", true) == mapped);
    });
    test("Пользовательский компаратор сравнивает только ключи", [] {
        struct Compare {
            bool descending = true;
            bool operator()(int a, int b) const { return descending ? a > b : a < b; }
        };
        BinaryTree<int, Student, Compare> tree(true, Compare{true});
        tree.Insert(1, {999, "Первый", "2005", "Б1"});
        tree.Insert(3, {1, "Третий", "2005", "Б1"});
        tree.Insert(2, {10, "Второй", "2005", "Б1"});
        Check(tree.NodeAt("L").key == 3 && tree.ValidateSearch());
        auto mapped = tree.Map([](const Student &s) { return s.name; });
        Check(mapped.ValidateSearch() && mapped.Get(3) == "Третий");
        auto filtered = tree.Where([](int key, const Student &) { return key >= 2; });
        Check(filtered.ValidateSearch() && filtered.Count() == 2);
        mapped.Balance();
        Check(mapped.Keys(TraversalOrder::LKR).At(0) == 3);
        BinaryTree<int, Student, Compare> ascending(true, Compare{false});
        ascending.Insert(2, {20, "Данные", "2000", "Б1"});
        ascending.Insert(1, {100, "Другие", "2000", "Б1"});
        Check(BinaryTree<int, Student, Compare>::FromString(ascending.ToString(), "{K}(L)[R]",
                                                            true, Compare{false}) == ascending);
        Check(BinaryTree<int, Student, Compare>::FromParentList(ascending.ToParentList(), true,
                                                                Compare{false}) == ascending);
    });
    test("Эквивалентность ключей для поиска и вставки определяется компаратором", [] {
        struct DecadeLess {
            bool operator()(int a, int b) const { return a / 10 < b / 10; }
        };
        for (bool search : {false, true}) {
            BinaryTree<int, std::string, DecadeLess> tree(search);
            tree.Insert(21, "данные");
            Throws<OperationException>([&] { tree.Insert(29, "повтор"); });
            Check(tree.Contains(29) && tree.Get(25) == "данные");
            tree.SetValue(20, "новые");
            Check(tree.Root()->key == 21 && tree.Get(28) == "новые");
            Check(tree.Erase(27) && tree.Empty());
        }
    });
    test("Фильтр получает ключ и данные, свёртка получает значения", [] {
        BinaryTree<int, int> tree(true);
        tree.Insert(1, 100);
        tree.Insert(2, -1000);
        tree.Insert(3, 7);
        auto filtered = tree.Where([](int key, int value) { return key >= 2 && value < 0; });
        Check(filtered.Count() == 1 && filtered.Get(2) == -1000);
        Check(tree.Reduce(0, [](int sum, int value) { return sum + value; }) == -893);
        Check(tree.Values(TraversalOrder::LKR).At(0) == 100);
    });
}
}
