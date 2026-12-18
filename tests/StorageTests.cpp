#include "TestSupport.h"
#include "containers/LinkedList.h"
#include "smart_pointer/ShrdPtr.h"
#include "types/Student.h"
#include "types/Teacher.h"
#include "types/FunctionValue.h"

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
    ASSERT_TRUE(tree.Contains(10) && tree.Get(10) == b);
    auto copy = BinaryTree<int, T>::FromString(tree.ToString());
    ASSERT_EQ(copy, tree);
    ASSERT_EQ((BinaryTree<int, T>::FromParentList(tree.ToParentList())), tree);
    auto mapped = tree.Map([](const T &v) { return v; });
    ASSERT_EQ(mapped, tree);
    ASSERT_EQ(tree.Where([](int, const T &) { return true; }).Count(), 2);
    ASSERT_EQ(tree.Reduce(0, [](int n, const T &) { return n + 1; }), 2);
    tree.Balance();
    ASSERT_TRUE(tree.ValidateSearch());
    EXPECT_EQ(tree.Get(10), b);
    EXPECT_EQ(tree.Get(20), a);
    ASSERT_TRUE(tree.Erase(20));
    EXPECT_EQ(tree.Count(), 1);
    EXPECT_EQ(tree.Get(10), b);
    EXPECT_TRUE(tree.ValidateSearch());
}
}


TEST(StorageTests, UsesCollectionInterface) {
    RecordProperty("description", "Полиморфная работа через интерфейс коллекции");
    UnqPtr<ICollection<int, int>> c = make_unq<BinaryTree<int, int>>();
    c->Add(9, 90);
    ASSERT_EQ(c->Get(9), 90);
    c->SetValue(9, 900);
    ASSERT_EQ(c->Get(9), 900);
    ASSERT_TRUE(c->Contains(9) && c->Count() == 1);
    auto enumerator = c->GetEnumerator();
    ASSERT_TRUE(enumerator->MoveNext() && enumerator->Current().value == 900);
    ASSERT_TRUE(c->Remove(9));
    c->Clear();
}

TEST(StorageTests, StoresIntegers) {
    RecordProperty("description", "Хранение целых чисел");
    TypeRoundtrip<int>(-3, 42);
}

TEST(StorageTests, StoresFloatingPointValues) {
    RecordProperty("description", "Хранение вещественных чисел");
    TypeRoundtrip<double>(-1.25, 2.75);
    ASSERT_THROW(ValueCodec<double>::Decode("nan"), ParseException);
    ASSERT_THROW(ValueCodec<double>::Decode("1.2garbage"), ParseException);
}

TEST(StorageTests, StoresComplexValues) {
    RecordProperty("description", "Хранение комплексных значений при целочисленных ключах");
    TypeRoundtrip<std::complex<double>>({-2, 5}, {1, -4});
    ASSERT_THROW(ValueCodec<std::complex<double>>::Decode("1"), ParseException);
}

TEST(StorageTests, StoresStrings) {
    RecordProperty("description", "Хранение строк");
    TypeRoundtrip<std::string>("alpha", "два слова");
}

TEST(StorageTests, StoresFunctionPointers) {
    RecordProperty("description", "Указатели на функции и вычисление значений");
    TypeRoundtrip<FunctionValue>(FunctionValue("sin"), FunctionValue("square"));
    ASSERT_TRUE(FunctionValue("square")(3) == 9 && FunctionValue("increment")(5) == 6);
    ASSERT_THROW(FunctionValue("unknown"), ParseException);
}

TEST(StorageTests, StoresStudents) {
    RecordProperty("description", "Хранение студентов");
    TypeRoundtrip<Student>({1, "Иван Иванов", "2005-10-01", "Б23"},
                           {2, "Анна Петрова", "2004-06-11", "Б24"});
}

TEST(StorageTests, StoresTeachers) {
    RecordProperty("description", "Хранение преподавателей");
    TypeRoundtrip<Teacher>({1, "Олег Орлов", "1980-01-01", "Алгебра"},
                           {2, "Елена Смирнова", "1978-04-20", "С++"});
}

TEST(StorageTests, ChecksArrayBounds) {
    RecordProperty("description", "Проверка границ динамического массива через исключения");
    DynamicArray<int> a(3);
    ASSERT_THROW(a.At(3), IndexOutOFBoundsException);
    ASSERT_THROW(DynamicArray<int> b(-1), SizeException);
    DynamicArray<int> values;
    values.Reserve(16);
    ASSERT_TRUE(values.GetSize() == 0 && values.is_empty());
    ASSERT_THROW(values.At(0), IndexOutOFBoundsException);
    for (int i = 0; i < 10000; ++i)
        values.push_back(i);
    ASSERT_EQ(values.GetSize(), 10000);
    for (int i = 9999; i >= 0; --i)
        ASSERT_EQ(values.pop_back(), i);
    ASSERT_THROW(values.pop_back(), IndexOutOFBoundsException);
}

TEST(StorageTests, UsesLinkedListAsStack) {
    RecordProperty("description", "Стек на двусвязном списке");
    LinkedList<int> stack;
    for (int i = 0; i < 10000; ++i)
        stack.push_back(i);
    for (int i = 9999; i >= 0; --i)
        ASSERT_EQ(stack.pop_back(), i);
    ASSERT_TRUE(stack.IsEmpty());
    ASSERT_THROW(stack.pop_back(), IndexOutOFBoundsException);
    stack.push_back(1);
    ASSERT_TRUE(stack.pop_back() == 1 && stack.IsEmpty());
    for (int i = 0; i < 10000; ++i)
        stack.push_back(i);
}

TEST(StorageTests, TransfersSmartPointerOwnership) {
    RecordProperty("description", "Владение памятью через прикреплённые умные указатели");
    auto a = make_unq<TrackedValue>(7);
    auto b = std::move(a);
    ASSERT_TRUE(!a && b->value == 7);
    ShrdPtr<TrackedValue> shared(std::move(b));
    {
        ShrdPtr<TrackedValue> copy(shared);
        ASSERT_TRUE(copy.UseCount() == 2 && copy->value == 7);
    }
    ASSERT_EQ(shared.UseCount(), 1);
}

TEST(StorageTests, ReleasesStoredObjects) {
    RecordProperty("description", "Освобождение всех объектов после копирования, преобразования и очистки");
    ASSERT_EQ(TrackedValue::alive, 0);
    {
        BinaryTree<int, TrackedValue> tree;
        for (int i = 0; i < 100; ++i)
            tree.Insert(i, TrackedValue(i));
        auto copy = tree;
        auto mapped = tree.Map([](const TrackedValue &v) { return TrackedValue(v.value + 1); });
        tree.Clear();
        ASSERT_EQ(copy.RemoveSubtree("R"), 99);
        EXPECT_EQ(copy.Count(), 1);
        EXPECT_TRUE(copy.Contains(0));
        EXPECT_EQ(TrackedValue::alive, copy.Count() + mapped.Count());
        ASSERT_EQ(mapped.Count(), 100);
        ASSERT_THROW({
            mapped.Map([](const TrackedValue &v) {
                if (v.value > 10)
                    throw OperationException("Проверка исключения");
                return v;
            });
        }, OperationException);
        ASSERT_EQ(mapped.Count(), 100);
    }
    ASSERT_EQ(TrackedValue::alive, 0) << "Обнаружена утечка хранимых объектов";
}

/*
TEST(StorageTests, MovesChildOutOfOwner) {
    RecordProperty("description", "Передача владения дочерним элементом не обращается к удалённому родителю");
    auto root = make_unq<Node<int, int>>(10, 20);
    root->left = make_unq<Node<int, int>>(5, 15);
    root = std::move(root->left);
    EXPECT_EQ(root->key, 5);
    EXPECT_EQ(root->value, 15);
}
*/
TEST(StorageTests, ValidatesSourceAndMovesArrayElements) {
    RecordProperty("description", "Пустой указатель на данные и расширение массива уникальных владельцев");
    EXPECT_THROW(DynamicArray<int>(nullptr, 2), InvalidArgumentException);
    DynamicArray<UnqPtr<int>> owners;
    for (int i = 0; i < 50; ++i)
        owners.push_back(make_unq<int>(i));
    auto last = owners.pop_back();
    ASSERT_TRUE(last);
    EXPECT_EQ(owners.GetSize(), 49);
    EXPECT_TRUE(owners[0]);
}

TEST(StorageTests, RejectsNonFiniteOutput) {
    RecordProperty("description", "В текст не попадают бесконечность и неконечная часть комплексного числа");
    const auto inf = std::numeric_limits<double>::infinity();
    EXPECT_THROW(ValueCodec<double>::Encode(inf), ParseException);
    EXPECT_THROW(ValueCodec<std::complex<double>>::Encode({0, inf}), ParseException);
}

}
