#include "holocockpit/sdk/holocockpit_c_api.h"
#include "holocockpit/sdk/safety_watchdog.hpp"
#include "holocockpit/hologram/volumetric_hologram.hpp"
#include "holocockpit/tracking/hand_kinematics.hpp"
#include "holocockpit/interaction/gesture_engine.hpp"
#include "holocockpit/agent/agentic_copilot.hpp"
#include <cstring>
#include <new>

using namespace holocockpit::core;
using namespace holocockpit::hologram;
using namespace holocockpit::tracking;
using namespace holocockpit::interaction;
using namespace holocockpit::agent;
using namespace holocockpit::sdk;

struct HoloEngineHandle {
    VolumetricHologram holo;
    OneEuroFilter3D filter;
    SpatialInteractionEngine interaction;
    AgenticCockpitCopilot copilot;
    SafetyWatchdog watchdog;
};

extern "C" {

HoloEngineHandle* holo_sdk_create(void) {
    return new (std::nothrow) HoloEngineHandle();
}

void holo_sdk_destroy(HoloEngineHandle* handle) {
    delete handle;
}

HoloCommandPacketC holo_sdk_process_frame(
    HoloEngineHandle* handle,
    const HoloSensorFrameC* frame,
    const char* voice_transcript
) {
    HoloCommandPacketC packet{};
    if (!handle || !frame) {
        packet.health_status = static_cast<uint8_t>(SystemHealthStatus::NUMERIC_ANOMALY_GUARDED);
        return packet;
    }

    Vec3 raw_index(frame->index_tip[0], frame->index_tip[1], frame->index_tip[2]);
    Vec3 raw_thumb(frame->thumb_tip[0], frame->thumb_tip[1], frame->thumb_tip[2]);
    Vec3 raw_wrist(frame->wrist[0], frame->wrist[1], frame->wrist[2]);

    SystemHealthStatus health = handle->watchdog.evaluateFrame(frame->is_tracked != 0, frame->dt_sec, raw_index);
    packet.health_status = static_cast<uint8_t>(health);
    if (health == SystemHealthStatus::NUMERIC_ANOMALY_GUARDED) {
        std::strncpy(packet.action_code, "FAILSAFE_HOLD", sizeof(packet.action_code) - 1);
        return packet;
    }

    HandSkeleton3D hand;
    hand.is_tracked = (frame->is_tracked != 0);
    if (hand.is_tracked) {
        hand.index_tip = handle->filter.filter(raw_index, frame->dt_sec);
        hand.thumb_tip = raw_thumb;
        hand.wrist = raw_wrist;
    }

    InteractionEvent evt = handle->interaction.update(hand, handle->holo, frame->dt_sec);
    packet.event_type = static_cast<int32_t>(evt.gesture);
    packet.target_id = evt.target_button_id;
    packet.value = evt.value;

    std::string transcript = (voice_transcript != nullptr) ? std::string(voice_transcript) : "";
    VehicleActionCommand cmd = handle->copilot.fuseIntent(evt, transcript);

    std::strncpy(packet.action_code, cmd.action.c_str(), sizeof(packet.action_code) - 1);
    std::strncpy(packet.ai_response, cmd.ai_response.c_str(), sizeof(packet.ai_response) - 1);

    return packet;
}

} // extern "C"
