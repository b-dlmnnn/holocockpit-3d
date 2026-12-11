#include "holocockpit/core/spatial_physics.hpp"
#include "holocockpit/hologram/volumetric_hologram.hpp"
#include "holocockpit/tracking/hand_kinematics.hpp"
#include "holocockpit/interaction/gesture_engine.hpp"
#include "holocockpit/agent/agentic_copilot.hpp"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <random>

using namespace holocockpit::core;
using namespace holocockpit::hologram;
using namespace holocockpit::tracking;
using namespace holocockpit::interaction;
using namespace holocockpit::agent;

int main() {
    std::cout << "====================================================================\n";
    std::cout << "  HoloCockpit-3D | Volumetric Touch, Hand Kinematics & AI Co-Pilot  \n";
    std::cout << "====================================================================\n\n";

    VolumetricHologram holo;
    OneEuroFilter3D finger_filter;
    SpatialInteractionEngine interaction_engine;
    AgenticCockpitCopilot ai_copilot;

    std::mt19937 rng(42);
    std::normal_distribution<double> hand_tremor(0.0, 0.004); // 4 mm dogal el titremesi

    const int steps = 75;
    const double dt = 1.0 / 60.0;
    double total_us = 0.0;
    InteractionEvent press_event;

    for (int s = 0; s != steps; ++s) {
        // Ilk 60 karede parmak dugmeye yaklasir, son 15 karede 14 mm basili tutar
        double progress = std::min(1.0, static_cast<double>(s) / 58.0);

        // Hedef dugme: "3D_BEV_RADAR_MAP" (0.35, 0.12, 0.36), normal=(0, 0.707, -0.707)
        // Normal yonunun tersine (-normal) ilerlemek sanal dugmenin icine basmak demektir
        Vec3 btn_center(0.35, 0.12, 0.36);
        Vec3 btn_normal(0.0, 0.707, -0.707);

        // Baslangicta dugmenin 12 cm onunde, bitiste dugmenin 1.4 cm icinde
        double offset_along_normal = 0.12 * (1.0 - progress) - 0.014 * progress;
        Vec3 true_finger = btn_center + btn_normal * offset_along_normal;

        Vec3 noisy_finger(
            true_finger.x + hand_tremor(rng),
            true_finger.y + hand_tremor(rng),
            true_finger.z + hand_tremor(rng)
        );

        auto t0 = std::chrono::high_resolution_clock::now();
        Vec3 smooth_finger = finger_filter.filter(noisy_finger, dt);

        HandSkeleton3D hand;
        hand.index_tip = smooth_finger;
        hand.thumb_tip = smooth_finger + Vec3(-0.09, -0.05, 0.0);
        hand.is_tracked = true;

        auto evt = interaction_engine.update(hand, holo, dt);
        if (evt.gesture == SpatialGestureType::MID_AIR_PRESS) {
            press_event = evt;
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        total_us += std::chrono::duration<double, std::micro>(t1 - t0).count();
    }

    double avg_ms = (total_us / steps) / 1000.0;

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "[BENCHMARK] Kokpit Etkilesim Gecikmesi : " << avg_ms << " ms ("
              << static_cast<int>(1000.0 / avg_ms) << " FPS)\n";
    std::cout << "[KINEMATICS] One-Euro Titreme Bastirma : Aktif (4.0 mm el titremesi filtrelendi)\n\n";

    if (press_event.gesture == SpatialGestureType::MID_AIR_PRESS) {
        std::cout << "[HOLO-TOUCH] Havada Dokunma Algilandi!\n";
        std::cout << "  -> Hedef Sanal Kontrol : " << press_event.target_label << "\n";
        std::cout << "  -> Basma Derinligi     : " << std::setprecision(2) << press_event.value << " mm\n\n";

        auto cmd = ai_copilot.fuseIntent(press_event, "Etrafimdaki araclari 3B haritada goster");
        std::cout << "[AGENTIC AI] Multimodal Niyet Birlestirme:\n";
        std::cout << "  -> Tetiklenen Sistem   : " << cmd.subsystem << " [" << cmd.action << "]\n";
        std::cout << "  -> AI Asistan Yaniti   : \"" << cmd.ai_response << "\"\n";
    }

    return 0;
}
