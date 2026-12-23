// Hash table (separate chaining) mapping city name -> city id.
// Lookup is case-insensitive.
#pragma once
#include <string>

using namespace std;

class HashTable {
public:
    static const int TABLE_SIZE = 101;
    HashTable() { for (int i = 0; i < TABLE_SIZE; ++i) table_[i] = nullptr; }
    ~HashTable() { clear(); }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    bool insert(const string& key, int value) {
        int h = hash(key);
        for (Node* n = table_[h]; n; n = n->next)
            if (n->key == norm(key)) return false;  // already present
        table_[h] = new Node{norm(key), value, table_[h]};
        return true;
    }
    int search(const string& key) const {  // -1 when not found
        for (Node* n = table_[hash(key)]; n; n = n->next)
            if (n->key == norm(key)) return n->value;
        return -1;
    }
    bool remove(const string& key) {
        int h = hash(key);
        Node* prev = nullptr;
        for (Node* n = table_[h]; n; prev = n, n = n->next) {
            if (n->key == norm(key)) {
                if (prev) prev->next = n->next; else table_[h] = n->next;
                delete n;
                return true;
            }
        }
        return false;
    }
    void clear() {
        for (int i = 0; i < TABLE_SIZE; ++i) {
            while (table_[i]) { Node* t = table_[i]; table_[i] = t->next; delete t; }
        }
    }

private:
    struct Node { string key; int value; Node* next; };
    Node* table_[TABLE_SIZE];

    static string norm(const string& s) {
        string r = s;
        for (char& c : r) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        return r;
    }
    static int hash(const string& key) {
        unsigned long h = 5381;
        for (char c : norm(key)) h = h * 33 + (unsigned char)c;
        return int(h % TABLE_SIZE);
    }
};
