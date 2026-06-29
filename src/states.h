#pragma once

#include <Arduino.h>

struct States
{
    int humidity = 0;
    int temperature = 0;
    int air_co2 = 0;
    int soil_moisture = 0;
    int light = 0;

    bool soil_water_pump = false;
    bool air_water_pump = false;
    bool led = false;
    bool fan = false;
    bool sensors_ready = false;
    bool humidity_ready = false;
    bool temperature_ready = false;
    bool air_co2_ready = false;
    bool soil_moisture_ready = false;
    bool light_ready = false;
};
struct SensorSettings
{
    int min_humidity = 40;
    int max_humidity = 70;

    int min_temperature = 18;
    int max_temperature = 28;

    int min_moisture = 35;
    int max_moisture = 70;

    int min_air_co2 = 400;
    int max_air_co2 = 1200;

    int min_light = 20;
    int max_light = 60;

    bool ai_mode = true;
};

extern String agro_mqtt_topic_id;

enum class CommandType
{
    CMD_LED,
    CMD_SOIL_WATER_PUMP,
    CMD_AIR_WATER_PUMP,
    CMD_FAN,
};
struct Command
{
    CommandType type;
    int value;
    char command_id[40] = "";
};

enum class CallbackType
{
    CLB_UPDATE,
    CLB_COMMAND_ACK,
#if ENABLE_VISION
    CLB_VISION
#endif
};

#if ENABLE_VISION
struct VisionState
{
    uint8_t class_id = 0;
    float confidence = 0.0f;
    uint8_t health = 0;     // PlantHealth enum value
    float risk_score = 0.0f;
    float latency_ms = 0.0f;
};

extern VisionState vision_state;
extern volatile bool vision_ready;
void vision_task(void *param);
#endif
struct Callback
{
    CallbackType type;
    char command_id[40] = "";
    char status[16] = "";
    char message[48] = "";
};

extern QueueHandle_t mqttToIo;
extern QueueHandle_t ioToMqtt;
extern States agro_state;
extern SensorSettings agro_settings;
extern volatile bool state_update_queued;
extern volatile bool wifi_connected;
extern volatile bool mqtt_connected;

void load_settings();
void save_ai_mode();
void save_sensor_settings();
void save_mqtt_topic_id();
