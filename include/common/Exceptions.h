#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H
#include <exception>
#include <string>
#include <utility>

class TreeException : public std::exception {
    std::string message_;

  public:
    explicit TreeException(std::string message) : message_(std::move(message)) {}
    const char *what() const noexcept override {
        return message_.c_str();
    }
};
class IndexOutOFBoundsException : public TreeException {
    using TreeException::TreeException;
};
class SizeException : public TreeException {
    using TreeException::TreeException;
};
class InvalidArgumentException : public TreeException {
    using TreeException::TreeException;
};
class EmptyTreeException : public TreeException {
    using TreeException::TreeException;
};
class PathException : public TreeException {
    using TreeException::TreeException;
};
class ParseException : public TreeException {
    using TreeException::TreeException;
};
class OperationException : public TreeException {
    using TreeException::TreeException;
};
#endif
