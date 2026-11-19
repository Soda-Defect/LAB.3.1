#pragma once
#include <QString>
#include "UiDomain.h"
namespace UiHelpers {

inline QString Q(const std::string &text) {
    return QString::fromUtf8(text.data(), static_cast<int>(text.size()));
}
inline std::string S(const QString &text) {
    const auto bytes = text.toUtf8();
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}
template <class T> QString ValuesText(const DynamicArray<T> &values, int limit = 200) {
    QString out;
    for (int i = 0; i < qMin(values.GetSize(), limit); ++i) {
        if (i)
            out += "\n";
        out += Q(ValueCodec<T>::Encode(values.At(i)));
    }
    if (values.GetSize() > limit)
        out += QString("\n… ещё %1 значений").arg(values.GetSize() - limit);
    return out;
}
template <class T> DynamicArray<T> ParseLines(const QString &text) {
    ArrayBuffer<T> result;
    const auto lines = text.split('\n');
    for (const QString &line : lines) {
        if constexpr (std::is_same_v<T, std::string>) {
            if (!line.isEmpty())
                result.Push(S(line));
        } else if (!line.trimmed().isEmpty())
            result.Push(ValueCodec<T>::Decode(S(line.trimmed())));
    }
    return result.ToArray();
}
}
