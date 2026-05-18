#pragma once
// DSA Role: FIFO queue built on LinkedList.
// Used for incoming bid submissions: bids enter at the back and are
// processed front-to-back in arrival order.

#include "LinkedList.h"
#include <stdexcept>

template<typename T>
class Queue {
    LinkedList<T> list_;

public:
    Queue()  = default;
    ~Queue() = default;

    Queue(const Queue&)            = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(const T& data) { list_.insertBack(data); }

    void dequeue() {
        if (empty()) throw std::underflow_error("Queue underflow");
        list_.removeFirst();
    }

    T& front() {
        if (empty()) throw std::underflow_error("Queue is empty");
        return list_.front();
    }
    const T& front() const {
        if (empty()) throw std::underflow_error("Queue is empty");
        return list_.getHead()->data;
    }

    bool empty() const { return list_.empty(); }
    int  size()  const { return list_.size();  }

    void clear() { list_.clear(); }

    void forEach(std::function<void(const T&)> fn) const { list_.forEach(fn); }
};
