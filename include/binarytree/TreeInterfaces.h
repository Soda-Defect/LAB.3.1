#ifndef TREEINTERFACES_H
#define TREEINTERFACES_H

#include <string>
#include "smart_pointer/UnqPtr.h"
#include "common/Exceptions.h"
#include "domain/DomainTypes.h"

enum class TraversalOrder { KLR, KRL, LRK, LKR, RLK, RKL };
inline std::string OrderTokens(TraversalOrder o) {
    switch (o) {
    case TraversalOrder::KLR:
        return "KLR";
    case TraversalOrder::KRL:
        return "KRL";
    case TraversalOrder::LRK:
        return "LRK";
    case TraversalOrder::LKR:
        return "LKR";
    case TraversalOrder::RLK:
        return "RLK";
    case TraversalOrder::RKL:
        return "RKL";
    }
    throw InvalidArgumentException("Неизвестный порядок обхода");
}
template <class T> class IEnumerator {
  public:
    virtual ~IEnumerator() = default;
    virtual bool MoveNext() = 0;
    virtual const T &Current() const = 0;
    virtual void Reset() = 0;
};
template <class T> class IEnumerable {
  public:
    virtual ~IEnumerable() = default;
    virtual UnqPtr<IEnumerator<T>>
    GetEnumerator(TraversalOrder order = TraversalOrder::KLR) const = 0;
};
template <class K, class V> class ICollection : public IEnumerable<KeyValue<K, V>> {
  public:
    virtual void Add(const K &key, const V &value) = 0;
    virtual bool Remove(const K &key) = 0;
    virtual bool Contains(const K &key) const = 0;
    virtual const V &Get(const K &key) const = 0;
    virtual void SetValue(const K &key, const V &value) = 0;
    virtual int Count() const noexcept = 0;
    virtual void Clear() noexcept = 0;
};

#endif