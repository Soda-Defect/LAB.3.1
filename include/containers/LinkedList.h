#ifndef LINKEDLIST_H
#define LINKEDLIST_H

#include <utility>
#include "common/Exceptions.h"
#include "smart_pointer/UnqPtr.h"

template <class T> class LinkedList {
    struct Node {
        T data;
        Node *prev;
        UnqPtr<Node> next;

        Node(const T &value, Node *previous) : data(value), prev(previous) {}
    };

    UnqPtr<Node> head_;
    Node *tail_ = nullptr;

    void RemoveLast() noexcept {
        tail_ = tail_->prev;
        if (tail_)
            tail_->next.Reset();
        else
            head_.Reset();
    }

  public:
    LinkedList() = default;
    LinkedList(const LinkedList &) = delete;
    LinkedList &operator=(const LinkedList &) = delete;

    ~LinkedList() {
        while (tail_)
            RemoveLast();
    }

    bool IsEmpty() const noexcept {
        return !tail_;
    }

    void push_back(const T &value) {
        auto node = make_unq<Node>(value, tail_);
        auto *newTail = node.Get();
        if (tail_)
            tail_->next = std::move(node);
        else
            head_ = std::move(node);
        tail_ = newTail;
    }

    T pop_back() {
        if (IsEmpty())
            throw IndexOutOFBoundsException("Список пуст");
        T value = tail_->data;
        RemoveLast();
        return value;
    }
};

#endif
