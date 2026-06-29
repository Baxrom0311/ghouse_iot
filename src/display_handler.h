#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#if defined(DISPLAY_TFT)
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define TFT_CS_PIN 5
#define TFT_DC_PIN 21
#define TFT_RST_PIN 22
#define TFT_SDA_PIN 19
#define TFT_SCL_PIN 18
#define TFT_BL_PIN 4
#define TFT_BACKLIGHT_ACTIVE_LOW 0
#define TFT_ROTATION 1
#define TFT_TEXT_SIZE 2
#define TFT_INIT_TAB INITR_GREENTAB
#define TFT_SPI_FREQUENCY 8000000

#elif defined(DISPLAY_LCD_I2C)
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define LCD_ADDR 0x27
#define LCD_COLS 16
#define LCD_ROWS 4
#define LCD_SDA_PIN 21
#define LCD_SCL_PIN 22
#endif

class AgroDisplay : public Print
{
public:
    AgroDisplay();

    void init();
    void backlight(bool enabled = true);
    void clear();
    void clearRow(uint8_t row);
    void setCursor(uint8_t col, uint8_t row);
    void setTextColor(uint16_t color);
    void setTextSize(uint8_t size);
    void drawBorder(uint16_t color);
    size_t write(uint8_t value) override;

    using Print::print;
    using Print::println;
    using Print::write;

private:
#if defined(DISPLAY_TFT)
    static constexpr uint8_t CHAR_WIDTH = 6;
    static constexpr uint8_t LINE_HEIGHT = 10;
    Adafruit_ST7735 tft;
    uint8_t text_size = TFT_TEXT_SIZE;
#elif defined(DISPLAY_LCD_I2C)
    LiquidCrystal_I2C lcd_hw;
#endif
    SemaphoreHandle_t mutex = nullptr;
    uint8_t cursor_col = 0;
    uint8_t cursor_row = 0;
    bool initialized = false;
    bool border_drawn = false;

    void lock();
    void unlock();
};

extern AgroDisplay lcd;
