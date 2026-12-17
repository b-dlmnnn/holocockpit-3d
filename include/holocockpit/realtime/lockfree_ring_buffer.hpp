#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace holocockpit::realtime {

template <typename T, size_t Capacity>
class LockFreeRingBuffer {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of 2");

public:
    bool tryPush(const T& item) noexcept {
        const size_t head = head_.load(std::memory_order_relaxed);
        const size_t next_head = (head + 1) & (Capacity - 1);
        if (next_head == tail_.load(std::memory_order_acquire)) {
            return false;
        }
        buffer_[head] = item;
        head_.store(next_head, std::memory_order_release);
        return true;
    }

    bool tryPop(T& out_item) noexcept {
        const size_t tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_.load(std::memory_order_acquire)) {
            return false;
        }
        out_item = buffer_[tail];
        tail_.store((tail + 1) & (Capacity - 1), std::memory_order_release);
        return true;
    }

private:
    alignas(128) std::atomic<size_t> head_{0};
    alignas(128) std::atomic<size_t> tail_{0};
    alignas(128) std::array<T, Capacity> buffer_{};
};

} // namespace holocockpit::realtime
