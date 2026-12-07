#ifndef IENUMERABLE_H
#define IENUMERABLE_H

#include "containers/IEnumerator.h"
#include "smart_pointer/UnqPtr.h"

template <class T> class IEnumerable {
  public:
    virtual ~IEnumerable() = default;
    virtual UnqPtr<IEnumerator<T>> GetEnumerator() const = 0;
};

#endif
