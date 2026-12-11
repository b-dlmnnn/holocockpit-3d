# HoloCockpit-3D: Simulated 3D Spatial HMI & Lock-Free Telemetry Prototype

**HoloCockpit-3D** is a zero-dependency **Pure C++17** simulation prototype exploring 3D spatial user interaction, speed-adaptive hand kinematics, and low-latency lock-free message passing for cockpit Human-Machine Interface (HMI) concepts.

> **Scope & Hardware Note:** This repository is a software simulation prototype using synthetic 3D hand-skeleton inputs and software-rendered 2D perspective projections (`assets/hologram_preview.png`). It does not include physical holographic waveguide hardware, optical tracking drivers, or automotive functional safety certification (ISO 26262).

---

## Simulated 3D HMI Render (Software HDR Ray/Glow Projection)

Software-rendered perspective visualization of a simulated 3D geodesic globe, navigation trajectory vector, telemetry ring, and virtual touch nodes responding to synthetic 3D hand-joint coordinates:
![Simulated 3D HMI Visualization](assets/hologram_preview.png)

---

## Technical Architecture

### 1. Spatial Kinematics & Spring-Damper Dynamics (`include/holocockpit/core/spatial_physics.hpp`)
* **Unit Quaternion Rotations:** Gimbal-lock-free 3D orientation math ($\mathbf{q} = [w, x, y, z]$).
* **Critically Damped Spring-Damper Model:** Models physical mass-spring-damper response ($\mathbf{F} = -k\mathbf{x} - c\dot{\mathbf{x}}$) for virtual control displacement and rebound.

### 2. Adaptive Hand Filtering & Gesture State Machine (`tracking/`, `interaction/`, `agent/`)
* **One-Euro Speed-Adaptive Filter:** Attenuates synthetic Gaussian hand jitter ($\sigma = 4\text{ mm}$) at low velocities while dynamically scaling cutoff frequency ($f_c = f_{c,\min} + \beta \|\dot{\mathbf{x}}\|$) during rapid motion.
* **Signed-Distance Touch & Deterministic Command Dispatch:** Computes ray-plane penetration depth on virtual 3D bounding spheres and maps discrete gesture/transcript events into structured subsystem commands via a deterministic rule table.

### 3. Lock-Free SPSC Ring Buffer & Watchdog Monitoring (`realtime/`, `sdk/`)
* **Wait-Free SPSC Queue (`lockfree_ring_buffer.hpp`):** Single-producer single-consumer ring buffer using `std::memory_order_acquire` / `std::memory_order_release` atomics with cache-line padding (`alignas(64)` / `128-byte` Apple Silicon L1 cache considerations) to prevent false sharing.
* **Runtime Health Watchdog (`safety_watchdog.hpp`):** Watchdog-style health monitoring inspired by functional safety concepts (checks input `dt` bounds, sensor timeouts, and `NaN/Inf` values; *not certified for vehicle deployment*).

---

## Micro-Benchmark (Apple Silicon ARM64, `-O3`)

Measured across 10,000 synthetic frames passed between producer and consumer threads via the lock-free SPSC queue:

| Metric | Execution Latency |
| :--- | :---: |
| **P50 (Median Frame Processing)** | `0.083 µs` |
| **P99 Tail Latency** | `0.084 µs` |
| **P99.9 Tail Latency** | `0.166 µs` |

---

## Build & Run

```bash
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j4
ctest --output-on-failure
./holocockpit_rtos_bench
```
