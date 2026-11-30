#ifndef UIHELPERS_H
#define UIHELPERS_H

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
template <class K, class T> QString EntryText(const KeyValue<K, T> &entry) {
    return Q(ValueCodec<K>::Encode(entry.key)) + " | " + Q(ValueCodec<T>::Encode(entry.value));
}
template <class K, class T>
QString EntriesText(const DynamicArray<KeyValue<K, T>> &entries, int limit = 200) {
    QString out;
    for (int i = 0; i < qMin(entries.GetSize(), limit); ++i) {
        if (i)
            out += "\n";
        out += EntryText(entries.At(i));
    }
    if (entries.GetSize() > limit)
        out += QString("\n… ещё %1 пар").arg(entries.GetSize() - limit);
    return out;
}
template <class T> DynamicArray<KeyValue<int, T>> ParseEntries(const QString &text) {
    ArrayBuffer<KeyValue<int, T>> result;
    const auto lines = text.split('\n');
    for (int i = 0; i < lines.size(); ++i) {
        const auto &line = lines.at(i);
        if (line.trimmed().isEmpty())
            continue;
        const int separator = line.indexOf('|');
        if (separator < 0)
            throw ParseException("Строка " + std::to_string(i + 1) +
                                 ": требуется формат «ключ | значение»");
        const int key = ValueCodec<int>::Decode(S(line.left(separator).trimmed()));
        QString payload = line.mid(separator + 1);
        if (payload.startsWith(' '))
            payload.remove(0, 1);
        if constexpr (!std::is_same_v<T, std::string>)
            payload = payload.trimmed();
        result.Push({key, ValueCodec<T>::Decode(S(payload))});
    }
    return result.ToArray();
}
}

#endif