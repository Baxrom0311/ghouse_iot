#include "camera_handler.h"

#if ENABLE_VISION

#include <Arduino.h>
#include <esp_camera.h>

// AI-Thinker ESP32-CAM pinout
#define CAM_PIN_PWDN   32
#define CAM_PIN_RESET  -1
#define CAM_PIN_XCLK    0
#define CAM_PIN_SIOD   26
#define CAM_PIN_SIOC   27
#define CAM_PIN_D7     35
#define CAM_PIN_D6     34
#define CAM_PIN_D5     39
#define CAM_PIN_D4     36
#define CAM_PIN_D3     21
#define CAM_PIN_D2     19
#define CAM_PIN_D1     18
#define CAM_PIN_D0      5
#define CAM_PIN_VSYNC  25
#define CAM_PIN_HREF   23
#define CAM_PIN_PCLK   22

bool camera_init() {
    camera_config_t config = {};
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer   = LEDC_TIMER_0;
    config.pin_d0       = CAM_PIN_D0;
    config.pin_d1       = CAM_PIN_D1;
    config.pin_d2       = CAM_PIN_D2;
    config.pin_d3       = CAM_PIN_D3;
    config.pin_d4       = CAM_PIN_D4;
    config.pin_d5       = CAM_PIN_D5;
    config.pin_d6       = CAM_PIN_D6;
    config.pin_d7       = CAM_PIN_D7;
    config.pin_xclk     = CAM_PIN_XCLK;
    config.pin_pclk     = CAM_PIN_PCLK;
    config.pin_vsync    = CAM_PIN_VSYNC;
    config.pin_href     = CAM_PIN_HREF;
    config.pin_sccb_sda = CAM_PIN_SIOD;
    config.pin_sccb_scl = CAM_PIN_SIOC;
    config.pin_pwdn     = CAM_PIN_PWDN;
    config.pin_reset    = CAM_PIN_RESET;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_RGB565;
    config.frame_size   = FRAMESIZE_96X96;
    config.fb_count     = 1;
    config.fb_location  = CAMERA_FB_IN_PSRAM;
    config.grab_mode    = CAMERA_GRAB_LATEST;

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        log_e("Camera init failed: 0x%x", err);
        return false;
    }

    // Auto-exposure, AWB
    sensor_t* s = esp_camera_sensor_get();
    if (s) {
        s->set_whitebal(s, 1);
        s->set_awb_gain(s, 1);
        s->set_exposure_ctrl(s, 1);
    }

    log_i("Camera OK (96x96 RGB565, PSRAM)");
    return true;
}

uint8_t* capture_frame(int* out_width, int* out_height) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        log_e("Capture failed");
        return nullptr;
    }

    int w = fb->width;
    int h = fb->height;
    int pixels = w * h;

    // RGB565 → RGB888 in PSRAM
    uint8_t* rgb = (uint8_t*)ps_malloc(pixels * 3);
    if (!rgb) {
        log_e("RGB alloc failed (%d bytes)", pixels * 3);
        esp_camera_fb_return(fb);
        return nullptr;
    }

    const uint8_t* src = fb->buf;
    for (int i = 0; i < pixels; i++) {
        uint16_t px = (src[i * 2] << 8) | src[i * 2 + 1];
        rgb[i * 3]     = (px >> 8) & 0xF8;
        rgb[i * 3 + 1] = (px >> 3) & 0xFC;
        rgb[i * 3 + 2] = (px << 3) & 0xF8;
    }

    esp_camera_fb_return(fb);
    *out_width = w;
    *out_height = h;
    return rgb;
}

void release_frame(uint8_t* buf) {
    if (buf) free(buf);
}

#endif
