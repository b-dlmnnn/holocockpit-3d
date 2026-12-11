#pragma once

#include "holocockpit/core/spatial_physics.hpp"
#include <cmath>
#include <array>

namespace holocockpit::tracking {

using namespace holocockpit::core;

// Havada el titremesini (micro-jitter) engelleyen 3B One-Euro Adaptif Hiz-Duyarli Filtre
class OneEuroFilter3D {
public:
    double min_cutoff{1.2}; // Yavas harekette titreme bastirma frekansi (Hz)
    double beta{0.05};      // Hizli harekette gecikmeyi sifirlayan hiz katsayisi
    double d_cutoff{1.0};

    Vec3 filter(const Vec3& raw_pos, double dt) {
        if (!initialized_) {
            prev_raw_ = raw_pos;
            prev_filtered_ = raw_pos;
            initialized_ = true;
            return raw_pos;
        }
        dt = std::max(1e-4, dt);
        Vec3 dx = (raw_pos - prev_raw_) * (1.0 / dt);
        double alpha_d = computeAlpha(d_cutoff, dt);
        deriv_ = deriv_ + (dx - deriv_) * alpha_d;

        double speed = deriv_.norm();
        double cutoff = min_cutoff + beta * speed;
        double alpha = computeAlpha(cutoff, dt);

        Vec3 filtered = prev_filtered_ + (raw_pos - prev_filtered_) * alpha;
        prev_raw_ = raw_pos;
        prev_filtered_ = filtered;
        return filtered;
    }

    Vec3 velocity() const { return deriv_; }

private:
    bool initialized_{false};
    Vec3 prev_raw_{};
    Vec3 prev_filtered_{};
    Vec3 deriv_{};

    static double computeAlpha(double cutoff, double dt) {
        double tau = 1.0 / (2.0 * M_PI * cutoff);
        return 1.0 / (1.0 + tau / dt);
    }
};

// 21 Eklemli El Iskeleti Ozeti (Bilek, Basparmak Ucu, Isaret Parmagi Ucu, Avuc Ici)
struct HandSkeleton3D {
    Vec3 wrist;
    Vec3 palm_center;
    Vec3 thumb_tip;
    Vec3 index_tip;
    Vec3 middle_tip;
    bool is_tracked{false};
};

} // namespace holocockpit::tracking
