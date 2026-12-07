#include "TestSupport.h"
#include "containers/LinkedList.h"
#include "smart_pointer/ShrdPtr.h"

namespace TreeTests {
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

void RunStorageTests(const TestCase &test) {
    test("Полиморфная работа через интерфейс коллекции", [] {
        UnqPtr<ICollection<int, int>> c = make_unq<BinaryTree<int, int>>();
        c->Add(9, 90);
        Check(c->Get(9) == 90);
        c->SetValue(9, 900);
        Check(c->Get(9) == 900);
        Check(c->Contains(9) && c->Count() == 1);
        auto enumerator = c->GetEnumerator();
        Check(enumerator->MoveNext() && enumerator->Current().value == 900);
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
}
}
