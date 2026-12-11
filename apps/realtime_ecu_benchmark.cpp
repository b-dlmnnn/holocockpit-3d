#include "holocockpit/realtime/lockfree_ring_buffer.hpp"
#include "holocockpit/sdk/holocockpit_c_api.h"
#include <iostream>
#include <iomanip>
#include <thread>
#include <vector>
#include <algorithm>
#include <chrono>

using namespace holocockpit::realtime;

int main() {
    std::cout << "====================================================================\n";
    std::cout << "  HoloCockpit-3D | ASIL-D Lock-Free RTOS & P99.9 Latency Benchmark  \n";
    std::cout << "====================================================================\n\n";

    constexpr size_t NUM_SAMPLES = 10000;
    LockFreeRingBuffer<HoloSensorFrameC, 1024> sensor_bus;
    std::vector<double> latencies_ns;
    latencies_ns.reserve(NUM_SAMPLES);

    HoloEngineHandle* engine = holo_sdk_create();
    std::atomic<bool> producer_done{false};

    std::thread sensor_thread([&]() {
        for (size_t i = 0; i != NUM_SAMPLES; ++i) {
            HoloSensorFrameC frame{};
            frame.is_tracked = 1;
            frame.dt_sec = 0.0083;
            frame.index_tip[0] = 0.35;
            frame.index_tip[1] = 0.12;
            frame.index_tip[2] = 0.365;
            while (!sensor_bus.tryPush(frame)) {
                std::this_thread::yield();
            }
        }
        producer_done.store(true, std::memory_order_release);
    });

    std::thread cockpit_thread([&]() {
        HoloSensorFrameC rx_frame{};
        while (latencies_ns.size() != NUM_SAMPLES) {
            if (sensor_bus.tryPop(rx_frame)) {
                auto t0 = std::chrono::high_resolution_clock::now();
                volatile auto cmd = holo_sdk_process_frame(engine, &rx_frame, nullptr);
                (void)cmd;
                auto t1 = std::chrono::high_resolution_clock::now();
                double ns = std::chrono::duration<double, std::nano>(t1 - t0).count();
                latencies_ns.push_back(ns);
            } else if (producer_done.load(std::memory_order_acquire)) {
                break;
            }
        }
    });

    sensor_thread.join();
    cockpit_thread.join();
    holo_sdk_destroy(engine);

    std::sort(latencies_ns.begin(), latencies_ns.end());
    double p50_us  = latencies_ns[NUM_SAMPLES * 50 / 100] / 1000.0;
    double p99_us  = latencies_ns[NUM_SAMPLES * 99 / 100] / 1000.0;
    double p999_us = latencies_ns[NUM_SAMPLES * 999 / 1000] / 1000.0;

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "[RTOS BUS]   Lock-Free SPSC Ring Buffer (64-Byte Cache Isolated) : AKTIF\n";
    std::cout << "[LATENCY]    P50 (Medyan) Gecikme : " << p50_us  << " mikrosaniye (us)\n";
    std::cout << "[LATENCY]    P99 Kuyruk Gecikmesi : " << p99_us  << " mikrosaniye (us)\n";
    std::cout << "[LATENCY]    P99.9 Worst-Case     : " << p999_us << " mikrosaniye (us)\n";
    return 0;
}
