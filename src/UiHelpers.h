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
inline QString ThreadMoveText(ThreadMove move) {
    switch (move) {
    case ThreadMove::LeftChild:
        return "левый потомок";
    case ThreadMove::RightChild:
        return "правый потомок";
    case ThreadMove::RightThread:
        return "правая нить";
    case ThreadMove::Parent:
        return "родитель";
    }
    throw InvalidArgumentException("Неизвестный переход прошивки");
}
template <class K, class T> QString ThreadedWalkText(const ThreadedTree<K, T> &tree) {
    if (tree.nodes.GetSize() == 0)
        return "Дерево пустое.";

    constexpr int limit = 200;
    const auto nodeText = [&](int index) {
        return QString("№%1 (%2)")
            .arg(index)
            .arg(Q(ValueCodec<T>::Encode(tree.nodes.At(index).value)));
    };
    QString out = "Обход по нитям:\n";
    int step = 0;
    tree.Traverse(
        [&](int index, const auto &) {
            if (++step <= limit)
                out += QString("%1. Посещаем %2\n").arg(step).arg(nodeText(index));
        },
        [&](int from, int to, ThreadMove move) {
            if (++step <= limit)
                out += QString("%1. %2 → %3 (%4)\n")
                           .arg(step)
                           .arg(nodeText(from), nodeText(to), ThreadMoveText(move));
        });
    if (step > limit)
        out += QString("… ещё %1 шагов\n").arg(step - limit);
    out += "Обход завершён.\n\nСвязи узлов\n"
           "Индекс | значение | левая связь (нить?) | правая связь (нить?)\n";
    for (int i = 0; i < qMin(tree.nodes.GetSize(), limit); ++i) {
        const auto &link = tree.nodes.At(i);
        out += QString("%1 | %2 | %3 (%4) | %5 (%6)\n")
                   .arg(QString::number(i), Q(ValueCodec<T>::Encode(link.value)),
                        QString::number(link.left), link.leftIsThread ? "да" : "нет",
                        QString::number(link.right), link.rightIsThread ? "да" : "нет");
    }
    if (tree.nodes.GetSize() > limit)
        out += QString("… ещё %1 узлов\n").arg(tree.nodes.GetSize() - limit);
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
    DynamicArray<KeyValue<int, T>> result;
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
        result.push_back({key, ValueCodec<T>::Decode(S(payload))});
    }
    return result;
}
}

#endif
