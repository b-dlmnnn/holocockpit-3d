#include "holocockpit/sdk/holocockpit_c_api.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

int main() {
    std::cout << "====================================================================\n";
    std::cout << "  HoloCockpit-3D Commercial SDK (C-ABI & Automotive HAL Client)     \n";
    std::cout << "====================================================================\n\n";

    HoloEngineHandle* engine = holo_sdk_create();

    HoloSensorFrameC sensor_frame{};
    sensor_frame.is_tracked = 1;
    sensor_frame.dt_sec = 1.0 / 60.0;

    HoloCommandPacketC out_packet{};
    for (int i = 0; i != 45; ++i) {
        double p = std::min(1.0, i / 35.0);
        double offset = 0.08 * (1.0 - p) - 0.011 * p;
        sensor_frame.index_tip[0] = 0.48;
        sensor_frame.index_tip[1] = 0.12 + 0.707 * offset;
        sensor_frame.index_tip[2] = 0.36 - 0.707 * offset;
        sensor_frame.thumb_tip[0] = 0.38;
        sensor_frame.thumb_tip[1] = 0.10;
        sensor_frame.thumb_tip[2] = 0.36;

        out_packet = holo_sdk_process_frame(engine, &sensor_frame, "Zifiri karanlik modunu kilitle");
    }

    std::cout << "[SDK HEALTH]  ISO-26262 Watchdog Durumu : "
              << (out_packet.health_status == 0 ? "NOMINAL (Guvenli)" : "FAILSAFE") << "\n";
    std::cout << "[CAN/SOME-IP] Arac Veri Yolu Komutu     : " << out_packet.action_code << "\n";
    std::cout << "[COCKPIT AI]  Sesli Asistan Ciktisi     : \"" << out_packet.ai_response << "\"\n";
    std::cout << "[HAPTIC MM]   Olculen Basma Derinligi   : " << std::fixed << std::setprecision(2) << out_packet.value << " mm\n";

    holo_sdk_destroy(engine);
    return 0;
}
