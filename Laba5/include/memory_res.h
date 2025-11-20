#pragma once

#include <memory_resource>
#include <list>
#include <cstddef>
#include <cstdint>
#include <new>
#include <iostream>
#include <algorithm>
#include <bit>

class Fixed_Mem_Resource : public std::pmr::memory_resource {
public:
    explicit Fixed_Mem_Resource(std::size_t total_bytes) {
        total_size_ = align_up(total_bytes, alignof(std::max_align_t));
        buffer_ = static_cast<std::byte*>(::operator new(total_size_));
        base_addr_ = reinterpret_cast<std::uintptr_t>(buffer_);

        free_segments_.push_back({0, total_size_});
    }

    ~Fixed_Mem_Resource() override {
        if (!allocated_.empty()) {
            std::cerr << "LEAKED" << allocated_.size() << " allocs\n";
        }
        ::operator delete(buffer_);
    }

    Fixed_Mem_Resource(const Fixed_Mem_Resource&) = delete;
    Fixed_Mem_Resource& operator=(const Fixed_Mem_Resource&) = delete;

private:
    struct Segment { std::size_t offset; std::size_t size; };
    struct AllocRec { void* ptr; std::size_t requested_bytes; std::size_t offset; };

    static constexpr std::size_t align_up(std::size_t n, std::size_t a) noexcept {
        return (n + a - 1) & ~(a - 1);
    }
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
    if (bytes == 0) bytes = 1;
    alignment = std::max(alignment, alignof(std::max_align_t));

    for (auto it = free_segments_.begin(); it != free_segments_.end(); ++it) {
        std::uintptr_t seg_addr = base_addr_ + it->offset;
        std::uintptr_t aligned = (seg_addr + alignment - 1) & ~(alignment - 1);
        std::size_t padding = aligned - seg_addr;

        if (padding + bytes <= it->size) {
            std::size_t result_offset = it->offset + padding;
            void* result = reinterpret_cast<void*>(base_addr_ + result_offset);
            allocated_.push_back({result, bytes, result_offset});
            std::size_t consumed = padding + bytes;
            if (consumed == it->size) {
                free_segments_.erase(it);
            } else {
                it->offset += consumed;
                it->size -= consumed;
            }
            return result;
        }
    }
    throw std::bad_alloc();
}

    void do_deallocate(void* p, std::size_t, std::size_t) noexcept override {
        if (!p) return;

        auto it = std::find_if(allocated_.begin(), allocated_.end(),
                               [p](const AllocRec& r) { return r.ptr == p; });

        if (it == allocated_.end()) {
            std::cerr << "unknown pointer " << p << "\n";
            return;
        }

        Segment freed{ it->offset, it->requested_bytes };
        allocated_.erase(it);

        auto pos = std::lower_bound(free_segments_.begin(), free_segments_.end(), freed.offset,
                                    [](const Segment& s, std::size_t off) { return s.offset < off; });

        pos = free_segments_.insert(pos, freed);

        if (pos != free_segments_.begin()) {
            auto prev = std::prev(pos);
            if (prev->offset + prev->size == pos->offset) {
                prev->size += pos->size;
                pos = free_segments_.erase(pos);
            }
        }

        if (pos != free_segments_.end()) {
            auto next = std::next(pos);
            if (next != free_segments_.end() && pos->offset + pos->size == next->offset) {
                pos->size += next->size;
                free_segments_.erase(next);
            }
        }
    }


    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }

private:
    std::byte* buffer_ = nullptr;
    std::uintptr_t base_addr_ = 0;
    std::size_t total_size_ = 0;

    std::list<Segment> free_segments_;
    std::list<AllocRec> allocated_;
};