#include "TestSupport.h"

namespace TreeTests {
namespace {
using IntTree = BinaryTree<int, int>;

std::string Record(int id, int parent, char side, int key, int value) {
    const auto payload = ValueCodec<KeyValue<int, int>>::Encode({key, value});
    return std::to_string(id) + " " + std::to_string(parent) + " " + side + " " +
           std::to_string(payload.size()) + ":" + payload + "\n";
}
}

class SerializationOrderTests : public testing::TestWithParam<int> {};

TEST_P(SerializationOrderTests, RoundTripsSelectedOrder) {
    const int parameter = GetParam();
    RecordProperty("description", std::string("Сохранение и чтение: обход ") + OrderNames[parameter]);
    const auto tree = Example();
    const auto order = static_cast<TraversalOrder>(parameter);
    EXPECT_EQ(IntTree::FromString(tree.ToString(order), order), tree);
}

INSTANTIATE_TEST_SUITE_P(AllOrders, SerializationOrderTests, testing::Range(0, 6), OrderParameterName);

TEST(SerializationTests, RoundTripsCustomFormats) {
    RecordProperty("description", "Пользовательский формат и символы Юникода");
    auto t = Example();
    for (auto f : {"{К}(Л)[П]", "[R]{K}(L)", "<L>(R){K}"}) {
        ASSERT_EQ(IntTree::FromString(t.ToString(f), f), t);
    }
    ASSERT_EQ(IntTree::FromString(t.ToString("{L](K)[R}"), "{L](K)[R}"), t);
}

TEST(SerializationTests, RoundTripsTextWithSpecialCharacters) {
    RecordProperty("description", "Строки со скобками, Юникодом, переносом и нулевым байтом");
    BinaryTree<int, std::string> t;
    t.Insert(3, std::string("#{}[]():\n\0abc", 14));
    t.Insert(1, "Привет мир");
    t.Insert(2, "");
    ASSERT_EQ((BinaryTree<int, std::string>::FromString(t.ToString("[R](K){L}"), "[R](K){L}")), t);
    ASSERT_EQ((BinaryTree<int, std::string>::FromParentList(t.ToParentList())), t);
}

TEST(SerializationTests, RejectsInvalidFormat) {
    RecordProperty("description", "Отклонение некорректного формата");
    for (auto f : {"", "KLR", "{K}(K)[R]", "{X}(L)[R]", "aKb(L)[R]"})
        ASSERT_THROW(Example().ToString(f), ParseException);
}

TEST(SerializationTests, RejectsInvalidText) {
    RecordProperty("description", "Отклонение некорректного текста дерева");
    for (auto s : {"", "{1:8}(#)", "{99:8}(#)[#]", "{1:x}(#)[#]", "#extra",
                   "{999999999999999999999999:1}(#)[#]"})
        ASSERT_THROW(IntTree::FromString(s), ParseException);
}

TEST(SerializationTests, RejectsInvalidSearchOrder) {
    RecordProperty("description", "Отклонение нарушенного порядка дерева поиска при чтении");
    IntTree t;
    t.Insert(1, 1);
    t.Insert(9, 9);
    ASSERT_THROW(IntTree::FromString(t.ToString(), "{K}(L)[R]", true), ParseException);
    ASSERT_THROW(IntTree::FromParentList(t.ToParentList(), true), ParseException);
}

TEST(SerializationTests, ReadsUnorderedParentList) {
    RecordProperty("description", "Список «узел–родитель»: чтение и произвольный порядок записей");
    auto t = Example();
    ASSERT_EQ(IntTree::FromParentList(t.ToParentList()), t);
    const auto b = IntTree::FromParentList("BT_PAIRS 2 3\n" + Record(2, 0, 'R', 3, 3) +
                                           Record(0, -1, 'K', 1, 1) + Record(1, 0, 'L', 2, 2));
    ASSERT_TRUE(b.AtPath("R") == 3 && b.Count() == 3);
    ASSERT_TRUE(IntTree::FromParentList("BT_PAIRS 2 0\n").Empty());
}

TEST(SerializationTests, RejectsInvalidParentRecords) {
    RecordProperty("description", "Список «узел–родитель»: неверные номера, повторы, корни и позиции");
    const std::string cases[] = {
        "BT_PAIRS 2 1\n" + Record(0, 0, 'L', 1, 10),
        "BT_PAIRS 2 2\n" + Record(0, -1, 'K', 1, 10) + Record(0, 0, 'L', 2, 20),
        "BT_PAIRS 2 2\n" + Record(0, -1, 'K', 1, 10) + Record(1, -1, 'K', 2, 20),
        "BT_PAIRS 2 3\n" + Record(0, -1, 'K', 1, 10) + Record(1, 0, 'L', 2, 20) +
            Record(2, 0, 'L', 3, 30),
        "BT_PAIRS 2 1\n" + Record(1, -1, 'K', 1, 10),
        "BT_PAIRS 2 0\nextra"};
    for (const auto &text : cases)
        ASSERT_THROW(IntTree::FromParentList(text), ParseException);
}

TEST(SerializationTests, RejectsDisconnectedOrIncompleteParentList) {
    RecordProperty("description", "Список «узел–родитель»: несвязность, цикл и обрыв данных");
    const auto disconnected = "BT_PAIRS 2 3\n" + Record(0, -1, 'K', 1, 10) +
                              Record(1, 2, 'L', 2, 20) + Record(2, 1, 'R', 3, 30);
    ASSERT_THROW(IntTree::FromParentList(disconnected), ParseException);
    ASSERT_THROW(IntTree::FromParentList("BT_PAIRS 2 1\n0 -1 K 12:abc\n"), ParseException);
}

TEST(SerializationTests, RoundTripsStringKeys) {
    RecordProperty("description", "Строковые ключи и данные с разделителями, нулём и Юникодом");
    BinaryTree<std::string, std::string> tree(true);
    const std::string key("Ключ | :\n\0[]", 17);
    const std::string value("Данные | \0#{}\n", 20);
    tree.Insert(key, value);
    tree.Insert("", "");
    for (int o = 0; o < 6; ++o) {
        const auto order = static_cast<TraversalOrder>(o);
        ASSERT_EQ((BinaryTree<std::string, std::string>::FromString(tree.ToString(order), order,
                                                              true)), tree);
    }
    ASSERT_EQ((BinaryTree<std::string, std::string>::FromParentList(tree.ToParentList(), true)), tree);
    ASSERT_EQ(tree.Get(key), value);
}

TEST(SerializationTests, RejectsDuplicateKeys) {
    RecordProperty("description", "Повторяющиеся ключи отклоняются в обоих текстовых форматах");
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
        ASSERT_THROW(Tree::FromString(text, "{K}(L)[R]", search), ParseException);
        ASSERT_THROW(Tree::FromParentList(parents, search), ParseException);
    }
}

TEST(SerializationTests, RejectsLegacyOrDamagedPairs) {
    RecordProperty("description", "Отклонение старой записи и повреждённых полей пары");
    for (const auto &text : {"1:5", "KV1 ", "KV1 1:x1:2", "KV1 1:11:x", "KV1 9:11:2",
                             "KV1 1:11:2extra", "KV1 999999999999999999999:1"})
        ASSERT_THROW((ValueCodec<KeyValue<int, int>>::Decode(text)), ParseException);
    ASSERT_THROW(IntTree::FromString("{1:5}(#)[#]"), ParseException);
    ASSERT_THROW(IntTree::FromParentList("BT_PAIRS 1 0\n"), ParseException);
}

}
