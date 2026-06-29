#include "vision_inference.h"

#if ENABLE_VISION

#include <Arduino.h>
#include <cmath>

#include "plant_disease_model.h"

#include <TensorFlowLite_ESP32.h>
#include <tensorflow/lite/micro/micro_interpreter.h>
#include <tensorflow/lite/micro/micro_mutable_op_resolver.h>
#include <tensorflow/lite/micro/micro_error_reporter.h>
#include <tensorflow/lite/schema/schema_generated.h>

#include <esp_heap_caps.h>

// Model parametrlari (notebook'dan export qilinadi)
static constexpr int kInputSize = 96;
static constexpr int kNumClasses = 6;
static constexpr int kTensorArenaSize = 220 * 1024; // ~220KB

// PSRAM'da arena ajratish (220KB DRAM'ga sig'maydi)
static uint8_t* tensor_arena = nullptr;
static tflite::MicroInterpreter* interpreter = nullptr;
static TfLiteTensor* input_tensor = nullptr;
static TfLiteTensor* output_tensor = nullptr;

bool vision_setup() {
    // PSRAM'dan tensor arena ajratish
    tensor_arena = (uint8_t*)heap_caps_aligned_alloc(16, kTensorArenaSize, MALLOC_CAP_SPIRAM);
    if (!tensor_arena) {
        log_e("PSRAM alloc failed for tensor arena (%d bytes)", kTensorArenaSize);
        return false;
    }

    const tflite::Model* model = tflite::GetModel(plant_disease_model_data);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        log_e("Model version mismatch");
        return false;
    }

    static tflite::MicroMutableOpResolver<8> resolver;
    resolver.AddConv2D();
    resolver.AddDepthwiseConv2D();
    resolver.AddReshape();
    resolver.AddSoftmax();
    resolver.AddFullyConnected();
    resolver.AddAveragePool2D();
    resolver.AddAdd();
    resolver.AddQuantize();

    static tflite::MicroErrorReporter error_reporter;
    static tflite::MicroInterpreter static_interpreter(
        model, resolver, tensor_arena, kTensorArenaSize, &error_reporter);
    interpreter = &static_interpreter;

    if (interpreter->AllocateTensors() != kTfLiteOk) {
        log_e("AllocateTensors failed");
        return false;
    }

    input_tensor = interpreter->input(0);
    output_tensor = interpreter->output(0);

    log_i("Vision model loaded: arena=%d bytes, input=[%d,%d,%d]",
          interpreter->arena_used_bytes(),
          input_tensor->dims->data[1],
          input_tensor->dims->data[2],
          input_tensor->dims->data[3]);
    return true;
}

// RGB buffer'ni model input'ga moslashtirish (resize + quantize)
static void preprocess(const uint8_t* rgb, int src_w, int src_h, int8_t* dst) {
    const float scale = plant_disease_model_input_scale;
    const int8_t zp = plant_disease_model_input_zero_point;

    for (int y = 0; y < kInputSize; y++) {
        int src_y = y * src_h / kInputSize;
        for (int x = 0; x < kInputSize; x++) {
            int src_x = x * src_w / kInputSize;
            int src_idx = (src_y * src_w + src_x) * 3;
            int dst_idx = (y * kInputSize + x) * 3;
            for (int c = 0; c < 3; c++) {
                // MobileNetV2 preprocess: (pixel/127.5) - 1.0 → scale to int8
                float val = (rgb[src_idx + c] / 127.5f) - 1.0f;
                dst[dst_idx + c] = (int8_t)(val / scale + zp);
            }
        }
    }
}

InferenceResult vision_infer(const uint8_t* rgb_buf, int width, int height) {
    InferenceResult result = {0, 0.0f, 0.0f, PLANT_HEALTHY};

    if (!interpreter) {
        result.health = PLANT_CRITICAL;
        return result;
    }

    // Preprocess
    preprocess(rgb_buf, width, height, input_tensor->data.int8);

    // Inference
    uint32_t start = micros();
    if (interpreter->Invoke() != kTfLiteOk) {
        log_e("Invoke failed");
        result.health = PLANT_CRITICAL;
        return result;
    }
    result.latency_ms = (micros() - start) / 1000.0f;

    // Dequantize output + argmax
    const float out_scale = plant_disease_model_output_scale;
    const int8_t out_zp = plant_disease_model_output_zero_point;
    float max_val = -1e9f;

    for (int i = 0; i < kNumClasses; i++) {
        float val = (output_tensor->data.int8[i] - out_zp) * out_scale;
        if (val > max_val) {
            max_val = val;
            result.class_id = i;
        }
    }

    // Softmax confidence (approximation from logit)
    float sum_exp = 0;
    for (int i = 0; i < kNumClasses; i++) {
        float val = (output_tensor->data.int8[i] - out_zp) * out_scale;
        sum_exp += expf(val);
    }
    result.confidence = expf(max_val) / sum_exp;

    // Vision-based health (class 0 = healthy)
    result.health = (result.class_id == 0) ? PLANT_HEALTHY : PLANT_DISEASE;

    log_i("Vision: %s (%.1f%%) in %.0fms",
          PLANT_CLASSES[result.class_id], result.confidence * 100, result.latency_ms);
    return result;
}

void vision_cleanup() {
    interpreter = nullptr;
    if (tensor_arena) {
        heap_caps_free(tensor_arena);
        tensor_arena = nullptr;
    }
}

#endif // ENABLE_VISION
