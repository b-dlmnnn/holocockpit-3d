#pragma once

#include "holocockpit/hologram/volumetric_hologram.hpp"
#include "holocockpit/tracking/hand_kinematics.hpp"
#include <string>

namespace holocockpit::interaction {

using namespace holocockpit::core;
using namespace holocockpit::hologram;
using namespace holocockpit::tracking;

enum class SpatialGestureType {
    NONE,
    MID_AIR_PRESS,    // Havada dugmeye dokunma
    PINCH_ZOOM,       // Iki parmakla hologrami buyutme/kucultme
    ORBIT_ROTATE      // El hareketiyle 3B kureyi cevirme
};

struct InteractionEvent {
    SpatialGestureType gesture{SpatialGestureType::NONE};
    int target_button_id{-1};
    std::string target_label;
    double value{0.0}; // Basma derinligi (mm) veya yakinlastirma olcegi (x)
};

class SpatialInteractionEngine {
public:
    InteractionEvent update(const HandSkeleton3D& hand, VolumetricHologram& holo, double dt) {
        InteractionEvent event;
        if (!hand.is_tracked) {
            holo.updatePhysics(dt, false);
            prev_pinch_dist_ = -1.0;
            return event;
        }

        // 1. Havada Dokunmatik Buton Kontrolu (Mid-Air Touch + Yaylanma Fizigi)
        for (auto& btn : holo.buttons) {
            Vec3 diff = hand.index_tip - btn.rest_pos;
            double dist_3d = diff.norm();
            double signed_depth = diff.dot(btn.normal);

            btn.is_hovered = false;
            btn.is_pressed = false;
            btn.press_depth_mm = 0.0;

            if (dist_3d <= btn.radius) {
                if (signed_depth > 0.0 && signed_depth <= 0.04) {
                    btn.is_hovered = true;
                } else if (signed_depth <= 0.0 && signed_depth >= -0.035) {
                    btn.is_pressed = true;
                    btn.press_depth_mm = std::abs(signed_depth) * 1000.0;
                    event = {SpatialGestureType::MID_AIR_PRESS, btn.id, btn.label, btn.press_depth_mm};
                }
            }
        }

        // 2. Iki Parmakla Yakinlastirma (Pinch-to-Zoom) Kontrolu
        double pinch_dist = (hand.index_tip - hand.thumb_tip).norm();
        bool grabbing = false;
        if (pinch_dist < 0.075 && event.gesture == SpatialGestureType::NONE) {
            grabbing = true;
            if (prev_pinch_dist_ > 0.0) {
                double ratio = pinch_dist / prev_pinch_dist_;
                holo.scale = std::clamp(holo.scale * ratio, 0.6, 2.2);
                event = {SpatialGestureType::PINCH_ZOOM, 0, "HOLO_GLOBE", holo.scale};
            }
            prev_pinch_dist_ = pinch_dist;
        } else {
            prev_pinch_dist_ = -1.0;
        }

        holo.updatePhysics(dt, grabbing);
        return event;
    }

private:
    double prev_pinch_dist_{-1.0};
};

} // namespace holocockpit::interaction
