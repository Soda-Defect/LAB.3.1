#ifndef KEYLESS_H
#define KEYLESS_H

#include <complex>
#include <utility>

template <class T> struct KeyLess {
    bool operator()(const T &a, const T &b) const {
        return a < b;
    }
};
template <> struct KeyLess<std::complex<double>> {
    bool operator()(const std::complex<double> &a, const std::complex<double> &b) const {
        return std::make_pair(a.real(), a.imag()) < std::make_pair(b.real(), b.imag());
    }
};

#endif