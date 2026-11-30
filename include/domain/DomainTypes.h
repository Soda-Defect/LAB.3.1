#ifndef DOMAINTYPES_H
#define DOMAINTYPES_H

#include <cmath>
#include <complex>
#include <iomanip>
#include <limits>
#include <sstream>
#include <tuple>
#include "common/Exceptions.h"

struct Student {
    int id = 0;
    std::string name, birthDate, group;
    bool operator==(const Student &b) const {
        return std::tie(id, name, birthDate, group) == std::tie(b.id, b.name, b.birthDate, b.group);
    }
    bool operator<(const Student &b) const {
        return std::tie(id, name, birthDate, group) < std::tie(b.id, b.name, b.birthDate, b.group);
    }
};
struct Teacher {
    int id = 0;
    std::string name, birthDate, subject;
    bool operator==(const Teacher &b) const {
        return std::tie(id, name, birthDate, subject) ==
               std::tie(b.id, b.name, b.birthDate, b.subject);
    }
    bool operator<(const Teacher &b) const {
        return std::tie(id, name, birthDate, subject) <
               std::tie(b.id, b.name, b.birthDate, b.subject);
    }
};
inline std::ostream &operator<<(std::ostream &s, const Student &v) {
    return s << v.id << ' ' << std::quoted(v.name) << ' ' << std::quoted(v.birthDate) << ' '
             << std::quoted(v.group);
}
inline std::istream &operator>>(std::istream &s, Student &v) {
    return s >> v.id >> std::quoted(v.name) >> std::quoted(v.birthDate) >> std::quoted(v.group);
}
inline std::ostream &operator<<(std::ostream &s, const Teacher &v) {
    return s << v.id << ' ' << std::quoted(v.name) << ' ' << std::quoted(v.birthDate) << ' '
             << std::quoted(v.subject);
}
inline std::istream &operator>>(std::istream &s, Teacher &v) {
    return s >> v.id >> std::quoted(v.name) >> std::quoted(v.birthDate) >> std::quoted(v.subject);
}

inline double FunctionSquare(double x) {
    return x * x;
}
inline double FunctionNegate(double x) {
    return -x;
}
inline double FunctionIncrement(double x) {
    return x + 1;
}

struct FunctionValue {
    using Pointer = double (*)(double);
    std::string name = "square";
    Pointer function = &FunctionSquare;
    explicit FunctionValue(const std::string &n = "square") : name(n) {
        if (n == "square")
            function = &FunctionSquare;
        else if (n == "negate")
            function = &FunctionNegate;
        else if (n == "increment")
            function = &FunctionIncrement;
        else if (n == "sin")
            function = static_cast<Pointer>(&std::sin);
        else
            throw ParseException("Неизвестная функция: " + n);
    }
    double operator()(double x) const {
        return function(x);
    }
    bool operator==(const FunctionValue &b) const {
        return name == b.name;
    }
    bool operator<(const FunctionValue &b) const {
        return name < b.name;
    }
};
inline std::ostream &operator<<(std::ostream &s, const FunctionValue &v) {
    return s << v.name;
}
inline std::istream &operator>>(std::istream &s, FunctionValue &v) {
    std::string n;
    if (s >> n)
        v = FunctionValue(n);
    return s;
}

template <class T> struct ValueLess {
    bool operator()(const T &a, const T &b) const {
        return a < b;
    }
};
template <> struct ValueLess<std::complex<double>> {
    bool operator()(const std::complex<double> &a, const std::complex<double> &b) const {

        return std::make_tuple(a.real(), a.imag()) < std::make_tuple(b.real(), b.imag());
    }
};
template <class T> struct ValueCodec {
    static std::string Encode(const T &value) {
        std::ostringstream s;
        s << std::setprecision(17) << value;
        if (!s)
            throw ParseException("Не удалось записать значение в текст");
        return s.str();
    }
    static T Decode(const std::string &text) {
        std::istringstream s(text);
        T value{};
        if (!(s >> value))
            throw ParseException("Некорректное значение: " + text);
        s >> std::ws;
        if (!s.eof())
            throw ParseException("Лишние символы в значении: " + text);
        return value;
    }
};
template <> struct ValueCodec<std::string> {
    static std::string Encode(const std::string &v) {
        return v;
    }
    static std::string Decode(const std::string &v) {
        return v;
    }
};
template <> struct ValueCodec<double> {
    static std::string Encode(double v) {
        std::ostringstream s;
        s << std::setprecision(17) << v;
        return s.str();
    }
    static double Decode(const std::string &v) {
        std::istringstream s(v);
        double x;
        if (!(s >> x) || !std::isfinite(x))
            throw ParseException("Ожидалось конечное вещественное число");
        s >> std::ws;
        if (!s.eof())
            throw ParseException("Лишние символы после вещественного числа");
        return x;
    }
};
template <> struct ValueCodec<std::complex<double>> {
    static std::string Encode(const std::complex<double> &v) {
        return ValueCodec<double>::Encode(v.real()) + " " + ValueCodec<double>::Encode(v.imag());
    }
    static std::complex<double> Decode(const std::string &v) {
        std::istringstream s(v);
        double r, i;
        if (!(s >> r >> i) || !std::isfinite(r) || !std::isfinite(i))
            throw ParseException("Ожидались действительная и мнимая части");
        s >> std::ws;
        if (!s.eof())
            throw ParseException("Лишние символы после комплексного числа");
        return {r, i};
    }
};

template <class K, class V> struct KeyValue {
    K key{};
    V value{};
    bool operator==(const KeyValue &other) const {
        return key == other.key && value == other.value;
    }
};
template <class K, class V> struct ValueCodec<KeyValue<K, V>> {
    static std::string Encode(const KeyValue<K, V> &entry) {
        const auto key = ValueCodec<K>::Encode(entry.key);
        const auto value = ValueCodec<V>::Encode(entry.value);
        return "KV1 " + std::to_string(key.size()) + ":" + key +
               std::to_string(value.size()) + ":" + value;
    }
    static KeyValue<K, V> Decode(const std::string &text) {
        if (text.compare(0, 4, "KV1 ") != 0)
            throw ParseException("Ожидалась пара «ключ–значение» версии KV1");
        std::size_t pos = 4;
        auto field = [&]() {
            if (pos >= text.size() || text[pos] < '0' || text[pos] > '9')
                throw ParseException("Ожидалась длина поля пары");
            std::size_t length = 0;
            while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
                const unsigned digit = static_cast<unsigned>(text[pos++] - '0');
                if (length > text.size() / 10 ||
                    (length == text.size() / 10 && digit > text.size() % 10))
                    throw ParseException("Слишком большая длина поля пары");
                length = length * 10 + digit;
            }
            if (pos >= text.size() || text[pos++] != ':' || length > text.size() - pos)
                throw ParseException("Поле пары записано не полностью");
            auto result = text.substr(pos, length);
            pos += length;
            return result;
        };
        auto key = ValueCodec<K>::Decode(field());
        auto value = ValueCodec<V>::Decode(field());
        if (pos != text.size())
            throw ParseException("Лишние символы после пары «ключ–значение»");
        return {key, value};
    }
};

#endif