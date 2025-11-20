#pragma once

#include <memory_resource>
#include <cstddef>
#include <iterator>
#include <utility>
#include "memory_res.h"

template <typename T>
class Forward_List {
    struct Node {
        T value;
        Node* next = nullptr;

        Node() = default;
        template<class... Args>
        Node(Args&&... args) : value(std::forward<Args>(args)...) {}
    };

public:

    class iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

        iterator(Node* n = nullptr) : node(n) {}

        reference operator*() const { return node->value; }
        pointer operator->() const { return std::addressof(node->value); }
        iterator& operator++() { node = node->next; return *this; }
        iterator operator++(int) { iterator tmp = *this; ++*this; return tmp; }
        bool operator==(const iterator& other) const { return node == other.node; }
        bool operator!=(const iterator& other) const { return !(*this == other); }

    private:
        Node* node;
    };

    using allocator_type = std::pmr::polymorphic_allocator<std::byte>;

    explicit Forward_List(std::pmr::memory_resource* mr = std::pmr::new_delete_resource())
        : resource_(mr), node_alloc_(mr) {}

    ~Forward_List() { clear(); }

    void push_front(const T& v) { emplace_front(v); }
    void push_front(T&& v) { emplace_front(std::move(v)); }

    template<class... Args>
    void emplace_front(Args&&... args) {
        Node* new_node = node_alloc_.allocate(1);
        try {
            std::construct_at(new_node, std::forward<Args>(args)...);
        } catch (...) {
            node_alloc_.deallocate(new_node, 1);
            throw;
        }
        new_node->next = head_;
        head_ = new_node;
        ++sz_;
    }

    void pop_front() {
        if (!head_) return;
        Node* old = head_;
        head_ = head_->next;
        old->value.~T();
        node_alloc_.deallocate(old, 1);
        --sz_;
    }

    T& front() { return head_->value; }
    const T& front() const { return head_->value; }

    iterator begin() { return iterator(head_); }
    iterator end()   { return iterator(); }
    iterator begin() const { return iterator(head_); }
    iterator end()   const { return iterator(); }

    bool empty() const { return head_ == nullptr; }
    std::size_t size() const { return sz_; }

    void clear() {
        while (head_) pop_front();
    }

private:
    Node* head_ = nullptr;
    std::size_t sz_ = 0;
    std::pmr::memory_resource* resource_;
    std::pmr::polymorphic_allocator<Node> node_alloc_;
};
