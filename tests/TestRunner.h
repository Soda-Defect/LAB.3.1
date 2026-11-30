#ifndef TESTRUNNER_H
#define TESTRUNNER_H

#include <atomic>
#include <functional>
#include <string>
#include "containers/ArrayBuffer.h"
struct TestResult {
    std::string name, details;
    bool passed = false;
    double milliseconds = 0;
};
ArrayBuffer<TestResult> RunAllTests(const std::function<void(const TestResult &)> &progress = {}, const std::atomic_bool *cancel = nullptr);

#endif