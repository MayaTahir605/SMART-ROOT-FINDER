// Stack (singly linked list) of previously calculated routes (LIFO).
#pragma once
#include <string>

using namespace std;

class RouteHistory {
public:
    RouteHistory() : top_(nullptr), count_(0) {}
    ~RouteHistory() { while (!empty()) pop(); }
    RouteHistory(const RouteHistory&) = delete;
    RouteHistory& operator=(const RouteHistory&) = delete;

    void push(const string& r) { top_ = new Node{r, top_}; ++count_; }
    string pop() {
        if (!top_) return "";
        Node* t = top_; string r = t->route;
        top_ = t->next; delete t; --count_;
        return r;
    }
    bool empty() const { return top_ == nullptr; }
    int size() const { return count_; }
    // Most recent first, one per line.
    string display() const {
        string out;
        for (Node* n = top_; n; n = n->next) out += n->route + "\n";
        return out;
    }
private:
    struct Node { string route; Node* next; };
    Node* top_;
    int count_;
};
