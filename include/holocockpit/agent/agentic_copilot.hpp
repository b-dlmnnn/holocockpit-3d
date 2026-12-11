#pragma once

#include "holocockpit/interaction/gesture_engine.hpp"
#include <string>
#include <vector>

namespace holocockpit::agent {

using namespace holocockpit::interaction;

// Surucunun dokunusunu, sesli komutunu ve arac sensorlerini birlestiren Ajan Yapay Zeka Beyni
struct VehicleActionCommand {
    std::string subsystem;  // "SPATIOFUSE_PERCEPTION", "NAVIGATION_HUD", "AUTONOMOUS_CONTROL"
    std::string action;     // Tetiklenen arac komutu
    std::string ai_response;// Kokpit sesli asistaninin yaniti
};

class AgenticCockpitCopilot {
public:
    VehicleActionCommand fuseIntent(const InteractionEvent& touch_evt, const std::string& voice_transcript) {
        if (touch_evt.gesture == SpatialGestureType::MID_AIR_PRESS) {
            if (touch_evt.target_label == "SUBLUX_NIGHT_VIS") {
                return {
                    "SPATIOFUSE_PERCEPTION",
                    "ENABLE_STARLIGHT_LIDAR_LOCK_98",
                    "Zifiri karanlik algilama kilidi aktif. SpatioFuse-3D LiDAR agirligi %98'e cikarildi."
                };
            }
            if (touch_evt.target_label == "3D_BEV_RADAR_MAP") {
                return {
                    "NAVIGATION_HUD",
                    "EXPAND_VOLUMETRIC_BEV_RADAR",
                    "3B kusbakisi radar haritasi orta konsolda genisletildi."
                };
            }
            if (touch_evt.target_label == "AI_VOICE_COPILOT") {
                return {
                    "AUTONOMOUS_CONTROL",
                    "ENGAGE_COPILOT_ROUTE_ASSIST",
                    "Otonom rota ve tehlike onleme asistani devrede."
                };
            }
        }

        if (!voice_transcript.empty()) {
            return {
                "MULTIMODAL_AGENT",
                "EXECUTE_VOICE_INTENT",
                "Sesli komut islendi: '" + voice_transcript + "' -> Arac sistemleri senkronize edildi."
            };
        }

        return {"IDLE", "MONITORING", "Sistem hazir."};
    }
};

} // namespace holocockpit::agent
