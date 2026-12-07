#include "TestSupport.h"

namespace TreeTests {
namespace {
std::string Record(int id, int parent, char side, int key, int value) {
    const auto payload = ValueCodec<KeyValue<int, int>>::Encode({key, value});
    return std::to_string(id) + " " + std::to_string(parent) + " " + side + " " +
           std::to_string(payload.size()) + ":" + payload + "\n";
}
}

void RunSerializationTests(const TestCase &test) {
    for (int o = 0; o < 6; ++o)
        test(std::string("Сохранение и чтение: обход ") + OrderNames[o], [o] {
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
}
}
