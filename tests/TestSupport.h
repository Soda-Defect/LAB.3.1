#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

#include <string>
#include <gtest/gtest.h>
#include "binarytree/BinaryTree.h"

namespace TreeTests {
inline constexpr const char *OrderNames[] = {"КЛП", "КПЛ", "ЛПК", "ЛКП", "ПЛК", "ПКЛ"};

inline std::string OrderParameterName(const testing::TestParamInfo<int> &info) {
    return OrderTokens(static_cast<TraversalOrder>(info.param));
}

template <class T>
void ExpectSame(const DynamicArray<T> &actual, const DynamicArray<T> &expected) {
    ASSERT_EQ(actual.GetSize(), expected.GetSize());
    for (int i = 0; i < actual.GetSize(); ++i)
        EXPECT_EQ(actual.At(i), expected.At(i)) << "Индекс " << i;
}
inline BinaryTree<int, int> Example(bool search = false) {
    int a[] = {8, 4, 12, 2, 6, 10, 14};
    DynamicArray<KeyValue<int, int>> values(7);
    for (int i = 0; i < 7; ++i)
        values[i] = {a[i], a[i]};
    return BinaryTree<int, int>::FromLevelOrder(values, search);
}
}

#endif
