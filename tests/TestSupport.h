#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

#include <functional>
#include <string>
#include "binarytree/BinaryTree.h"

namespace TreeTests {
using TestCase = std::function<void(const std::string &, const std::function<void()> &)>;

inline constexpr const char *OrderNames[] = {"КЛП", "КПЛ", "ЛПК", "ЛКП", "ПЛК", "ПКЛ"};

inline void Check(bool condition, const std::string &message = "Условие проверки не выполнено") {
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
inline BinaryTree<int, int> Example(bool search = false) {
    int a[] = {8, 4, 12, 2, 6, 10, 14};
    DynamicArray<KeyValue<int, int>> values(7);
    for (int i = 0; i < 7; ++i)
        values[i] = {a[i], a[i]};
    return BinaryTree<int, int>::FromLevelOrder(values, search);
}

void RunTreeOperationsTests(const TestCase &test);
void RunSearchTreeTests(const TestCase &test);
void RunTraversalTests(const TestCase &test);
void RunSerializationTests(const TestCase &test);
void RunStorageTests(const TestCase &test);
void RunStressTests(const TestCase &test);
}

#endif
