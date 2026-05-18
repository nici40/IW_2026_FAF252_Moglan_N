#pragma once
// DSA Role: Doubly linked list — the backbone of the procurement archive.
// Stores all Tender records and serves as the underlying store for Stack,
// Queue, and Deque.  Every node owns its data; clear() frees all nodes.

#include <functional>
#include <stdexcept>

template<typename T>
class LinkedList {
public:
    struct Node {
        T      data;
        Node*  prev;
        Node*  next;
        explicit Node(const T& d) : data(d), prev(nullptr), next(nullptr) {}
    };

private:
    Node* head_;
    Node* tail_;
    int   size_;

public:
    LinkedList()  : head_(nullptr), tail_(nullptr), size_(0) {}
    ~LinkedList() { clear(); }

    LinkedList(const LinkedList&)            = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    // --- Insertion ---------------------------------------------------
    void insertBack(const T& data) {
        Node* n = new Node(data);
        if (!tail_) { head_ = tail_ = n; }
        else        { n->prev = tail_; tail_->next = n; tail_ = n; }
        ++size_;
    }

    void insertFront(const T& data) {
        Node* n = new Node(data);
        if (!head_) { head_ = tail_ = n; }
        else        { n->next = head_; head_->prev = n; head_ = n; }
        ++size_;
    }

    // --- Removal -----------------------------------------------------
    bool removeNode(Node* n) {
        if (!n) return false;
        if (n->prev) n->prev->next = n->next; else head_ = n->next;
        if (n->next) n->next->prev = n->prev; else tail_ = n->prev;
        delete n;
        --size_;
        return true;
    }

    bool removeFirst() { return removeNode(head_); }
    bool removeLast()  { return removeNode(tail_);  }

    // --- Access ------------------------------------------------------
    Node* getHead() const { return head_; }
    Node* getTail() const { return tail_; }
    int   size()    const { return size_; }
    bool  empty()   const { return size_ == 0; }

    T& front() {
        if (!head_) throw std::underflow_error("LinkedList empty");
        return head_->data;
    }
    T& back() {
        if (!tail_) throw std::underflow_error("LinkedList empty");
        return tail_->data;
    }

    // --- Traversal & Search -----------------------------------------
    void forEach(std::function<void(T&)> fn) {
        for (Node* c = head_; c; c = c->next) fn(c->data);
    }
    void forEach(std::function<void(const T&)> fn) const {
        for (Node* c = head_; c; c = c->next) fn(c->data);
    }

    Node* findIf(std::function<bool(const T&)> pred) const {
        for (Node* c = head_; c; c = c->next)
            if (pred(c->data)) return c;
        return nullptr;
    }

    void clear() {
        Node* cur = head_;
        while (cur) { Node* nxt = cur->next; delete cur; cur = nxt; }
        head_ = tail_ = nullptr;
        size_ = 0;
    }
};
