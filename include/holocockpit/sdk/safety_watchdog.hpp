#pragma once

#include "holocockpit/core/spatial_physics.hpp"
#include <cmath>
#include <cstdint>

namespace holocockpit::sdk {

using namespace holocockpit::core;

enum class SystemHealthStatus : uint8_t {
    NOMINAL = 0,
    SENSOR_TIMEOUT_FAILSAFE = 1,
    NUMERIC_ANOMALY_GUARDED = 2
};

class SafetyWatchdog {
public:
    static bool isFiniteVec3(const Vec3& v) {
        return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
    }

    SystemHealthStatus evaluateFrame(bool hand_tracked, double dt, const Vec3& index_pos) {
        if (dt <= 0.0 || dt > 0.25 || !isFiniteVec3(index_pos)) {
            return SystemHealthStatus::NUMERIC_ANOMALY_GUARDED;
        }
        if (!hand_tracked) {
            time_since_last_hand_ += dt;
            if (time_since_last_hand_ > 0.5) {
                return SystemHealthStatus::SENSOR_TIMEOUT_FAILSAFE;
            }
        } else {
            time_since_last_hand_ = 0.0;
        }
        return SystemHealthStatus::NOMINAL;
    }

private:
    double time_since_last_hand_{0.0};
};

} // namespace holocockpit::sdk
