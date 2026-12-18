#ifndef VALUELESS_H
#define VALUELESS_H

#include <complex>
#include <tuple>

template <class T> struct ValueLess {
    bool operator()(const T &a, const T &b) const {
        return a < b;
    }
};
template <> struct ValueLess<std::complex<double>> {
    bool operator()(const std::complex<double> &a, const std::complex<double> &b) const {
        return std::make_tuple(a.real(), a.imag()) < std::make_tuple(b.real(), b.imag());
    }
};

#endif