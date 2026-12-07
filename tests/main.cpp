#include <gtest/gtest.h>
#include <cstring>
#include <iostream>
#include <string>
#include <string_view>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
namespace {
bool ConsumePrefix(std::string_view &text, std::string_view prefix) {
    if (text.substr(0, prefix.size()) != prefix)
        return false;
    text.remove_prefix(prefix.size());
    return true;
}

std::string_view TakeLine(std::string_view &text) {
    const auto end = text.find('\n');
    const auto line = text.substr(0, end);
    text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    return line;
}

std::string TestValue(std::string_view value) {
    if (value == "true")
        return "истина";
    if (value == "false")
        return "ложь";
    constexpr std::string_view objectMarker = "-byte object ";
    const auto marker = value.find_first_not_of("0123456789");
    if (marker != std::string_view::npos && value.substr(marker, objectMarker.size()) == objectMarker)
        return "объект размером " + std::string(value.substr(0, marker)) + " байт " +
               std::string(value.substr(marker + objectMarker.size()));
    return std::string(value);
}

std::string_view ExceptionDescription(std::string_view description) {
    static constexpr std::string_view translations[][2] = {
        {"Count cannot be negative", "Количество не может быть отрицательным"},
        {"Cannot create DynamicArray with size < 0", "Размер массива не может быть отрицательным"},
        {"Index out of bounds", "Индекс вне границ массива"},
        {"New size cannot be negative", "Новый размер не может быть отрицательным"},
        {"Cannot pop from empty array", "Нельзя извлечь элемент из пустого массива"},
    };
    for (const auto &translation : translations)
        if (description == translation[0])
            return translation[1];
    return description;
}

void PrintOperand(std::string_view &message) {
    auto expression = TakeLine(message);
    ConsumePrefix(expression, "  ");
    auto remaining = message;
    auto value = TakeLine(remaining);
    if (ConsumePrefix(value, "    Which is: ")) {
        message = remaining;
        std::cout << expression << " = " << TestValue(value);
        auto text = message;
        if (ConsumePrefix(text, "    As Text: ")) {
            const auto end = text.find("\"\n");
            if (end != std::string_view::npos) {
                std::cout << "\n    Как текст: " << text.substr(0, end + 1);
                message = text.substr(end + 2);
            }
        }
    } else {
        std::cout << TestValue(expression);
    }
}

void PrintExpected(std::string_view line) {
    constexpr std::string_view throws = " throws an exception of type ";
    constexpr std::string_view comparison = "), actual: ";
    const auto exceptionPos = line.rfind(throws);
    if (exceptionPos != std::string_view::npos) {
        auto type = line.substr(exceptionPos + throws.size());
        if (!type.empty() && type.back() == '.')
            type.remove_suffix(1);
        std::cout << "Ожидалось исключение типа " << type << " при выполнении "
                  << line.substr(0, exceptionPos) << '.';
        return;
    }
    const auto comparisonPos = line.find(comparison);
    if (comparisonPos == std::string_view::npos) {
        std::cout << "Ожидалось: " << TestValue(line);
        return;
    }
    const auto values = line.substr(comparisonPos + comparison.size());
    const auto separator = values.find(" vs ");
    std::cout << "Ожидалось: " << line.substr(0, comparisonPos + 1) << "\nФактические значения: ";
    if (separator == std::string_view::npos)
        std::cout << values;
    else
        std::cout << TestValue(values.substr(0, separator)) << " и " << TestValue(values.substr(separator + 4));
}

void PrintLine(std::string_view line) {
    static constexpr std::string_view translations[][2] = {
        {"Value of: ", "Выражение: "},
        {"  Actual: true", "Фактически: истина"},
        {"  Actual: false", "Фактически: ложь"},
        {"  Actual: it throws nothing.", "Фактически: исключение не возникло."},
        {"  Actual: it throws a different type.", "Фактически: исключение другого типа."},
        {"Unknown C++ exception thrown in the test body.", "Неизвестное исключение C++ в теле теста."},
        {"Unknown C++ exception thrown in ", "Неизвестное исключение C++ в "},
        {"    Which is: ", "    Значение: "},
        {"    As Text: ", "    Как текст: "},
        {"With diff:", "Различия:"},
        {"Ignoring case", "Регистр символов не учитывается"},
        {"Google Test trace:", "Контекст проверки:"},
        {"Stack trace:", "Стек вызовов:"},
    };
    if (ConsumePrefix(line, "Expected: ")) {
        PrintExpected(line);
        return;
    }
    if (line == "Failed") {
        std::cout << "Явно указанный сбой проверки";
        return;
    }
    for (const auto &translation : translations) {
        if (ConsumePrefix(line, translation[0])) {
            std::cout << translation[1] << line;
            return;
        }
    }
    std::cout << line;
}

bool PrintException(std::string_view &message) {
    constexpr std::string_view wrongPrefix = "  Actual: it throws ";
    constexpr std::string_view detail = " with description \"";
    constexpr std::string_view unexpectedPrefix = "C++ exception with description \"";
    constexpr std::string_view locationMarker = "\" thrown in ";
    auto text = message;
    if (ConsumePrefix(text, wrongPrefix)) {
        const auto descriptionPos = text.find(detail);
        const auto firstEnd = text.find('\n');
        if (descriptionPos == std::string_view::npos || descriptionPos > firstEnd)
            return false;
        const auto type = text.substr(0, descriptionPos);
        text.remove_prefix(descriptionPos + detail.size());
        const auto descriptionEnd = text.find("\".\n");
        if (descriptionEnd == std::string_view::npos)
            return false;
        std::cout << "Фактически: исключение типа " << type << ". Сообщение: "
                  << ExceptionDescription(text.substr(0, descriptionEnd)) << '\n';
        message = text.substr(descriptionEnd + 3);
        return true;
    }
    if (ConsumePrefix(text, unexpectedPrefix)) {
        const auto locationPos = text.find(locationMarker);
        if (locationPos == std::string_view::npos)
            return false;
        message = text.substr(locationPos + locationMarker.size());
        auto location = TakeLine(message);
        if (!location.empty() && location.back() == '.')
            location.remove_suffix(1);
        if (location == "the test body")
            location = "теле теста";
        std::cout << "Исключение C++ в " << location << ". Сообщение: "
                  << ExceptionDescription(text.substr(0, locationPos)) << '\n';
        return true;
    }
    return false;
}

void PrintDiagnostic(const testing::TestPartResult &part) {
    if (part.file_name())
        std::cout << part.file_name() << ':' << part.line_number() << '\n';

    std::string_view message = part.message();
    if (ConsumePrefix(message, "Expected equality of these values:\n")) {
        std::cout << "Ожидалось равенство значений\nФактически: ";
        PrintOperand(message);
        std::cout << "\nОжидалось: ";
        PrintOperand(message);
        std::cout << '\n';
    }
    while (!message.empty()) {
        if (PrintException(message))
            continue;
        PrintLine(TakeLine(message));
        std::cout << '\n';
    }
}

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
            PrintDiagnostic(part);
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
