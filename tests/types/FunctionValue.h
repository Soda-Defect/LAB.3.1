#ifndef FUNCTIONVALUE_H
#define FUNCTIONVALUE_H

#include <cmath>
#include <complex>
#include <iomanip>
#include <sstream>
#include "common/Exceptions.h"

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

#endif