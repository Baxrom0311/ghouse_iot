#pragma once

#include "vision_inference.h"
#include "states.h"

// Sensor thresholds (plant_conditions.py'dan olingan — tomato defaults)
struct PlantThresholds {
    float temp_min = 18.0f, temp_max = 30.0f;
    float hum_min = 50.0f, hum_max = 80.0f;
    float soil_min = 40.0f, soil_max = 70.0f;
    float co2_max = 1200.0f;
};

struct FusionResult {
    PlantHealth decision;
    InferenceResult vision;
    bool temp_ok;
    bool hum_ok;
    bool soil_ok;
    bool air_ok;
    bool env_ok;           // all sensors normal
    float risk_score;      // 0.0 (safe) to 1.0 (critical)
};

// Late fusion: vision result + sensor readings → final decision
inline FusionResult sensor_fusion(const InferenceResult& vision,
                                  float temp, float hum, float soil_pct, float co2,
                                  const PlantThresholds& th = {}) {
    FusionResult f;
    f.vision = vision;
    f.temp_ok = (temp >= th.temp_min && temp <= th.temp_max);
    f.hum_ok = (hum >= th.hum_min && hum <= th.hum_max);
    f.soil_ok = (soil_pct >= th.soil_min && soil_pct <= th.soil_max);
    f.air_ok = (co2 <= th.co2_max);
    f.env_ok = f.temp_ok && f.hum_ok && f.soil_ok && f.air_ok;

    // Risk score: weighted sum of anomalies
    float env_risk = 0;
    if (!f.temp_ok) env_risk += 0.3f;
    if (!f.hum_ok) env_risk += 0.2f;
    if (!f.soil_ok) env_risk += 0.3f;
    if (!f.air_ok) env_risk += 0.2f;

    float vision_risk = (vision.class_id != 0) ? vision.confidence : 0.0f;

    // Fusion: α·vision + (1-α)·sensor
    constexpr float ALPHA = 0.6f; // vision weight
    f.risk_score = ALPHA * vision_risk + (1.0f - ALPHA) * env_risk;

    // Decision matrix
    if (f.env_ok && vision.class_id == 0) {
        f.decision = PLANT_HEALTHY;
    } else if (!f.env_ok && vision.class_id == 0) {
        f.decision = PLANT_ENV_STRESS;
    } else if (f.env_ok && vision.class_id != 0) {
        f.decision = PLANT_DISEASE;
    } else {
        f.decision = PLANT_CRITICAL;
    }

    return f;
}
