#pragma once
// DSA Role: LIFO stack built on LinkedList.
// Used to store the full status-change history for every procurement tender.
// Every status transition is pushed with a timestamp; admin can pop to undo.

#include "LinkedList.h"
#include <functional>
#include <stdexcept>

template<typename T>
class Stack {
    LinkedList<T> list_;

public:
    Stack()  = default;
    ~Stack() = default;

    Stack(const Stack&)            = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& data) { list_.insertFront(data); }

    void pop() {
        if (empty()) throw std::underflow_error("Stack underflow");
        list_.removeFirst();
    }

    T& top() {
        if (empty()) throw std::underflow_error("Stack is empty");
        return list_.front();
    }
    const T& top() const {
        if (empty()) throw std::underflow_error("Stack is empty");
        return list_.getHead()->data;
    }

    bool empty() const { return list_.empty(); }
    int  size()  const { return list_.size();  }

    void clear() { list_.clear(); }

    // Iterate from top to bottom (useful for history display)
    void forEach(std::function<void(const T&)> fn) const { list_.forEach(fn); }
};
