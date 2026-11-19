#include "TestRunner.h"
#include "BinaryTree.h"
#include "ShrdPtr.h"
#include <chrono>
#include <random>

namespace {
struct TrackedValue {
    inline static int alive = 0;
    int value = 0;
    TrackedValue() {
        ++alive;
    }
    explicit TrackedValue(int v) : value(v) {
        ++alive;
    }
    TrackedValue(const TrackedValue &other) : value(other.value) {
        ++alive;
    }
    TrackedValue &operator=(const TrackedValue &) = default;
    ~TrackedValue() {
        --alive;
    }
    bool operator==(const TrackedValue &other) const {
        return value == other.value;
    }
    bool operator<(const TrackedValue &other) const {
        return value < other.value;
    }
};
void Check(bool condition, const std::string &message = "Условие проверки не выполнено") {
    if (!condition)
        throw OperationException(message);
}
template <class E, class F> void Throws(F action) {
    try {
        action();
    } catch (const E &) {
        return;
    }
    throw OperationException("Ожидаемое исключение не возникло");
}
template <class T> void Same(const DynamicArray<T> &a, const DynamicArray<T> &b) {
    Check(a.GetSize() == b.GetSize(), "Размеры не совпадают");
    for (int i = 0; i < a.GetSize(); ++i)
        Check(a.At(i) == b.At(i), "Значения не совпадают по индексу " + std::to_string(i));
}
BinaryTree<int> Example(bool search = false) {
    int a[] = {8, 4, 12, 2, 6, 10, 14};
    DynamicArray<int> values(a, 7);
    return BinaryTree<int>::FromLevelOrder(values, search);
}
template <class T> void TypeRoundtrip(const T &a, const T &b) {
    BinaryTree<T> tree;
    tree.Insert(a);
    tree.Insert(b);
    Check(tree.Contains(b));
    auto copy = BinaryTree<T>::FromString(tree.ToString());
    Check(copy == tree);
    Check(BinaryTree<T>::FromParentList(tree.ToParentList()) == tree);
    auto mapped = tree.Map([](const T &v) { return v; });
    Check(mapped == tree);
    Check(tree.Where([](const T &) { return true; }).Count() == 2);
    Check(tree.Reduce(0, [](int n, const T &) { return n + 1; }) == 2);
    BinaryTree<T> bst(true);
    bst.Insert(a);
    bst.Insert(b);
    bst.Balance();
    Check(bst.ValidateSearch());
    Check(bst.Contains(a));
    Check(bst.Erase(a));
}
}
ArrayBuffer<TestResult> RunAllTests(const std::function<void(const TestResult &)> &progress,
                                    const std::atomic_bool *cancel) {
    ArrayBuffer<TestResult> results;
    auto test = [&](const std::string &name, const std::function<void()> &action) {
        if (cancel && cancel->load())
            return;
        TestResult r;
        r.name = name;
        const auto start = std::chrono::steady_clock::now();
        try {
            action();
            r.passed = true;
            r.details = "Успешно";
        } catch (const std::exception &e) {
            r.details = e.what();
        } catch (...) {
            r.details = "Неизвестное исключение";
        }
        r.milliseconds =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                .count();
        results.Push(r);
        if (progress)
            progress(r);
    };
    test("Пустое дерево и операции над ним", [] {
        BinaryTree<int> t;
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
    const char *orderNames[] = {"КЛП", "КПЛ", "ЛПК", "ЛКП", "ПЛК", "ПКЛ"};
    const int orders[6][7] = {{8, 4, 2, 6, 12, 10, 14}, {8, 12, 14, 10, 4, 6, 2},
                              {2, 6, 4, 10, 14, 12, 8}, {2, 4, 6, 8, 10, 12, 14},
                              {14, 10, 12, 6, 2, 4, 8}, {14, 12, 10, 8, 6, 4, 2}};
    for (int o = 0; o < 6; ++o)
        test(std::string("Обход ") + orderNames[o], [&, o] {
            auto actual = Example().Values(static_cast<TraversalOrder>(o));
            for (int i = 0; i < 7; ++i)
                Check(actual[i] == orders[o][i]);
        });
    test("Вставка по пути и занятая позиция", [] {
        BinaryTree<int> t;
        t.InsertAt("", 1);
        t.InsertAt("R", 2);
        t.InsertAt("RL", 3);
        Check(t.AtPath("RL") == 3);
        Throws<PathException>([&] { t.InsertAt("R", 9); });
        Throws<PathException>([&] { t.InsertAt("LL", 9); });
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
    test("Удаление корня, листа, отсутствующего значения и повтора", [] {
        auto t = Example();
        Check(t.Erase(8) && t.Count() == 6 && !t.Contains(8));
        Check(t.Erase(2) && t.Count() == 5);
        Check(!t.Erase(100));
        BinaryTree<int> d;
        d.Insert(1);
        d.Insert(1);
        Check(d.Erase(1) && d.Count() == 1 && d.Contains(1));
        Check(d.Erase(1) && d.Empty());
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
        BinaryTree<int> wrong;
        wrong.InsertAt("", 4);
        wrong.InsertAt("R", 2);
        wrong.InsertAt("L", 6);
        Check(!t.ContainsSubtree(wrong));
        Check(t.ContainsSubtree(BinaryTree<int>{}));
    });
    test("Преобразование сохраняет форму и допускает смену типа", [] {
        auto t = Example();
        auto b = t.Map([](int x) { return std::to_string(x) + "!"; });
        Check(b.Count() == 7 && b.AtPath("LR") == "6!");
        Check(t.AtPath("LR") == 6);
    });
    test("Фильтрация и уплотнение подходящих значений", [] {
        auto t = Example();
        auto b = t.Where([](int v) { return v > 6; });
        Check(b.Count() == 4 && b.Contains(8) && b.Contains(14) && !b.Contains(6));
        Check(t.Where([](int) { return false; }).Empty());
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
        auto b = a + a;
        Check(b.Count() == 14);
        Check((a + BinaryTree<int>{}).Count() == 7);
        a += 42;
        Check(a.Contains(42));
        Check(a != Example());
    });
    test("Дерево поиска: вставка, повторы и проверка порядка", [] {
        BinaryTree<int> t(true);
        for (int v : {8, 4, 12, 4, 10, 14})
            t.Insert(v);
        Check(t.ValidateSearch() && t.Count() == 6);
        Check(t.Contains(4) && !t.Contains(6));
        Check(t.Erase(4) && t.Contains(4));
        Throws<OperationException>([&] { t.InsertAt("LL", 2); });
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
        BinaryTree<int> t(true);
        for (int i = 0; i < 1000; ++i)
            t.Insert(i);
        Check(t.Height() == 1000);
        const auto before = t.Values(TraversalOrder::LKR);
        t.Balance();
        Check(t.Height() <= 10 && t.ValidateSearch());
        Same(before, t.Values(TraversalOrder::LKR));
    });
    test("Дерево поиска: балансировка одинаковых значений", [] {
        BinaryTree<int> t(true);
        for (int i = 0; i < 100; ++i)
            t.Insert(3);
        t.Balance();
        Check(t.ValidateSearch() && t.Height() <= 7);
        while (t.Erase(3)) {
        }
        Check(t.Empty());
    });
    test("Преобразование сбрасывает режим поиска; фильтр и слияние сохраняют", [] {
        auto t = Example(true);
        auto m = t.Map([](int x) { return -x; });
        Check(!m.IsSearchTree());
        auto w = t.Where([](int x) { return x > 5; });
        Check(w.IsSearchTree() && w.ValidateSearch());
        auto b = t + t;
        Check(b.Count() == 14 && b.ValidateSearch());
    });
    for (int o = 0; o < 6; ++o)
        test(std::string("Сохранение и чтение: обход ") + orderNames[o], [o] {
            auto t = Example();
            auto order = static_cast<TraversalOrder>(o);
            Check(BinaryTree<int>::FromString(t.ToString(order), order) == t);
        });
    test("Пользовательский формат и символы Юникода", [] {
        auto t = Example();
        for (auto f : {"{К}(Л)[П]", "[R]{K}(L)", "<L>(R){K}"}) {
            Check(BinaryTree<int>::FromString(t.ToString(f), f) == t);
        }
        Check(BinaryTree<int>::FromString(t.ToString("{L](K)[R}"), "{L](K)[R}") == t);
    });
    test("Строки со скобками, Юникодом, переносом и нулевым байтом", [] {
        BinaryTree<std::string> t;
        t.Insert(std::string("#{}[]():\n\0abc", 14));
        t.Insert("Привет мир");
        t.Insert("");
        Check(BinaryTree<std::string>::FromString(t.ToString("[R](K){L}"), "[R](K){L}") == t);
        Check(BinaryTree<std::string>::FromParentList(t.ToParentList()) == t);
    });
    test("Отклонение некорректного формата", [] {
        for (auto f : {"", "KLR", "{K}(K)[R]", "{X}(L)[R]", "aKb(L)[R]"})
            Throws<ParseException>([&] { Example().ToString(f); });
    });
    test("Отклонение некорректного текста дерева", [] {
        for (auto s : {"", "{1:8}(#)", "{99:8}(#)[#]", "{1:x}(#)[#]", "#extra",
                       "{999999999999999999999999:1}(#)[#]"})
            Throws<ParseException>([&] { BinaryTree<int>::FromString(s); });
    });
    test("Отклонение нарушенного порядка дерева поиска при чтении", [] {
        BinaryTree<int> t;
        t.Insert(1);
        t.Insert(9);
        Throws<ParseException>(
            [&] { BinaryTree<int>::FromString(t.ToString(), "{K}(L)[R]", true); });
        Throws<ParseException>([&] { BinaryTree<int>::FromParentList(t.ToParentList(), true); });
    });
    test("Список «узел–родитель»: чтение и произвольный порядок записей", [] {
        auto t = Example();
        Check(BinaryTree<int>::FromParentList(t.ToParentList()) == t);
        auto b =
            BinaryTree<int>::FromParentList("BT_PAIRS 1 3\n2 0 R 1:3\n0 -1 K 1:1\n1 0 L 1:2\n");
        Check(b.AtPath("R") == 3 && b.Count() == 3);
        Check(BinaryTree<int>::FromParentList("BT_PAIRS 1 0\n").Empty());
    });
    test("Список «узел–родитель»: неверные номера, повторы, корни и позиции", [] {
        for (auto s : {"BT_PAIRS 1 1\n0 0 L 1:1\n", "BT_PAIRS 1 2\n0 -1 K 1:1\n0 0 L 1:2\n",
                       "BT_PAIRS 1 2\n0 -1 K 1:1\n1 -1 K 1:2\n",
                       "BT_PAIRS 1 3\n0 -1 K 1:1\n1 0 L 1:2\n2 0 L 1:3\n",
                       "BT_PAIRS 1 1\n1 -1 K 1:1\n", "BT_PAIRS 1 0\nextra"})
            Throws<ParseException>([&] { BinaryTree<int>::FromParentList(s); });
    });
    test("Список «узел–родитель»: несвязность, цикл и обрыв данных", [] {
        Throws<ParseException>([] {
            BinaryTree<int>::FromParentList("BT_PAIRS 1 3\n0 -1 K 1:1\n1 2 L 1:2\n2 1 R 1:3\n");
        });
        Throws<ParseException>(
            [] { BinaryTree<int>::FromParentList("BT_PAIRS 1 1\n0 -1 K 12:abc\n"); });
    });
    for (int o = 0; o < 6; ++o)
        test(std::string("Прошивка: следующий и предыдущий узлы, обход ") + orderNames[o],
             [o] {
                 auto t = Example();
                 auto order = static_cast<TraversalOrder>(o);
                 auto threaded = t.Thread(order);
                 Same(threaded.Values(), t.Values(order));
                 int p = threaded.last;
                 for (int i = t.Count() - 1; i >= 0; --i) {
                     Check(p == i);
                     p = threaded.nodes[p].previous;
                 }
                 Check(p == -1);
                 for (int i = 0; i < t.Count(); ++i) {
                     const auto &n = threaded.nodes[i];
                     if (n.leftIsThread)
                         Check(n.left == n.previous);
                     if (n.rightIsThread)
                         Check(n.right == n.next);
                 }
                 t.Clear();
                 Check(threaded.Values().GetSize() == 7);
             });
    test("Пустая прошивка и правила работы перечислителя", [] {
        BinaryTree<int> empty;
        Check(empty.Thread().first == -1);
        auto e = Example().GetEnumerator(TraversalOrder::LKR);
        Throws<IndexOutOFBoundsException>([&] { e->Current(); });
        int n = 0;
        while (e->MoveNext()) {
            ++n;
            Check(e->Current() == 2 * n);
        }
        Check(n == 7 && !e->MoveNext());
        Throws<IndexOutOFBoundsException>([&] { e->Current(); });
        e->Reset();
        Check(e->MoveNext() && e->Current() == 2);
    });
    test("Полиморфная работа через интерфейс коллекции", [] {
        UnqPtr<ICollection<int>> c = make_unq<BinaryTree<int>>();
        c->Add(9);
        Check(c->Contains(9) && c->Count() == 1);
        Check(c->Remove(9));
        c->Clear();
    });
    test("Хранение целых чисел", [] { TypeRoundtrip<int>(-3, 42); });
    test("Хранение вещественных чисел", [] {
        TypeRoundtrip<double>(-1.25, 2.75);
        Throws<ParseException>([] { ValueCodec<double>::Decode("nan"); });
        Throws<ParseException>([] { ValueCodec<double>::Decode("1.2garbage"); });
    });
    test("Комплексные числа и лексикографическое сравнение", [] {
        TypeRoundtrip<std::complex<double>>({-2, 5}, {1, -4});
        Throws<ParseException>([] { ValueCodec<std::complex<double>>::Decode("1"); });
    });
    test("Хранение строк", [] { TypeRoundtrip<std::string>("alpha", "два слова"); });
    test("Указатели на функции и вычисление значений", [] {
        TypeRoundtrip<FunctionValue>(FunctionValue("sin"), FunctionValue("square"));
        Check(FunctionValue("square")(3) == 9 && FunctionValue("increment")(5) == 6);
        Throws<ParseException>([] { FunctionValue("unknown"); });
    });
    test("Хранение студентов", [] {
        TypeRoundtrip<Student>({1, "Иван Иванов", "2005-10-01", "Б23"},
                               {2, "Анна Петрова", "2004-06-11", "Б24"});
    });
    test("Хранение преподавателей", [] {
        TypeRoundtrip<Teacher>({1, "Олег Орлов", "1980-01-01", "Алгебра"},
                               {2, "Елена Смирнова", "1978-04-20", "С++"});
    });
    test("Проверка границ динамического массива через исключения", [] {
        DynamicArray<int> a(3);
        Throws<IndexOutOFBoundsException>([&] { a.At(3); });
        Throws<SizeException>([] { DynamicArray<int> b(-1); });
        ArrayBuffer<int> s;
        for (int i = 0; i < 10000; ++i)
            s.Push(i);
        for (int i = 9999; i >= 0; --i)
            Check(s.Pop() == i);
        Throws<IndexOutOFBoundsException>([&] { s.Pop(); });
    });
    test("Владение памятью через прикреплённые умные указатели", [] {
        auto a = make_unq<int>(7);
        auto b = std::move(a);
        Check(!a && *b == 7);
        ShrdPtr<int> shared(std::move(b));
        {
            ShrdPtr<int> copy(shared);
            Check(copy.UseCount() == 2 && *copy == 7);
        }
        Check(shared.UseCount() == 1);
    });
    test("Случайные операции дерева поиска: сверка с частотами", [] {
        BinaryTree<int> t(true);
        DynamicArray<int> frequencies(101, 0);
        std::mt19937 rng(12345);
        int total = 0;
        for (int i = 0; i < 5000; ++i) {
            int v = static_cast<int>(rng() % 101);
            if (rng() % 2) {
                t.Insert(v);
                ++frequencies[v];
                ++total;
            } else {
                bool expected = frequencies[v] > 0;
                Check(t.Erase(v) == expected);
                if (expected) {
                    --frequencies[v];
                    --total;
                }
            }
            if (i % 100 == 0) {
                Check(t.ValidateSearch() && t.Count() == total);
                for (int j = 0; j < 101; ++j)
                    Check(t.Contains(j) == (frequencies[j] > 0));
            }
        }
    });
    test("Цепочка из 20 000 узлов: чтение, копирование, обход и очистка", [] {
        const int n = 20000;
        std::string s;
        for (int i = 0; i < n; ++i)
            s += "{1:1}(#)[";
        s += "#";
        s.append(n, ']');
        auto t = BinaryTree<int>::FromString(s);
        Check(t.Count() == n && t.Height() == n);
        auto clone = t;
        Check(clone == t && clone.Values().GetSize() == n);
        Check(clone.ToString() == s);
        t.Clear();
        Check(t.Empty() && clone.Count() == n);
    });
    test("Освобождение всех объектов после копирования, преобразования и очистки", [] {
        Check(TrackedValue::alive == 0);
        {
            BinaryTree<TrackedValue> tree;
            for (int i = 0; i < 100; ++i)
                tree.Insert(TrackedValue(i));
            auto copy = tree;
            auto mapped = tree.Map([](const TrackedValue &v) { return TrackedValue(v.value + 1); });
            tree.Clear();
            copy.RemoveSubtree("L");
            Check(mapped.Count() == 100);
            Throws<OperationException>([&] {
                mapped.Map([](const TrackedValue &v) {
                    if (v.value > 10)
                        throw OperationException("Проверка исключения");
                    return v;
                });
            });
            Check(mapped.Count() == 100);
        }
        Check(TrackedValue::alive == 0, "Обнаружена утечка хранимых объектов");
    });
    test("Полное дерево из 100 000 узлов", [] {
        DynamicArray<int> values(100000);
        for (int i = 0; i < values.GetSize(); ++i)
            values[i] = i;
        auto t = BinaryTree<int>::FromLevelOrder(values);
        Check(t.Count() == 100000 && t.Height() == 17);
        Check(t.Reduce(0LL, [](long long a, int b) { return a + b; }) == 4999950000LL);
        Check(t.Map([](int x) { return x + 1; }).Count() == 100000);
    });
    return results;
}
