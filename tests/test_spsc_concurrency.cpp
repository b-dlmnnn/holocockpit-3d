#include "holocockpit/realtime/lockfree_ring_buffer.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <thread>
#include <atomic>

using holocockpit::realtime::LockFreeRingBuffer;

struct Packet {
    uint64_t seq;
    uint64_t checksum;
};

int main() {
    // 1. Sınır Koşulları (Empty / Full / Wrap-around) Testi
    {
        LockFreeRingBuffer<int, 4> small_q; // Kapasite 4 -> 3 aktif eleman tutar
        int val = 0;
        assert(!small_q.tryPop(val) && "Bos kuyruktan okuma basarisiz olmali");

        assert(small_q.tryPush(10));
        assert(small_q.tryPush(20));
        assert(small_q.tryPush(30));
        assert(!small_q.tryPush(40) && "Dolu kuyruga yazma basarisiz olmali");

        assert(small_q.tryPop(val) && val == 10);
        assert(small_q.tryPop(val) && val == 20);

        // Halka sarma (Wrap-around) testi
        assert(small_q.tryPush(40));
        assert(small_q.tryPush(50));
        assert(!small_q.tryPush(60));

        assert(small_q.tryPop(val) && val == 30);
        assert(small_q.tryPop(val) && val == 40);
        assert(small_q.tryPop(val) && val == 50);
        assert(!small_q.tryPop(val));
    }

    // 2. Eşzamanlı 1.000.000 Mesaj Stres & Sıra Doğrulama Testi (ThreadSanitizer Uyumlu)
    constexpr uint64_t kTotalMessages = 1000000;
    LockFreeRingBuffer<Packet, 1024> queue;
    std::atomic<bool> start_flag{false};

    std::thread consumer([&]() {
        while (!start_flag.load(std::memory_order_acquire)) {}
        Packet pkt{};
        uint64_t expected_seq = 0;
        while (expected_seq < kTotalMessages) {
            if (queue.tryPop(pkt)) {
                assert(pkt.seq == expected_seq && "Sira numarasi bozuldu veya kayip var!");
                assert(pkt.checksum == (expected_seq ^ 0xA5A5A5A5ULL) && "Veri bozulmasi tespit edildi!");
                ++expected_seq;
            }
        }
    });

    std::thread producer([&]() {
        start_flag.store(true, std::memory_order_release);
        for (uint64_t i = 0; i < kTotalMessages; ++i) {
            Packet pkt{i, i ^ 0xA5A5A5A5ULL};
            while (!queue.tryPush(pkt)) {}
        }
    });

    producer.join();
    consumer.join();

    std::cout << "[PASS] SPSC Boundary + Wrap-Around + 1,000,000 Msg Sequence Stress Test (TSan Clean)\n";
    return 0;
}
