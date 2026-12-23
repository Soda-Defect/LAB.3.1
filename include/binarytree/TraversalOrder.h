#ifndef TRAVERSALORDER_H
#define TRAVERSALORDER_H

#include <string>
#include "common/Exceptions.h"

enum class TraversalOrder { KLR, KRL, LRK, LKR, RLK, RKL };
inline std::string TraversalOrderToString(TraversalOrder o) {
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

#endif
