#include "TestSupport.h"

namespace TreeTests {
void RunTreeOperationsTests(const TestCase &test) {
    test("Пустое дерево и операции над ним", [] {
        BinaryTree<int, int> t;
        Check(t.Count() == 0 && t.Height() == 0);
        Check(!t.Contains(3) && !t.Erase(3));
        Check(t.ToString() == "#");
        Check(t.Reduce(9, [](int a, int b) { return a + b; }) == 9);
        Check(t.Map([](int v) { return v; }).Empty());
        Check(t.ContainsSubtree(t));
        Throws<PathException>([&] { t.AtPath(""); });
    });
    test("Вставка по уровням и обход дерева", [] {
        auto t = Example();
        Check(t.Count() == 7 && t.Height() == 3);
        Check(t.AtPath("LR") == 6 && t.AtPath("RR") == 14);
    });
    test("Вставка по пути и занятая позиция", [] {
        BinaryTree<int, int> t;
        t.InsertAt("", 1, 1);
        t.InsertAt("R", 2, 2);
        t.InsertAt("RL", 3, 3);
        Check(t.AtPath("RL") == 3);
        Throws<PathException>([&] { t.InsertAt("R", 9, 9); });
        Throws<PathException>([&] { t.InsertAt("LL", 9, 9); });
        Check(t.Count() == 3);
    });
    test("Абсолютные, относительные пути и кириллица", [] {
        auto t = Example();
        Check(t.AtPath("/Л/П") == 6);
        Check(t.AtRelativePath("LL", "../../R/L") == 10);
        Check(t.AtRelativePath("LR", ".") == 6);
        Check(t.AtRelativePath("L", "/RR") == 14);
        Throws<PathException>([&] { t.AtRelativePath("", ".."); });
        Throws<PathException>([&] { t.AtPath("X"); });
        Throws<PathException>([&] { t.AtRelativePath("LLLL", "/R"); });
    });
    test("Глубокое копирование, присваивание и самоприсваивание", [] {
        auto t = Example();
        auto b = t;
        b.Erase(4);
        Check(t.Count() == 7 && b.Count() == 6);
        b = t;
        b = b;
        Check(b == t);
        auto c = std::move(b);
        Check(c == t && b.Empty());
    });
    test("Удаление корня, листа и отсутствующего ключа", [] {
        auto t = Example();
        Check(t.Erase(8) && t.Count() == 6 && !t.Contains(8));
        Check(t.Erase(2) && t.Count() == 5);
        Check(!t.Erase(100));
        BinaryTree<int, int> d;
        d.Insert(1, 1);
        Check(d.Erase(1) && d.Empty());
        d.Insert(1, 2);
        Check(d.Get(1) == 2);
    });
    test("Изменение количества узлов при удалении поддерева", [] {
        auto t = Example();
        Check(t.RemoveSubtree("L") == 3 && t.Count() == 4);
        Throws<PathException>([&] { t.RemoveSubtree("L"); });
        Check(t.RemoveSubtree("") == 4 && t.Empty());
    });
    test("Независимость извлечённого поддерева", [] {
        auto t = Example();
        auto s = t.Subtree(4);
        Check(s.Count() == 3 && s.AtPath("R") == 6);
        s.Erase(6);
        Check(t.Contains(6));
        Throws<PathException>([&] { t.Subtree(999); });
    });
    test("Проверка структуры и значений при поиске поддерева", [] {
        auto t = Example();
        Check(t.ContainsSubtree(t.Subtree(4)));
        BinaryTree<int, int> wrong;
        wrong.InsertAt("", 4, 4);
        wrong.InsertAt("R", 2, 2);
        wrong.InsertAt("L", 6, 6);
        Check(!t.ContainsSubtree(wrong));
        Check(t.ContainsSubtree(BinaryTree<int, int>{}));
    });
    test("Преобразование сохраняет форму и допускает смену типа", [] {
        auto t = Example();
        auto b = t.Map([](int x) { return std::to_string(x) + "!"; });
        Check(b.Count() == 7 && b.AtPath("LR") == "6!");
        Check(t.AtPath("LR") == 6);
    });
    test("Фильтрация и уплотнение подходящих значений", [] {
        auto t = Example();
        auto b = t.Where([](int key, int) { return key > 6; });
        Check(b.Count() == 4 && b.Contains(8) && b.Contains(14) && !b.Contains(6));
        Check(t.Where([](int, int) { return false; }).Empty());
    });
    test("Свёртка с выбранным обходом и начальным значением", [] {
        auto t = Example();
        Check(t.Reduce(1, [](int a, int b) { return a + b; }) == 57);
        Check(t.Reduce(
                  std::string{}, [](std::string s, int v) { return s + std::to_string(v) + ","; },
                  TraversalOrder::LKR) == "2,4,6,8,10,12,14,");
    });
    test("Слияние, операторы и пустые операнды", [] {
        auto a = Example();
        auto b = Example();
        b.SetValue(8, -8);
        Throws<OperationException>([&] { a + b; });
        Check(a == Example() && b.Count() == 7 && b.Get(8) == -8);
        Check((a + BinaryTree<int, int>{}).Count() == 7);
        a += {42, 42};
        Throws<OperationException>([&] { a += {42, 100}; });
        Check(a.Contains(42));
        Check(a != Example());
    });
    test("Вхождение поддерева учитывает ключи, данные и форму", [] {
        auto tree = Example();
        auto subtree = tree.Subtree(4);
        Check(tree.ContainsSubtree(subtree));
        subtree.SetValue(4, 400);
        Check(!tree.ContainsSubtree(subtree));
        BinaryTree<int, int> different;
        different.Insert(400, 4);
        different.Insert(200, 2);
        different.Insert(600, 6);
        Check(!tree.ContainsSubtree(different));
    });
}
}
