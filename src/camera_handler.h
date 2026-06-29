#pragma once

#include <cstdint>
#include <cstddef>

// AI-Thinker ESP32-CAM kamera init/capture
bool camera_init();
uint8_t* capture_frame(int* out_width, int* out_height);
void release_frame(uint8_t* buf);
