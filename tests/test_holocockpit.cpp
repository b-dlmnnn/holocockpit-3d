#include "holocockpit/core/spatial_physics.hpp"
#include "holocockpit/hologram/volumetric_hologram.hpp"
#include "holocockpit/tracking/hand_kinematics.hpp"
#include "holocockpit/interaction/gesture_engine.hpp"
#include "holocockpit/agent/agentic_copilot.hpp"
#include <iostream>
#include <cmath>
#include <cassert>

using namespace holocockpit::core;
using namespace holocockpit::hologram;
using namespace holocockpit::tracking;
using namespace holocockpit::interaction;
using namespace holocockpit::agent;

void testQuaternionRotation() {
    Vec3 v(1.0, 0.0, 0.0);
    Quaternion q = Quaternion::fromAxisAngle({0.0, 0.0, 1.0}, M_PI * 0.5); // Z ekseninde 90 derece
    Vec3 r = q.rotate(v);
    assert(std::abs(r.x - 0.0) < 1e-9);
    assert(std::abs(r.y - 1.0) < 1e-9);
    std::cout << "[PASS] Test 1: Birim Quaternion 3B Rotasyon Korunumu\n";
}

void testSpringDamperConvergence() {
    SpringDamper3D spring;
    spring.position = {0.0, 0.0, 0.0};
    Vec3 target(0.0, 0.0, 1.0);
    for (int i = 0; i != 120; ++i) spring.step(target, 1.0 / 60.0);
    assert((spring.position - target).norm() < 1e-3);
    std::cout << "[PASS] Test 2: Kritik Sonumlu Yay-Sonumleyici Yakinsama\n";
}

void testMidAirTouchAndAgentIntent() {
    VolumetricHologram holo;
    SpatialInteractionEngine engine;
    AgenticCockpitCopilot copilot;

    HandSkeleton3D hand;
    hand.is_tracked = true;
    // "SUBLUX_NIGHT_VIS" dugmesi (0.48, 0.12, 0.36) uzerine 10 mm dokunus
    Vec3 btn_pos(0.48, 0.12, 0.36);
    Vec3 btn_norm(0.0, 0.707, -0.707);
    hand.index_tip = btn_pos - btn_norm * 0.010;
    hand.thumb_tip = hand.index_tip + Vec3(-0.10, 0.0, 0.0);

    auto evt = engine.update(hand, holo, 1.0 / 60.0);
    assert(evt.gesture == SpatialGestureType::MID_AIR_PRESS);
    assert(evt.target_label == "SUBLUX_NIGHT_VIS");

    auto cmd = copilot.fuseIntent(evt, "");
    assert(cmd.subsystem == "SPATIOFUSE_PERCEPTION");
    std::cout << "[PASS] Test 3: Havada Dokunma & Ajan Yapay Zeka Niyet Birlestirme\n";
}

int main() {
    std::cout << "=== HoloCockpit-3D Birim Test Paketi Baslatildi ===\n";
    testQuaternionRotation();
    testSpringDamperConvergence();
    testMidAirTouchAndAgentIntent();
    std::cout << "=== TUM TESTLER BASARIYLA GECTI (3/3) ===\n";
    return 0;
}
