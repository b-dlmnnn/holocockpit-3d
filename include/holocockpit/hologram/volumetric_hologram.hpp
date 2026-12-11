#pragma once

#include "holocockpit/core/spatial_physics.hpp"
#include <vector>
#include <string>
#include <cmath>

namespace holocockpit::hologram {

using namespace holocockpit::core;

struct HoloVoxel {
    Vec3 local_pos;
    uint8_t r{0}, g{220}, b{255};
    double intensity{1.0};
    int layer_id{0};
};

struct HoloButton3D {
    int id{0};
    std::string label;
    Vec3 rest_pos;
    SpringDamper3D physics;
    Vec3 normal{0.0, 0.707, -0.707};
    double radius{0.065};
    bool is_hovered{false};
    bool is_pressed{false};
    double press_depth_mm{0.0};
};

class VolumetricHologram {
public:
    Vec3 cabin_anchor{0.35, 0.18, 0.42};
    Quaternion orientation{};
    double scale{1.0};
    std::vector<HoloVoxel> voxels;
    std::vector<HoloButton3D> buttons;

    VolumetricHologram() {
        build3DHologramGeometry();
        buildFloatingControls();
    }

    void build3DHologramGeometry() {
        voxels.clear();
        const double sphere_radius = 0.11;

        for (int lat = -6; lat != 7; ++lat) {
            double phi = (lat / 6.0) * (M_PI * 0.45);
            double r_ring = sphere_radius * std::cos(phi);
            double y = sphere_radius * std::sin(phi);

            for (int lon = 0; lon != 36; ++lon) {
                double theta = (lon / 36.0) * 2.0 * M_PI;
                double x = r_ring * std::cos(theta);
                double z = r_ring * std::sin(theta);
                voxels.push_back({{x, y, z}, 0, 210, 255, 0.85, 0});
            }
        }

        const double ring_radius = 0.165;
        for (int i = 0; i != 72; ++i) {
            double theta = (i / 72.0) * 2.0 * M_PI;
            double x = ring_radius * std::cos(theta);
            double z = ring_radius * std::sin(theta);
            if (i % 6 == 0) {
                voxels.push_back({{x, 0.0, z}, 255, 190, 0, 1.0, 1});
            } else {
                voxels.push_back({{x, 0.0, z}, 0, 255, 160, 0.65, 1});
            }
        }
    }

    void buildFloatingControls() {
        buttons.clear();
        auto addBtn = [&](int id, const std::string& name, const Vec3& pos) {
            HoloButton3D btn;
            btn.id = id;
            btn.label = name;
            btn.rest_pos = pos;
            btn.physics.position = pos;
            buttons.push_back(btn);
        };

        addBtn(1, "AI_VOICE_COPILOT", {0.22, 0.12, 0.36});
        addBtn(2, "3D_BEV_RADAR_MAP", {0.35, 0.12, 0.36});
        addBtn(3, "SUBLUX_NIGHT_VIS", {0.48, 0.12, 0.36});
    }

    Vec3 transformVoxelToCabin(const HoloVoxel& v) const {
        Vec3 scaled = v.local_pos * scale;
        Vec3 rotated = orientation.rotate(scaled);
        return cabin_anchor + rotated;
    }

    void updatePhysics(double dt, bool user_grabbing) {
        if (!user_grabbing) {
            Quaternion idle_spin = Quaternion::fromAxisAngle({0.0, 1.0, 0.0}, 0.35 * dt);
            orientation = (idle_spin * orientation).normalized();
        }
        for (auto& btn : buttons) {
            Vec3 target = btn.is_pressed ? (btn.rest_pos - btn.normal * 0.015) : btn.rest_pos;
            btn.physics.step(target, dt);
        }
    }
};

} // namespace holocockpit::hologram
