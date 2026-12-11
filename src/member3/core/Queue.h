// Queue.h - generic FIFO queue built from scratch on a singly linked list (Member 3)
//
// Used for "upcoming workouts": sessions are enqueued in chronological order, the front is the
// next workout, and finishing a workout dequeues it. The tree's level-order traversal uses it too.
#pragma once
#include <cstddef>

namespace ft {

template <typename T>
class Queue {
    struct Node {
        T value;
        Node* next;
        explicit Node(const T& v) : value(v), next(nullptr) {}
    };
    Node* head_ = nullptr;  // front: next to leave
    Node* tail_ = nullptr;  // back: last to arrive
    std::size_t size_ = 0;

public:
    Queue() = default;
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() { clear(); }

    // O(1): attach a new node behind the tail
    void enqueue(const T& v) {
        Node* n = new Node(v);
        if (tail_) tail_->next = n;
        else head_ = n;
        tail_ = n;
        ++size_;
    }

    // O(1): remove the front node. Returns false when the queue is empty.
    bool dequeue(T& out) {
        if (!head_) return false;
        Node* n = head_;
        out = n->value;
        head_ = n->next;
        if (!head_) tail_ = nullptr;
        delete n;
        --size_;
        return true;
    }

    bool front(T& out) const {
        if (!head_) return false;
        out = head_->value;
        return true;
    }

    // O(n): read the i-th element from the front without removing it (0 = front)
    bool at(std::size_t i, T& out) const {
        Node* n = head_;
        while (n && i > 0) { n = n->next; --i; }
        if (!n) return false;
        out = n->value;
        return true;
    }

    bool empty() const { return head_ == nullptr; }
    std::size_t size() const { return size_; }
    void clear() { T tmp; while (dequeue(tmp)) {} }
};

}  // namespace ft
