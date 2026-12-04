#include "TestRunner.h"
#include <iostream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    int failed = 0;
    auto results = RunAllTests([&](const TestResult &r) {
        std::cout << (r.passed ? "ПРОЙДЕН: " : "ОШИБКА: ") << r.name << " (" << r.milliseconds << " мс) "
                  << r.details << '\n';
        if (!r.passed)
            ++failed;
    });
    std::cout << "Пройдено: " << results.GetSize() - failed << " из " << results.GetSize()
              << "; ошибок: " << failed << '\n';
    return failed ? 1 : 0;
}
