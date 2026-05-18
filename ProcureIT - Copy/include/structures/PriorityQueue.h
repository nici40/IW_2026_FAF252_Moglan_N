#pragma once
// DSA Role: Max-heap priority queue backed by a dynamic array.
// Core bid evaluation engine: each node holds a Bid with a composite score.
// The heap always exposes the highest-scored bid first.
// Compare(a,b) returns true when 'a' has LOWER priority than 'b'
// (same convention as std::priority_queue / std::less).

#include <stdexcept>
#include <functional>

template<typename T, typename Compare = std::less<T>>
class PriorityQueue {
    T*      data_;
    int     size_;
    int     capacity_;
    Compare comp_;

    void grow() {
        int newCap = capacity_ * 2;
        T*  newData = new T[newCap];
        for (int i = 0; i < size_; ++i) newData[i] = data_[i];
        delete[] data_;
        data_     = newData;
        capacity_ = newCap;
    }

    void swap(int i, int j) {
        T tmp    = data_[i];
        data_[i] = data_[j];
        data_[j] = tmp;
    }

    void heapifyUp(int i) {
        while (i > 0) {
            int parent = (i - 1) / 2;
            if (comp_(data_[parent], data_[i])) { // parent < child → swap up
                swap(parent, i);
                i = parent;
            } else break;
        }
    }

    void heapifyDown(int i) {
        while (true) {
            int largest = i;
            int left    = 2 * i + 1;
            int right   = 2 * i + 2;
            if (left  < size_ && comp_(data_[largest], data_[left]))  largest = left;
            if (right < size_ && comp_(data_[largest], data_[right])) largest = right;
            if (largest != i) { swap(largest, i); i = largest; }
            else break;
        }
    }

public:
    explicit PriorityQueue(int initCap = 64)
        : size_(0), capacity_(initCap > 0 ? initCap : 64) {
        data_ = new T[capacity_];
    }

    ~PriorityQueue() { delete[] data_; }

    PriorityQueue(const PriorityQueue&)            = delete;
    PriorityQueue& operator=(const PriorityQueue&) = delete;

    void push(const T& item) {
        if (size_ >= capacity_) grow();
        data_[size_++] = item;
        heapifyUp(size_ - 1);
    }

    void pop() {
        if (empty()) throw std::underflow_error("PriorityQueue is empty");
        data_[0] = data_[--size_];
        if (size_ > 0) heapifyDown(0);
    }

    const T& top() const {
        if (empty()) throw std::underflow_error("PriorityQueue is empty");
        return data_[0];
    }

    bool empty() const { return size_ == 0; }
    int  size()  const { return size_;      }

    void clear() { size_ = 0; }
};
