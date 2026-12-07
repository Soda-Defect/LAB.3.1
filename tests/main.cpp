#include <gtest/gtest.h>
#include <cstring>
#include <iostream>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
namespace {
const char *TestDescription(const testing::TestInfo &test) {
    const auto &result = *test.result();
    for (int i = 0; i < result.test_property_count(); ++i) {
        const auto &property = result.GetTestProperty(i);
        if (std::strcmp(property.key(), "description") == 0)
            return property.value();
    }
    return test.name();
}

class RussianTestPrinter : public testing::EmptyTestEventListener {
    void OnTestEnd(const testing::TestInfo &test) override {
        const auto &result = *test.result();
        const char *status = result.Skipped() ? "ПРОПУЩЕН: "
                             : result.Passed() ? "ПРОЙДЕН: " : "ОШИБКА: ";
        std::cout << status << TestDescription(test) << " (" << result.elapsed_time() << " мс)\n";
        for (int i = 0; i < result.total_part_count(); ++i) {
            const auto &part = result.GetTestPartResult(i);
            if (part.passed())
                continue;
            if (part.file_name())
                std::cout << part.file_name() << ':' << part.line_number() << '\n';
            std::cout << part.message() << '\n';
        }
    }

    void OnTestProgramEnd(const testing::UnitTest &tests) override {
        std::cout << "Пройдено: " << tests.successful_test_count()
                  << " из " << tests.test_to_run_count()
                  << "; ошибок: " << tests.failed_test_count()
                  << "; пропущено: " << tests.skipped_test_count() << '\n';
    }
};
}

int main(int argc, char **argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    testing::InitGoogleTest(&argc, argv);
    auto &listeners = testing::UnitTest::GetInstance()->listeners();
    delete listeners.Release(listeners.default_result_printer());
    listeners.Append(new RussianTestPrinter);
    return RUN_ALL_TESTS();
}
