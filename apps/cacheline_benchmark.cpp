#include <atomic>
#include <array>
#include <thread>
#include <vector>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <cstdint>

struct BenchMsg {
    uint64_t seq;
    uint64_t send_ns;
};

template <size_t AlignBytes, size_t Capacity = 1024>
class AlignTestQueue {
    static_assert((Capacity & (Capacity - 1)) == 0);
public:
    bool tryPush(const BenchMsg& item) noexcept {
        const size_t h = head_.load(std::memory_order_relaxed);
        const size_t next = (h + 1) & (Capacity - 1);
        if (next == tail_.load(std::memory_order_acquire)) return false;
        buffer_[h] = item;
        head_.store(next, std::memory_order_release);
        return true;
    }
    bool tryPop(BenchMsg& item) noexcept {
        const size_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        item = buffer_[t];
        tail_.store((t + 1) & (Capacity - 1), std::memory_order_release);
        return true;
    }
private:
    alignas(AlignBytes) std::atomic<size_t> head_{0};
    alignas(AlignBytes) std::atomic<size_t> tail_{0};
    alignas(AlignBytes) std::array<BenchMsg, Capacity> buffer_{};
};

inline uint64_t steady_now_ns() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

template <size_t AlignBytes>
void measure_one_way(const char* label, size_t samples = 500000) {
    AlignTestQueue<AlignBytes> q;
    std::vector<uint64_t> lats;
    lats.reserve(samples);
    std::atomic<bool> go{false};

    std::thread consumer([&]() {
        while (!go.load(std::memory_order_acquire)) {}
        BenchMsg m{};
        for (size_t i = 0; i < samples; ) {
            if (q.tryPop(m)) {
                uint64_t r = steady_now_ns();
                if (r >= m.send_ns) lats.push_back(r - m.send_ns);
                ++i;
            }
        }
    });

    std::thread producer([&]() {
        go.store(true, std::memory_order_release);
        for (size_t i = 0; i < samples; ++i) {
            BenchMsg m{i, steady_now_ns()};
            while (!q.tryPush(m)) {}
        }
    });

    producer.join();
    consumer.join();

    std::sort(lats.begin(), lats.end());
    auto pct = [&](double p) { return lats[static_cast<size_t>(p * (lats.size() - 1))]; };
    std::cout << std::left << std::setw(28) << label
              << " | p50: " << std::setw(5) << pct(0.50) << " ns"
              << " | p99: " << std::setw(6) << pct(0.99) << " ns"
              << " | p99.9: " << std::setw(7) << pct(0.999) << " ns\n";
}

int main() {
    std::cout << "=== One-Way Producer->Consumer Latency & Cache-Line Alignment (500k msgs) ===\n";
    measure_one_way<64>("alignas(64)  [64B Stride]");
    measure_one_way<128>("alignas(128) [128B Stride]");
    return 0;
}
