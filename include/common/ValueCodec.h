#ifndef VALUECODEC_H
#define VALUECODEC_H

#include <cctype>
#include <cmath>
#include <complex>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include "common/Exceptions.h"
#include "common/KeyValue.h"

namespace tree_detail {
inline void Expect(const std::string &s, std::size_t &pos, char ch) {
    if (pos >= s.size() || s[pos] != ch)
        throw ParseException("Неожиданный символ в байтовой позиции " + std::to_string(pos));
    ++pos;
}

inline std::string ReadPayload(const std::string &s, std::size_t &pos) {
    if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos])))
        throw ParseException("Ожидалась длина значения");
    std::size_t size = 0;
    while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
        const unsigned digit = static_cast<unsigned>(s[pos++] - '0');
        if (size > s.size() / 10 || (size == s.size() / 10 && digit > s.size() % 10))
            throw ParseException("Длина значения слишком велика");
        size = size * 10 + digit;
    }
    Expect(s, pos, ':');
    if (size > s.size() - pos)
        throw ParseException("Значение записано не полностью");
    std::string result = s.substr(pos, size);
    pos += size;
    return result;
}
}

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
        if (!std::isfinite(v))
            throw ParseException("Ожидалось конечное вещественное число");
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
        auto key = ValueCodec<K>::Decode(tree_detail::ReadPayload(text, pos));
        auto value = ValueCodec<V>::Decode(tree_detail::ReadPayload(text, pos));
        if (pos != text.size())
            throw ParseException("Лишние символы после пары «ключ–значение»");
        return {key, value};
    }
};

#endif
