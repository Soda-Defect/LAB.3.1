#ifndef UIDOMAIN_H
#define UIDOMAIN_H

#include <variant>
#include <random>
#include "binarytree/BinaryTree.h"
using TreeVariant =
    std::variant<BinaryTree<int, int>, BinaryTree<int, double>, BinaryTree<int, std::complex<double>>,
                 BinaryTree<int, std::string>, BinaryTree<int, FunctionValue>, BinaryTree<int, Student>,
                 BinaryTree<int, Teacher>>;

template <class T> T ExampleValue(int i) {
    if constexpr (std::is_same_v<T, int>)
        return i;
    else if constexpr (std::is_same_v<T, double>)
        return i + 0.25;
    else if constexpr (std::is_same_v<T, std::complex<double>>)
        return {double(i), double(i % 5 - 2)};
    else if constexpr (std::is_same_v<T, std::string>)
        return "строка " + std::to_string(i);
    else if constexpr (std::is_same_v<T, FunctionValue>) {
        const char *names[] = {"square", "negate", "increment", "sin"};
        return FunctionValue(names[static_cast<unsigned>(i) % 4]);
    } else if constexpr (std::is_same_v<T, Student>)
        return {i, "Студент " + std::to_string(i), "2005-01-01", "Б23"};
    else
        return {i, "Преподаватель " + std::to_string(i), "1980-01-01", "Информатика"};
}
inline int CheckedInteger(long long value) {
    if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
        throw InvalidArgumentException("Переполнение целого числа");
    return static_cast<int>(value);
}
template <class T> T TransformValue(const T &value, int operation, const std::string &parameter) {
    if constexpr (std::is_same_v<T, int>) {
        long long x = value;
        return CheckedInteger(operation == 0 ? x + 1 : operation == 1 ? x * 2 : -x);
    } else if constexpr (std::is_same_v<T, double>) {
        double x = operation == 0 ? value + 1 : operation == 1 ? value * 2 : -value;
        if (!std::isfinite(x))
            throw InvalidArgumentException("Переполнение вещественного числа");
        return x;
    } else if constexpr (std::is_same_v<T, std::complex<double>>) {
        auto x = operation == 0   ? value + std::complex<double>(1, 0)
                 : operation == 1 ? value * 2.0
                                  : -value;
        if (!std::isfinite(x.real()) || !std::isfinite(x.imag()))
            throw InvalidArgumentException("Переполнение комплексного числа");
        return x;
    } else if constexpr (std::is_same_v<T, std::string>)
        return value + (parameter.empty() ? "!" : parameter);
    else if constexpr (std::is_same_v<T, FunctionValue>)
        return FunctionValue(parameter.empty() ? "square" : parameter);
    else {
        auto result = value;
        result.id = CheckedInteger(static_cast<long long>(result.id) + 1);
        return result;
    }
}
template <class T>
std::string ReduceDescription(const BinaryTree<int, T> &tree, TraversalOrder order, double x) {
    if constexpr (std::is_same_v<T, int>)
        return std::to_string(tree.Reduce(0LL, [](long long a, int b) { return a + b; }, order));
    else if constexpr (std::is_same_v<T, double>) {
        auto r = tree.Reduce(0.0, [](double a, double b) { return a + b; }, order);
        if (!std::isfinite(r))
            throw InvalidArgumentException("Переполнение при свёртке");
        return ValueCodec<double>::Encode(r);
    } else if constexpr (std::is_same_v<T, std::complex<double>>)
        return ValueCodec<T>::Encode(tree.Reduce(T{}, [](T a, T b) { return a + b; }, order));
    else if constexpr (std::is_same_v<T, std::string>)
        return tree.Reduce(
            std::string{},
            [](std::string a, const T &b) { return a + (a.empty() ? "" : " | ") + b; }, order);
    else if constexpr (std::is_same_v<T, FunctionValue>)
        return ValueCodec<double>::Encode(
            tree.Reduce(0.0, [x](double sum, const T &f) { return sum + f(x); }, order));
    else
        return std::to_string(
            tree.Reduce(0LL, [](long long sum, const T &v) { return sum + v.id; }, order));
}

#endif