#pragma once
// DSA Role: Fixed-size circular queue (ring buffer) with capacity CAPACITY.
// Used for rotating evaluator assignment: when the last certified user is
// reached the index wraps back to the first, ensuring fair distribution.
// Default capacity is 5 as per specification.

#include <stdexcept>

template<typename T, int CAPACITY = 5>
class CircularQueue {
    T   data_[CAPACITY];
    int head_;
    int tail_;
    int size_;

public:
    CircularQueue() : head_(0), tail_(0), size_(0) {}

    CircularQueue(const CircularQueue&)            = default;
    CircularQueue& operator=(const CircularQueue&) = default;

    void enqueue(const T& item) {
        if (full()) throw std::overflow_error("CircularQueue is full");
        data_[tail_] = item;
        tail_ = (tail_ + 1) % CAPACITY;
        ++size_;
    }

    void dequeue() {
        if (empty()) throw std::underflow_error("CircularQueue is empty");
        head_ = (head_ + 1) % CAPACITY;
        --size_;
    }

    T& front() {
        if (empty()) throw std::underflow_error("CircularQueue is empty");
        return data_[head_];
    }
    const T& front() const {
        if (empty()) throw std::underflow_error("CircularQueue is empty");
        return data_[head_];
    }

    // Rotate: peek front, dequeue it, re-enqueue at back, return the value.
    // This implements the round-robin evaluator rotation.
    T rotate() {
        if (empty()) throw std::underflow_error("CircularQueue is empty");
        T item = data_[head_];
        head_ = (head_ + 1) % CAPACITY;
        data_[tail_] = item;
        tail_ = (tail_ + 1) % CAPACITY;
        // size_ unchanged — element moved from front to back
        return item;
    }

    bool empty()    const { return size_ == 0;        }
    bool full()     const { return size_ == CAPACITY;  }
    int  size()     const { return size_;              }
    int  capacity() const { return CAPACITY;           }

    // Indexed access: index 0 is front, index size()-1 is back
    T& operator[](int i) {
        if (i < 0 || i >= size_) throw std::out_of_range("CircularQueue index");
        return data_[(head_ + i) % CAPACITY];
    }
    const T& operator[](int i) const {
        if (i < 0 || i >= size_) throw std::out_of_range("CircularQueue index");
        return data_[(head_ + i) % CAPACITY];
    }

    void clear() { head_ = tail_ = size_ = 0; }
};
