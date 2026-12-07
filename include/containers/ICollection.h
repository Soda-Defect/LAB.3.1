#ifndef ICOLLECTION_H
#define ICOLLECTION_H

#include "common/KeyValue.h"
#include "containers/IEnumerable.h"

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
