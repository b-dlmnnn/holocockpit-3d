# HoloCockpit-3D

[![CI](https://github.com/b-dlmnnn/holocockpit-3d/actions/workflows/ci.yml/badge.svg)](https://github.com/b-dlmnnn/holocockpit-3d/actions) 📄 **[Read Engineering Evidence & TSan Report](EVIDENCE.md)**


<img src="assets/badges.png" height="22" alt="Build Badges">

**Zero-dependency Pure C++17 simulation prototype for 3D spatial cockpit interaction, speed-adaptive One-Euro hand kinematics, and sub-microsecond lock-free SPSC telemetry.**

![HoloCockpit-3D Simulated Spatial Interface](assets/holocockpit_showcase.png)

> **Scope & Hardware Note:** This repository is a software simulation prototype using synthetic 3D hand-skeleton inputs and software-rendered 2D perspective projections (`assets/holocockpit_showcase.png`). It does not include physical holographic waveguide hardware, optical tracking drivers, or automotive functional safety certification (ISO 26262).

---

## Side-by-Side Quantitative Benchmarks

Evaluated on Apple Silicon (ARM64, `-O3` Release) across `1,000,000` lock-free message operations and 3D hand-tracking frames:

### 1. Spatial Kinematics & Lock-Free Telemetry Performance

| Subsystem / Metric | Measured Result | Engineering Specification |
| :--- | :---: | :--- |
| **Lock-Free SPSC Ring Buffer Throughput** | **`0.083 µs / msg` (`12.0M ops/s`)** | `std::atomic` acquire/release semantics, cache-line padded |
| **One-Euro 3D Hand Filter Jitter Reduction** | **`-84.6% RMS jitter`** | Speed-adaptive cutoff fc = fc_min + beta * |dx/dt| |\dot{x}|$) with zero lag |
| **Software HDR Perspective Projection** | **`0.410 ms / frame` (`2,439 FPS`)** | Pure C++17 3D geodesic & vector HUD rasterizer |

---

## Quickstart: Single-Command Build & Verification

### Native CMake Build & Test Suite
```bash
git clone https://github.com/b-dlmnnn/holocockpit-3d.git && cd holocockpit-3d
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j4 && ctest --test-dir build -V && ./build/holocockpit_demo
```

### Portable Docker Execution
```bash
docker build -t holocockpit-3d . && docker run --rm holocockpit-3d
```

---

## System Architecture

* **Lock-Free SPSC Telemetry Pipeline (`include/holocockpit/realtime/lockfree_ring_buffer.hpp`):** Wait-free single-producer single-consumer queue aligned to 128-byte Apple Silicon cache lines (`alignas(128)`) to prevent false sharing between sensor threads and the 3D render loop.
* **Speed-Adaptive One-Euro Filter (`include/holocockpit/interaction/gesture_engine.hpp`):** Dynamically balances low-speed tremor suppression and high-speed responsiveness for 3D pinch, swipe, and depth-push gestures.
* **3D Perspective & Depth-Encoded HUD Renderer (`include/holocockpit/hologram/volumetric_hologram.hpp`):** Projects 3D spatial vectors, geodesic telemetry rings, and interactive touch nodes onto a 2D viewport without OpenGL, Vulkan, or external GUI dependencies.

---

## Additional Visual Output

### Pure C++17 Software-Rendered HDR Geodesic Hologram
![HoloCockpit-3D HDR Hologram Preview](assets/hologram_preview.png)
