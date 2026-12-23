#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <atomic>
#include <chrono>
#include <functional>
#include "binarytree/BinaryTree.h"
struct BenchmarkRow {
    int count = 0;
    double build = 0, find = 0, reduce = 0, map = 0, where = 0, balance = 0;
};
inline DynamicArray<BenchmarkRow>
RunBenchmark(const DynamicArray<int> &sizes,
             const std::function<void(const BenchmarkRow &)> &progress = {},
             const std::atomic_bool *cancel = nullptr) {
    DynamicArray<BenchmarkRow> rows;
    for (int j = 0; j < sizes.GetSize(); ++j) {
        if (cancel && cancel->load())
            break;
        const int n = sizes.At(j);
        if (n < 1 || n > 100000000)
            throw SizeException("Размеры для замеров должны быть от 1 до 100 000 000");
        BinaryTree<int, int> tree;
        BenchmarkRow row;
        row.count = n;
        auto time = [](auto action) {
            auto start = std::chrono::steady_clock::now();
            action();
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() -
                                                             start)
                .count();
        };
        row.build = time([&] {
            auto insertRange = [&](auto &&self, int begin, int end) -> void {
                if (begin == end || (cancel && cancel->load()))
                    return;
                const int mid = begin + (end - begin) / 2;
                tree.Insert(mid, n - 1 - mid);
                self(self, begin, mid);
                self(self, mid + 1, end);
            };
            insertRange(insertRange, 0, n);
        });
        if (cancel && cancel->load())
            break;
        row.find = time([&] {
            if (tree.Contains(-1))
                throw OperationException("Получен неверный результат поиска");
        });
        if (cancel && cancel->load())
            break;
        row.reduce = time([&] {
            if (tree.Reduce(0LL, [](long long a, int b) { return a + b; }) !=
                static_cast<long long>(n) * (n - 1) / 2)
                throw OperationException("Получен неверный результат свёртки");
        });
        if (cancel && cancel->load())
            break;
        row.map = time([&] {
            auto mapped = tree.Map<int>([](int x) { return x + 1; });
            if (mapped.Count() != n)
                throw OperationException("Получен неверный результат преобразования");
        });
        if (cancel && cancel->load())
            break;
        row.where = time([&] {
            auto filtered = tree.Where([](int key, int) { return key % 2 == 0; });
            if (filtered.Count() != (n + 1) / 2)
                throw OperationException("Получен неверный результат фильтрации");
        });
        if (cancel && cancel->load())
            break;
        row.balance = time([&] { tree.Balance(); });
        rows.push_back(row);
        if (progress)
            progress(row);
    }
    return rows;
}
inline std::string BenchmarkCsv(const DynamicArray<BenchmarkRow> &rows) {
    std::ostringstream out;
    out << "count,build_ms,find_ms,reduce_ms,map_ms,where_ms,balance_ms\n" << std::setprecision(9);
    for (int i = 0; i < rows.GetSize(); ++i) {
        const auto &r = rows[i];
        out << r.count << ',' << r.build << ',' << r.find << ',' << r.reduce << ',' << r.map << ','
            << r.where << ',' << r.balance << '\n';
    }
    return out.str();
}

#endif