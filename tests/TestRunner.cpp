#include "TestRunner.h"
#include "TestSupport.h"
#include <chrono>

DynamicArray<TestResult> RunAllTests(const std::function<void(const TestResult &)> &progress,
                                    const std::atomic_bool *cancel) {
    DynamicArray<TestResult> results;
    const TreeTests::TestCase test = [&](const std::string &name, const std::function<void()> &action) {
        if (cancel && cancel->load())
            return;
        TestResult r;
        r.name = name;
        const auto start = std::chrono::steady_clock::now();
        try {
            action();
            r.passed = true;
            r.details = "Успешно";
        } catch (const std::exception &e) {
            r.details = e.what();
        } catch (...) {
            r.details = "Неизвестное исключение";
        }
        r.milliseconds =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                .count();
        results.push_back(r);
        if (progress)
            progress(r);
    };
    TreeTests::RunTreeOperationsTests(test);
    TreeTests::RunSearchTreeTests(test);
    TreeTests::RunTraversalTests(test);
    TreeTests::RunSerializationTests(test);
    TreeTests::RunStorageTests(test);
    TreeTests::RunStressTests(test);
    return results;
}
