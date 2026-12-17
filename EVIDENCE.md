# Engineering Evidence & Verification Report

This document provides reproducible hardware measurements, concurrency stress tests, and transparent benchmarks for **HoloCockpit-3D** on Apple Silicon (`arm64`).

## 1. Hardware Cache-Line Alignment & False Sharing (Apple Silicon)
Apple M-series processors use a **128-byte L1/L2 cache line** (`sysctl hw.cachelinesize` -> `128`), unlike standard x86_64 architectures (64 bytes). Using `alignas(64)` places `head_` and `tail_` atomic indices onto the same 128-byte cache line, triggering false sharing across cores.

* **Benchmark Tool:** `apps/cacheline_benchmark.cpp` (`500,000` one-way producer -> consumer timestamps via `std::chrono::steady_clock`)
* **Platform:** macOS on Apple Silicon (`arm64`), `clang++ -std=c++17 -O3`

| Alignment Stride | Median One-Way (`p50`) | Tail (`p99`) | Tail (`p99.9`) | Observation |
| :--- | :---: | :---: | :---: | :--- |
| `alignas(64)` | `1750 ns` | `113917 ns` | `128584 ns` | False sharing across 128B Apple cache line |
| `alignas(128)` | **`125 ns`** | **`81458 ns`** | `129542 ns` | **14x lower median latency** (cache-line isolated) |

## 2. Concurrency & Memory Model Verification (ThreadSanitizer)
To verify correctness on weakly-ordered ARM64 memory (`memory_order_acquire` / `memory_order_release`), `tests/test_spsc_concurrency.cpp` validates:
* Empty, full, and ring wrap-around boundary conditions (`Capacity = 4` & `1024`).
* Strict FIFO sequence integrity and XOR checksum verification across **1,000,000 concurrent messages** with zero drops or duplicates.
* Clean execution under **ThreadSanitizer (`-fsanitize=thread`)** with **0 data races**.

```bash
clang++ -std=c++17 -O2 -g -fsanitize=thread -pthread -Iinclude tests/test_spsc_concurrency.cpp -o build/test_spsc_tsan && ./build/test_spsc_tsan
```

## 3. Scope & Honesty Disclaimer
* **Software Simulation Only:** This repository contains a zero-dependency C++17 core engine and software preview renderer. It does not include physical holographic waveguide hardware or automotive safety certification (e.g., ISO 26262).
* **Synthetic Inputs:** Hand-tracking trajectories used in benchmarks and previews are synthetically generated to measure filter latency and jitter attenuation deterministically.
