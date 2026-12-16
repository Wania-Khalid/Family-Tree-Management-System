// =====================================================================
//  DataStructures.h
//  Hand-written data structures used by the Family Tree Management System.
//  No STL containers are used here, so every structure is implemented
//  from scratch with node classes, as required by the CS-222 project.
//
//  Contents
//   1. SinglyLinkedList<T>    - children list, master person list, hash buckets
//   2. DoublyLinkedList<T>    - activity log and profile browsing history
//   3. CircularLinkedList<T>  - family-gathering host rotation
//   4. ArrayStack<T>          - iterative DFS (descendant listing)
//   5. LinkedStack<T>         - undo stack
//   6. ArrayQueue<T>          - BFS / generation-wise (level order) traversal
//   7. LinkedQueue<T>         - pending membership requests (FIFO)
//   8. HashMap<K,V>           - id -> person, name -> ids, username -> user
// =====================================================================
#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

#include <string>
#include <stdexcept>

// ---------------------------------------------------------------------
// 1. Singly linked list
// ---------------------------------------------------------------------
template <typename T>
struct SNode {
    T data;
    SNode* next;
    SNode(const T& d) : data(d), next(nullptr) {}
};

template <typename T>
class SinglyLinkedList {
    SNode<T>* head_;
    SNode<T>* tail_;
    int size_;

public:
    SinglyLinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}
    ~SinglyLinkedList() { clear(); }

    SinglyLinkedList(const SinglyLinkedList& o) : head_(nullptr), tail_(nullptr), size_(0) {
        for (SNode<T>* n = o.head_; n; n = n->next) pushBack(n->data);
    }
    SinglyLinkedList& operator=(const SinglyLinkedList& o) {
        if (this != &o) {
            clear();
            for (SNode<T>* n = o.head_; n; n = n->next) pushBack(n->data);
        }
        return *this;
    }

    // O(1)
    void pushBack(const T& v) {
        SNode<T>* n = new SNode<T>(v);
        if (!head_) head_ = tail_ = n;
        else { tail_->next = n; tail_ = n; }
        size_++;
    }
    // O(1)
    void pushFront(const T& v) {
        SNode<T>* n = new SNode<T>(v);
        n->next = head_;
        head_ = n;
        if (!tail_) tail_ = n;
        size_++;
    }
    // O(n) - removes first occurrence
    bool remove(const T& v) {
        SNode<T>* prev = nullptr;
        SNode<T>* cur = head_;
        while (cur) {
            if (cur->data == v) {
                if (prev) prev->next = cur->next; else head_ = cur->next;
                if (cur == tail_) tail_ = prev;
                delete cur;
                size_--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }
    // O(n)
    bool contains(const T& v) const {
        for (SNode<T>* n = head_; n; n = n->next)
            if (n->data == v) return true;
        return false;
    }
    void clear() {
        while (head_) {
            SNode<T>* t = head_;
            head_ = head_->next;
            delete t;
        }
        tail_ = nullptr;
        size_ = 0;
    }
    SNode<T>* head() const { return head_; }
    int size() const { return size_; }
    bool empty() const { return size_ == 0; }
};

// ---------------------------------------------------------------------
// 2. Doubly linked list (with a movable cursor for back/forward browsing)
// ---------------------------------------------------------------------
template <typename T>
struct DNode {
    T data;
    DNode* prev;
    DNode* next;
    DNode(const T& d) : data(d), prev(nullptr), next(nullptr) {}
};

template <typename T>
class DoublyLinkedList {
    DNode<T>* head_;
    DNode<T>* tail_;
    DNode<T>* cursor_;
    int size_;

public:
    DoublyLinkedList() : head_(nullptr), tail_(nullptr), cursor_(nullptr), size_(0) {}
    ~DoublyLinkedList() { clear(); }
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    // O(1)
    void pushBack(const T& v) {
        DNode<T>* n = new DNode<T>(v);
        if (!tail_) head_ = tail_ = n;
        else { tail_->next = n; n->prev = tail_; tail_ = n; }
        cursor_ = n;
        size_++;
    }
    // O(1)
    void popFront() {
        if (!head_) return;
        DNode<T>* t = head_;
        head_ = head_->next;
        if (head_) head_->prev = nullptr; else tail_ = nullptr;
        if (cursor_ == t) cursor_ = head_;
        delete t;
        size_--;
    }
    // Browser-style visit: drops everything after the cursor, then appends. O(k)
    void visit(const T& v) {
        if (cursor_) {
            DNode<T>* n = cursor_->next;
            while (n) {
                DNode<T>* t = n;
                n = n->next;
                delete t;
                size_--;
            }
            cursor_->next = nullptr;
            tail_ = cursor_;
        }
        pushBack(v);
    }
    bool back()    { if (cursor_ && cursor_->prev) { cursor_ = cursor_->prev; return true; } return false; }
    bool forward() { if (cursor_ && cursor_->next) { cursor_ = cursor_->next; return true; } return false; }
    bool hasCurrent() const { return cursor_ != nullptr; }
    const T& current() const { return cursor_->data; }

    void clear() {
        while (head_) {
            DNode<T>* t = head_;
            head_ = head_->next;
            delete t;
        }
        tail_ = cursor_ = nullptr;
        size_ = 0;
    }
    DNode<T>* head() const { return head_; }
    DNode<T>* tail() const { return tail_; }
    int size() const { return size_; }
};

// ---------------------------------------------------------------------
// 3. Circular singly linked list (round-robin rotation)
// ---------------------------------------------------------------------
template <typename T>
class CircularLinkedList {
    SNode<T>* last_;     // last_->next is the first node
    SNode<T>* current_;
    int size_;

public:
    CircularLinkedList() : last_(nullptr), current_(nullptr), size_(0) {}
    ~CircularLinkedList() { clear(); }
    CircularLinkedList(const CircularLinkedList&) = delete;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;

    // O(1) insert at end
    void insert(const T& v) {
        SNode<T>* n = new SNode<T>(v);
        if (!last_) { n->next = n; last_ = n; current_ = n; }
        else { n->next = last_->next; last_->next = n; last_ = n; }
        size_++;
    }
    // O(n)
    bool remove(const T& v) {
        if (!last_) return false;
        SNode<T>* prev = last_;
        SNode<T>* cur = last_->next;
        for (int i = 0; i < size_; i++) {
            if (cur->data == v) {
                if (size_ == 1) { delete cur; last_ = current_ = nullptr; size_ = 0; return true; }
                prev->next = cur->next;
                if (cur == last_) last_ = prev;
                if (cur == current_) current_ = cur->next;
                delete cur;
                size_--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }
    // O(1) move to next element, wrapping around
    void rotate() { if (current_) current_ = current_->next; }
    bool empty() const { return size_ == 0; }
    int size() const { return size_; }
    const T& current() const { return current_->data; }
    SNode<T>* currentNode() const { return current_; }
    void clear() {
        if (!last_) return;
        SNode<T>* cur = last_->next;
        for (int i = 0; i < size_; i++) {
            SNode<T>* t = cur;
            cur = cur->next;
            delete t;
        }
        last_ = current_ = nullptr;
        size_ = 0;
    }
};

// ---------------------------------------------------------------------
// 4. Stack using a dynamic array
// ---------------------------------------------------------------------
template <typename T>
class ArrayStack {
    T* arr_;
    int top_;
    int cap_;
    void grow() {
        cap_ *= 2;
        T* n = new T[cap_];
        for (int i = 0; i <= top_; i++) n[i] = arr_[i];
        delete[] arr_;
        arr_ = n;
    }

public:
    ArrayStack(int cap = 16) : arr_(new T[cap]), top_(-1), cap_(cap) {}
    ~ArrayStack() { delete[] arr_; }
    ArrayStack(const ArrayStack&) = delete;
    ArrayStack& operator=(const ArrayStack&) = delete;

    void push(const T& v) { if (top_ + 1 == cap_) grow(); arr_[++top_] = v; } // amortised O(1)
    T pop() { if (top_ < 0) throw std::runtime_error("stack empty"); return arr_[top_--]; }  // O(1)
    const T& peek() const { return arr_[top_]; }
    bool empty() const { return top_ < 0; }
    int size() const { return top_ + 1; }
};

// ---------------------------------------------------------------------
// 5. Stack using a linked list
// ---------------------------------------------------------------------
template <typename T>
class LinkedStack {
    SNode<T>* top_;
    int size_;

public:
    LinkedStack() : top_(nullptr), size_(0) {}
    ~LinkedStack() { clear(); }
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    void push(const T& v) { SNode<T>* n = new SNode<T>(v); n->next = top_; top_ = n; size_++; } // O(1)
    T pop() {                                                                                     // O(1)
        if (!top_) throw std::runtime_error("stack empty");
        SNode<T>* t = top_;
        T v = t->data;
        top_ = top_->next;
        delete t;
        size_--;
        return v;
    }
    bool empty() const { return top_ == nullptr; }
    int size() const { return size_; }
    void clear() { while (top_) { SNode<T>* t = top_; top_ = top_->next; delete t; } size_ = 0; }
};

// ---------------------------------------------------------------------
// 6. Queue using a circular dynamic array
// ---------------------------------------------------------------------
template <typename T>
class ArrayQueue {
    T* arr_;
    int front_, count_, cap_;
    void grow() {
        T* n = new T[cap_ * 2];
        for (int i = 0; i < count_; i++) n[i] = arr_[(front_ + i) % cap_];
        delete[] arr_;
        arr_ = n;
        front_ = 0;
        cap_ *= 2;
    }

public:
    ArrayQueue(int cap = 16) : arr_(new T[cap]), front_(0), count_(0), cap_(cap) {}
    ~ArrayQueue() { delete[] arr_; }
    ArrayQueue(const ArrayQueue&) = delete;
    ArrayQueue& operator=(const ArrayQueue&) = delete;

    void enqueue(const T& v) { if (count_ == cap_) grow(); arr_[(front_ + count_) % cap_] = v; count_++; } // amortised O(1)
    T dequeue() {                                                                                           // O(1)
        if (count_ == 0) throw std::runtime_error("queue empty");
        T v = arr_[front_];
        front_ = (front_ + 1) % cap_;
        count_--;
        return v;
    }
    bool empty() const { return count_ == 0; }
    int size() const { return count_; }
};

// ---------------------------------------------------------------------
// 7. Queue using a linked list
// ---------------------------------------------------------------------
template <typename T>
class LinkedQueue {
    SNode<T>* front_;
    SNode<T>* rear_;
    int size_;

public:
    LinkedQueue() : front_(nullptr), rear_(nullptr), size_(0) {}
    ~LinkedQueue() { clear(); }
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    void enqueue(const T& v) {                       // O(1)
        SNode<T>* n = new SNode<T>(v);
        if (!rear_) front_ = rear_ = n;
        else { rear_->next = n; rear_ = n; }
        size_++;
    }
    T dequeue() {                                    // O(1)
        if (!front_) throw std::runtime_error("queue empty");
        SNode<T>* t = front_;
        T v = t->data;
        front_ = front_->next;
        if (!front_) rear_ = nullptr;
        delete t;
        size_--;
        return v;
    }
    const T& peek() const { return front_->data; }
    SNode<T>* frontNode() const { return front_; }
    bool empty() const { return size_ == 0; }
    int size() const { return size_; }
    void clear() { while (front_) { SNode<T>* t = front_; front_ = front_->next; delete t; } rear_ = nullptr; size_ = 0; }
};

// ---------------------------------------------------------------------
// 8. Hash map with separate chaining (array of singly linked buckets)
// ---------------------------------------------------------------------
inline unsigned long hashKey(int k) {
    unsigned long x = (unsigned long)k;
    x = ((x >> 16) ^ x) * 0x45d9f3bUL;
    return (x >> 16) ^ x;
}
inline unsigned long hashKey(const std::string& s) {   // djb2 string hash
    unsigned long h = 5381;
    for (char c : s) h = ((h << 5) + h) + (unsigned char)c;
    return h;
}

template <typename K, typename V>
struct HashEntry {
    K key;
    V value;
    HashEntry* next;
    HashEntry(const K& k, const V& v) : key(k), value(v), next(nullptr) {}
};

template <typename K, typename V>
class HashMap {
    HashEntry<K, V>** buckets_;
    int cap_;
    int size_;

    int index(const K& k) const { return (int)(hashKey(k) % (unsigned long)cap_); }
    void rehash() {                                  // O(n), keeps load factor <= 0.75
        int oldCap = cap_;
        HashEntry<K, V>** old = buckets_;
        cap_ = cap_ * 2 + 1;
        buckets_ = new HashEntry<K, V>*[cap_]();
        for (int i = 0; i < oldCap; i++) {
            HashEntry<K, V>* e = old[i];
            while (e) {
                HashEntry<K, V>* nx = e->next;
                int idx = index(e->key);
                e->next = buckets_[idx];
                buckets_[idx] = e;
                e = nx;
            }
        }
        delete[] old;
    }

public:
    HashMap(int cap = 31) : buckets_(new HashEntry<K, V>*[cap]()), cap_(cap), size_(0) {}
    ~HashMap() { clear(); delete[] buckets_; }
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    // average O(1)
    void put(const K& k, const V& v) {
        int idx = index(k);
        for (HashEntry<K, V>* e = buckets_[idx]; e; e = e->next)
            if (e->key == k) { e->value = v; return; }
        HashEntry<K, V>* n = new HashEntry<K, V>(k, v);
        n->next = buckets_[idx];
        buckets_[idx] = n;
        size_++;
        if (size_ * 4 > cap_ * 3) rehash();
    }
    // average O(1); returns nullptr if missing
    V* get(const K& k) const {
        for (HashEntry<K, V>* e = buckets_[index(k)]; e; e = e->next)
            if (e->key == k) return &e->value;
        return nullptr;
    }
    bool contains(const K& k) const { return get(k) != nullptr; }
    // average O(1)
    bool remove(const K& k) {
        int idx = index(k);
        HashEntry<K, V>* prev = nullptr;
        for (HashEntry<K, V>* e = buckets_[idx]; e; prev = e, e = e->next) {
            if (e->key == k) {
                if (prev) prev->next = e->next; else buckets_[idx] = e->next;
                delete e;
                size_--;
                return true;
            }
        }
        return false;
    }
    // Visit every entry: fn(key, value). O(n + capacity)
    template <typename F>
    void forEach(F fn) const {
        for (int i = 0; i < cap_; i++)
            for (HashEntry<K, V>* e = buckets_[i]; e; e = e->next) fn(e->key, e->value);
    }
    void clear() {
        for (int i = 0; i < cap_; i++) {
            HashEntry<K, V>* e = buckets_[i];
            while (e) { HashEntry<K, V>* t = e; e = e->next; delete t; }
            buckets_[i] = nullptr;
        }
        size_ = 0;
    }
    int size() const { return size_; }
    int capacity() const { return cap_; }
};

#endif
