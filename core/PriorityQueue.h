// Manually implemented binary min-heap (no priority_queue).
#pragma once
#include <cstddef>

using namespace std;

struct HeapNode {
    long long primary;    // selected-mode cost (distance / time / toll)
    long long secondary;  // distance, used as deterministic tie-breaker
    int vertex;
};

class PriorityQueue {
public:
    PriorityQueue() : heap_(nullptr), size_(0), capacity_(0) { grow(16); }
    ~PriorityQueue() { delete[] heap_; }
    PriorityQueue(const PriorityQueue&) = delete;
    PriorityQueue& operator=(const PriorityQueue&) = delete;

    bool empty() const { return size_ == 0; }
    size_t size() const { return size_; }

    void insert(long long primary, long long secondary, int vertex) {
        if (size_ == capacity_) grow(capacity_ * 2);
        heap_[size_] = {primary, secondary, vertex};
        siftUp(size_++);
    }

    // Removes and returns the smallest element. Call only when !empty().
    HeapNode extractMin() {
        HeapNode top = heap_[0];
        heap_[0] = heap_[--size_];
        if (size_ > 0) siftDown(0);
        return top;
    }

private:
    HeapNode* heap_;
    size_t size_, capacity_;

    static bool less(const HeapNode& a, const HeapNode& b) {
        if (a.primary != b.primary) return a.primary < b.primary;
        return a.secondary < b.secondary;
    }
    void grow(size_t newCap) {
        HeapNode* n = new HeapNode[newCap];
        for (size_t i = 0; i < size_; ++i) n[i] = heap_[i];
        delete[] heap_;
        heap_ = n;
        capacity_ = newCap;
    }
    void siftUp(size_t i) {
        while (i > 0) {
            size_t p = (i - 1) / 2;
            if (!less(heap_[i], heap_[p])) break;
            HeapNode t = heap_[i]; heap_[i] = heap_[p]; heap_[p] = t;
            i = p;
        }
    }
    void siftDown(size_t i) {
        for (;;) {
            size_t l = 2 * i + 1, r = l + 1, m = i;
            if (l < size_ && less(heap_[l], heap_[m])) m = l;
            if (r < size_ && less(heap_[r], heap_[m])) m = r;
            if (m == i) break;
            HeapNode t = heap_[i]; heap_[i] = heap_[m]; heap_[m] = t;
            i = m;
        }
    }
};
