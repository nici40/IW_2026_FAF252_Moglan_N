#pragma once
// DSA Role: Double-ended queue built on LinkedList.
// Used for the admin urgent-review queue: urgent tenders are pushed to the
// front, normal tenders to the back; processing always pops from the front.

#include "LinkedList.h"
#include <functional>
#include <stdexcept>

template<typename T>
class Deque {
    LinkedList<T> list_;

public:
    Deque()  = default;
    ~Deque() = default;

    Deque(const Deque&)            = delete;
    Deque& operator=(const Deque&) = delete;

    void pushFront(const T& data) { list_.insertFront(data); }
    void pushBack (const T& data) { list_.insertBack(data);  }

    void popFront() {
        if (empty()) throw std::underflow_error("Deque underflow (front)");
        list_.removeFirst();
    }
    void popBack() {
        if (empty()) throw std::underflow_error("Deque underflow (back)");
        list_.removeLast();
    }

    T& front() {
        if (empty()) throw std::underflow_error("Deque is empty");
        return list_.front();
    }
    T& back() {
        if (empty()) throw std::underflow_error("Deque is empty");
        return list_.back();
    }
    const T& front() const {
        if (empty()) throw std::underflow_error("Deque is empty");
        return list_.getHead()->data;
    }
    const T& back() const {
        if (empty()) throw std::underflow_error("Deque is empty");
        return list_.getTail()->data;
    }

    bool empty() const { return list_.empty(); }
    int  size()  const { return list_.size();  }

    void clear() { list_.clear(); }

    void forEach(std::function<void(const T&)> fn) const { list_.forEach(fn); }
};
