#include "TestRunner.h"
#include "binarytree/BinaryTree.h"
#include "containers/LinkedList.h"
#include "smart_pointer/ShrdPtr.h"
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
BinaryTree<int, int> Example(bool search = false) {
    int a[] = {8, 4, 12, 2, 6, 10, 14};
    DynamicArray<KeyValue<int, int>> values(7);
    for (int i = 0; i < 7; ++i)
        values[i] = {a[i], a[i]};
    return BinaryTree<int, int>::FromLevelOrder(values, search);
}
std::string Record(int id, int parent, char side, int key, int value) {
    const auto payload = ValueCodec<KeyValue<int, int>>::Encode({key, value});
    return std::to_string(id) + " " + std::to_string(parent) + " " + side + " " +
           std::to_string(payload.size()) + ":" + payload + "\n";
}
template <class T> void TypeRoundtrip(const T &a, const T &b) {
    BinaryTree<int, T> tree;
    tree.Insert(20, a);
    tree.Insert(10, b);
    Check(tree.Contains(10) && tree.Get(10) == b);
    auto copy = BinaryTree<int, T>::FromString(tree.ToString());
    Check(copy == tree);
    Check(BinaryTree<int, T>::FromParentList(tree.ToParentList()) == tree);
    auto mapped = tree.Map([](const T &v) { return v; });
    Check(mapped == tree);
    Check(tree.Where([](int, const T &) { return true; }).Count() == 2);
    Check(tree.Reduce(0, [](int n, const T &) { return n + 1; }) == 2);
    BinaryTree<int, T> bst(true);
    bst.Insert(20, a);
    bst.Insert(10, b);
    bst.Balance();
    Check(bst.ValidateSearch() && bst.Get(10) == b);
    Check(bst.Contains(20));
    Check(bst.Erase(20));
}

}
DynamicArray<TestResult> RunAllTests(const std::function<void(const TestResult &)> &progress,
                                    const std::atomic_bool *cancel) {
    DynamicArray<TestResult> results;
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
        results.push_back(r);
        if (progress)
            progress(r);
    };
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
    for (int o = 0; o < 6; ++o)
        test(std::string("Сохранение и чтение: обход ") + orderNames[o], [o] {
            auto t = Example();
            auto order = static_cast<TraversalOrder>(o);
            Check(BinaryTree<int, int>::FromString(t.ToString(order), order) == t);
        });
    test("Пользовательский формат и символы Юникода", [] {
        auto t = Example();
        for (auto f : {"{К}(Л)[П]", "[R]{K}(L)", "<L>(R){K}"}) {
            Check(BinaryTree<int, int>::FromString(t.ToString(f), f) == t);
        }
        Check(BinaryTree<int, int>::FromString(t.ToString("{L](K)[R}"), "{L](K)[R}") == t);
    });
    test("Строки со скобками, Юникодом, переносом и нулевым байтом", [] {
        BinaryTree<int, std::string> t;
        t.Insert(3, std::string("#{}[]():\n\0abc", 14));
        t.Insert(1, "Привет мир");
        t.Insert(2, "");
        Check(BinaryTree<int, std::string>::FromString(t.ToString("[R](K){L}"), "[R](K){L}") == t);
        Check(BinaryTree<int, std::string>::FromParentList(t.ToParentList()) == t);
    });
    test("Отклонение некорректного формата", [] {
        for (auto f : {"", "KLR", "{K}(K)[R]", "{X}(L)[R]", "aKb(L)[R]"})
            Throws<ParseException>([&] { Example().ToString(f); });
    });
    test("Отклонение некорректного текста дерева", [] {
        for (auto s : {"", "{1:8}(#)", "{99:8}(#)[#]", "{1:x}(#)[#]", "#extra",
                       "{999999999999999999999999:1}(#)[#]"})
            Throws<ParseException>([&] { BinaryTree<int, int>::FromString(s); });
    });
    test("Отклонение нарушенного порядка дерева поиска при чтении", [] {
        BinaryTree<int, int> t;
        t.Insert(1, 1);
        t.Insert(9, 9);
        Throws<ParseException>(
            [&] { BinaryTree<int, int>::FromString(t.ToString(), "{K}(L)[R]", true); });
        Throws<ParseException>([&] { BinaryTree<int, int>::FromParentList(t.ToParentList(), true); });
    });
    test("Список «узел–родитель»: чтение и произвольный порядок записей", [] {
        auto t = Example();
        Check(BinaryTree<int, int>::FromParentList(t.ToParentList()) == t);
        auto b =
            BinaryTree<int, int>::FromParentList("BT_PAIRS 2 3\n" + Record(2, 0, 'R', 3, 3) +
                                                   Record(0, -1, 'K', 1, 1) +
                                                   Record(1, 0, 'L', 2, 2));
        Check(b.AtPath("R") == 3 && b.Count() == 3);
        Check(BinaryTree<int, int>::FromParentList("BT_PAIRS 2 0\n").Empty());
    });
    test("Список «узел–родитель»: неверные номера, повторы, корни и позиции", [] {
        const std::string cases[] = {
            "BT_PAIRS 2 1\n" + Record(0, 0, 'L', 1, 10),
            "BT_PAIRS 2 2\n" + Record(0, -1, 'K', 1, 10) + Record(0, 0, 'L', 2, 20),
            "BT_PAIRS 2 2\n" + Record(0, -1, 'K', 1, 10) + Record(1, -1, 'K', 2, 20),
            "BT_PAIRS 2 3\n" + Record(0, -1, 'K', 1, 10) + Record(1, 0, 'L', 2, 20) +
                Record(2, 0, 'L', 3, 30),
            "BT_PAIRS 2 1\n" + Record(1, -1, 'K', 1, 10),
            "BT_PAIRS 2 0\nextra"};
        for (const auto &text : cases)
            Throws<ParseException>([&] { BinaryTree<int, int>::FromParentList(text); });
    });
    test("Список «узел–родитель»: несвязность, цикл и обрыв данных", [] {
        Throws<ParseException>([] {
            BinaryTree<int, int>::FromParentList("BT_PAIRS 2 3\n" + Record(0, -1, 'K', 1, 10) +
                                               Record(1, 2, 'L', 2, 20) + Record(2, 1, 'R', 3, 30));
        });
        Throws<ParseException>(
            [] { BinaryTree<int, int>::FromParentList("BT_PAIRS 2 1\n0 -1 K 12:abc\n"); });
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
        BinaryTree<int, int> empty;
        Check(empty.Thread().first == -1);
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
    test("Полиморфная работа через интерфейс коллекции", [] {
        UnqPtr<ICollection<int, int>> c = make_unq<BinaryTree<int, int>>();
        c->Add(9, 90);
        Check(c->Get(9) == 90);
        c->SetValue(9, 900);
        Check(c->Get(9) == 900);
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
    test("Хранение комплексных значений при целочисленных ключах", [] {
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
        DynamicArray<int> values;
        values.Reserve(16);
        Check(values.GetSize() == 0 && values.is_empty());
        Throws<IndexOutOFBoundsException>([&] { values.At(0); });
        for (int i = 0; i < 10000; ++i)
            values.push_back(i);
        Check(values.GetSize() == 10000);
        for (int i = 9999; i >= 0; --i)
            Check(values.pop_back() == i);
        Throws<IndexOutOFBoundsException>([&] { values.pop_back(); });
    });
    test("Стек на двусвязном списке", [] {
        LinkedList<int> stack;
        for (int i = 0; i < 10000; ++i)
            stack.push_back(i);
        for (int i = 9999; i >= 0; --i)
            Check(stack.pop_back() == i);
        Check(stack.IsEmpty());
        Throws<IndexOutOFBoundsException>([&] { stack.pop_back(); });
        stack.push_back(1);
        Check(stack.pop_back() == 1 && stack.IsEmpty());
        for (int i = 0; i < 10000; ++i)
            stack.push_back(i);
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
    test("Освобождение всех объектов после копирования, преобразования и очистки", [] {
        Check(TrackedValue::alive == 0);
        {
            BinaryTree<int, TrackedValue> tree;
            for (int i = 0; i < 100; ++i)
                tree.Insert(i, TrackedValue(i));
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
        DynamicArray<KeyValue<int, int>> values(100000);
        for (int i = 0; i < values.GetSize(); ++i)
            values[i] = {i, i};
        auto t = BinaryTree<int, int>::FromLevelOrder(values);
        Check(t.Count() == 100000 && t.Height() == 17);
        Check(t.Reduce(0LL, [](long long a, int b) { return a + b; }) == 4999950000LL);
        Check(t.Map([](int x) { return x + 1; }).Count() == 100000);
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
    test("Строковые ключи и данные с разделителями, нулём и Юникодом", [] {
        BinaryTree<std::string, std::string> tree(true);
        const std::string key("Ключ | :\n\0[]", 17);
        const std::string value("Данные | \0#{}\n", 20);
        tree.Insert(key, value);
        tree.Insert("", "");
        for (int o = 0; o < 6; ++o) {
            const auto order = static_cast<TraversalOrder>(o);
            Check(BinaryTree<std::string, std::string>::FromString(tree.ToString(order), order,
                                                                  true) == tree);
        }
        Check(BinaryTree<std::string, std::string>::FromParentList(tree.ToParentList(), true) == tree);
        Check(tree.Get(key) == value);
    });
    test("Повторяющиеся ключи отклоняются в обоих текстовых форматах", [] {
        using Tree = BinaryTree<int, int>;
        const auto payload = [](int key, int value) {
            const auto pair = ValueCodec<Tree::Entry>::Encode({key, value});
            return "{" + std::to_string(pair.size()) + ":" + pair + "}";
        };
        const auto text = payload(5, 10) + "(" + payload(2, 20) + "(#)[#])[" +
                          payload(5, 30) + "(#)[#]]";
        const auto parents = "BT_PAIRS 2 3\n" + Record(0, -1, 'K', 5, 10) +
                             Record(1, 0, 'L', 2, 20) + Record(2, 0, 'R', 5, 30);
        for (bool search : {false, true}) {
            Throws<ParseException>([&] { Tree::FromString(text, "{K}(L)[R]", search); });
            Throws<ParseException>([&] { Tree::FromParentList(parents, search); });
        }
    });
    test("Отклонение старой записи и повреждённых полей пары", [] {
        for (const auto &text : {"1:5", "KV1 ", "KV1 1:x1:2", "KV1 1:11:x", "KV1 9:11:2",
                                 "KV1 1:11:2extra", "KV1 999999999999999999999:1"})
            Throws<ParseException>([&] { ValueCodec<KeyValue<int, int>>::Decode(text); });
        Throws<ParseException>([] { BinaryTree<int, int>::FromString("{1:5}(#)[#]"); });
        Throws<ParseException>([] { BinaryTree<int, int>::FromParentList("BT_PAIRS 1 0\n"); });
    });
    return results;
}
