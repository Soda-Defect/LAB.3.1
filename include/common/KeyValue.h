#ifndef KEYVALUE_H
#define KEYVALUE_H

template <class K, class V> struct KeyValue {
    K key{};
    V value{};
    bool operator==(const KeyValue &other) const {
        return key == other.key && value == other.value;
    }
};

#endif
