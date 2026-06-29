#include <Arduino.h>

#if ENABLE_VISION

#include "camera_handler.h"
#include "vision_inference.h"
#include "sensor_fusion.h"
#include "vision_web.h"
#include "states.h"
#include <esp_task_wdt.h>

static constexpr uint32_t VISION_INTERVAL_MS = 5000;
static uint32_t inference_count = 0;
static uint32_t error_count = 0;

extern QueueHandle_t ioToMqtt;
extern volatile bool vision_ready;
extern VisionState vision_state;

void vision_task(void* param) {
    esp_task_wdt_add(NULL);

    if (!vision_setup()) {
        log_e("Vision init failed");
        esp_task_wdt_delete(NULL);
        vTaskDelete(NULL);
        return;
    }

    log_i("Vision ready | arena=%d bytes | interval=%dms",
          220 * 1024, VISION_INTERVAL_MS);

    for (;;) {
        esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(VISION_INTERVAL_MS));

        // Capture
        int w = 0, h = 0;
        uint8_t* rgb = capture_frame(&w, &h);
        if (!rgb) {
            error_count++;
            continue;
        }

        // Inference
        InferenceResult inf = vision_infer(rgb, w, h);
        release_frame(rgb);

        if (inf.health == PLANT_CRITICAL && inf.confidence == 0.0f) {
            error_count++;
            continue;
        }

        inference_count++;

        // Sensor fusion
        FusionResult fusion = sensor_fusion(
            inf,
            (float)agro_state.temperature,
            (float)agro_state.humidity,
            (float)agro_state.soil_moisture,
            (float)agro_state.air_co2
        );

        // Update shared state
        vision_state.class_id   = inf.class_id;
        vision_state.confidence = inf.confidence;
        vision_state.health     = fusion.decision;
        vision_state.risk_score = fusion.risk_score;
        vision_state.latency_ms = inf.latency_ms;
        vision_ready = true;

        // Web log
        vision_web_add_log(vision_state);

        // MQTT notify
        Callback cb;
        cb.type = CallbackType::CLB_VISION;
        xQueueSend(ioToMqtt, &cb, 0);
    }
}

#endif
