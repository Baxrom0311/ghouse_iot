#pragma once

#include <cstdint>

// Plant health status
enum PlantHealth : uint8_t {
    PLANT_HEALTHY = 0,
    PLANT_ENV_STRESS = 1,    // sensor anomaly, visual normal
    PLANT_DISEASE = 2,       // visual anomaly detected
    PLANT_CRITICAL = 3       // both abnormal
};

struct InferenceResult {
    uint8_t class_id;        // 0-5 (CNN output)
    float confidence;        // 0.0-1.0
    float latency_ms;        // inference time
    PlantHealth health;      // fused decision
};

// Class names
static const char* const PLANT_CLASSES[] = {
    "healthy", "early_blight", "late_blight",
    "leaf_mold", "septoria", "yellow_curl"
};

bool vision_setup();
InferenceResult vision_infer(const uint8_t* rgb_buf, int width, int height);
void vision_cleanup();
