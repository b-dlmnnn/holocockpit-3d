#ifndef HOLOCOCKPIT_C_API_H
#define HOLOCOCKPIT_C_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HoloEngineHandle HoloEngineHandle;

typedef struct {
    double wrist[3];
    double thumb_tip[3];
    double index_tip[3];
    int32_t is_tracked;
    double dt_sec;
} HoloSensorFrameC;

typedef struct {
    int32_t event_type;
    int32_t target_id;
    double value;
    uint8_t health_status;
    char action_code[64];
    char ai_response[192];
} HoloCommandPacketC;

HoloEngineHandle* holo_sdk_create(void);
void holo_sdk_destroy(HoloEngineHandle* handle);

HoloCommandPacketC holo_sdk_process_frame(
    HoloEngineHandle* handle,
    const HoloSensorFrameC* frame,
    const char* voice_transcript
);

#ifdef __cplusplus
}
#endif

#endif // HOLOCOCKPIT_C_API_H
