#include <display_handler.h>

AgroDisplay lcd;

#if defined(DISPLAY_TFT)

AgroDisplay::AgroDisplay()
    : tft(TFT_CS_PIN, TFT_DC_PIN, TFT_SDA_PIN, TFT_SCL_PIN, TFT_RST_PIN)
{
}

void AgroDisplay::init()
{
    if (mutex == nullptr) mutex = xSemaphoreCreateMutex();
    lock();
    pinMode(TFT_BL_PIN, OUTPUT);
    digitalWrite(TFT_BL_PIN, TFT_BACKLIGHT_ACTIVE_LOW ? HIGH : LOW);
    tft.initR(TFT_INIT_TAB);
    tft.setSPISpeed(TFT_SPI_FREQUENCY);
    tft.setRotation(TFT_ROTATION);
    tft.setTextWrap(false);
    text_size = TFT_TEXT_SIZE;
    tft.setTextSize(text_size);
    tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
    tft.fillScreen(ST77XX_BLACK);
    initialized = true;
    border_drawn = false;
    digitalWrite(TFT_BL_PIN, TFT_BACKLIGHT_ACTIVE_LOW ? LOW : HIGH);
    unlock();
}

void AgroDisplay::backlight(bool enabled)
{
    lock();
    digitalWrite(TFT_BL_PIN, TFT_BACKLIGHT_ACTIVE_LOW ? (enabled ? LOW : HIGH) : (enabled ? HIGH : LOW));
    unlock();
}

void AgroDisplay::clear()
{
    lock();
    if (initialized) { tft.fillScreen(ST77XX_BLACK); cursor_col = 0; cursor_row = 0; border_drawn = false; }
    unlock();
}

void AgroDisplay::clearRow(uint8_t row)
{
    lock();
    if (initialized) {
        int16_t y = row * LINE_HEIGHT * text_size;
        // Clear inside border area (leave 2px border on each side)
        tft.fillRect(3, y + 3, tft.width() - 6, LINE_HEIGHT * text_size, ST77XX_BLACK);
        cursor_col = 0;
        cursor_row = row;
        tft.setCursor(4, y + 4);
    }
    unlock();
}

void AgroDisplay::drawBorder(uint16_t color)
{
    lock();
    if (initialized && !border_drawn) {
        tft.drawRect(0, 0, tft.width(), tft.height(), color);
        tft.drawRect(1, 1, tft.width() - 2, tft.height() - 2, color);
        border_drawn = true;
    }
    unlock();
}

void AgroDisplay::setCursor(uint8_t col, uint8_t row)
{
    lock();
    cursor_col = col; cursor_row = row;
    if (initialized) tft.setCursor(col * CHAR_WIDTH * text_size + 4, row * LINE_HEIGHT * text_size + 4);
    unlock();
}

void AgroDisplay::setTextColor(uint16_t color)
{
    lock();
    if (initialized) tft.setTextColor(color, ST77XX_BLACK);
    unlock();
}

void AgroDisplay::setTextSize(uint8_t size)
{
    lock();
    if (size > 0) { text_size = size; if (initialized) tft.setTextSize(size); }
    unlock();
}

size_t AgroDisplay::write(uint8_t value)
{
    lock();
    if (!initialized) { unlock(); return 0; }
    if (value == '\n') { cursor_col = 0; cursor_row++; tft.setCursor(4, cursor_row * LINE_HEIGHT * text_size + 4); unlock(); return 1; }
    size_t w = tft.write(value);
    cursor_col++;
    unlock();
    return w;
}

#elif defined(DISPLAY_LCD_I2C)

AgroDisplay::AgroDisplay()
    : lcd_hw(LCD_ADDR, LCD_COLS, LCD_ROWS)
{
}

void AgroDisplay::init()
{
    if (mutex == nullptr) mutex = xSemaphoreCreateMutex();
    lock();
    Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);
    lcd_hw.init();
    lcd_hw.backlight();
    initialized = true;
    unlock();
}

void AgroDisplay::backlight(bool enabled)
{
    lock();
    if (enabled) lcd_hw.backlight(); else lcd_hw.noBacklight();
    unlock();
}

void AgroDisplay::clear()
{
    lock();
    if (initialized) { lcd_hw.clear(); cursor_col = 0; cursor_row = 0; }
    unlock();
}

void AgroDisplay::clearRow(uint8_t row)
{
    lock();
    if (initialized) {
        lcd_hw.setCursor(0, row);
        for (uint8_t i = 0; i < LCD_COLS; i++) lcd_hw.write(' ');
        lcd_hw.setCursor(0, row);
        cursor_col = 0;
        cursor_row = row;
    }
    unlock();
}

void AgroDisplay::drawBorder(uint16_t) {} // LCD has no border

void AgroDisplay::setCursor(uint8_t col, uint8_t row)
{
    lock();
    cursor_col = col; cursor_row = row;
    if (initialized) lcd_hw.setCursor(col, row);
    unlock();
}

void AgroDisplay::setTextColor(uint16_t) {} // LCD has no color
void AgroDisplay::setTextSize(uint8_t) {}   // LCD has fixed size

size_t AgroDisplay::write(uint8_t value)
{
    lock();
    if (!initialized) { unlock(); return 0; }
    if (value == '\n') { cursor_col = 0; cursor_row++; lcd_hw.setCursor(0, cursor_row); unlock(); return 1; }
    lcd_hw.write(value);
    cursor_col++;
    unlock();
    return 1;
}

#else

AgroDisplay::AgroDisplay()
{
}

void AgroDisplay::init()
{
    initialized = true;
}

void AgroDisplay::backlight(bool)
{
}

void AgroDisplay::clear()
{
    cursor_col = 0;
    cursor_row = 0;
}

void AgroDisplay::clearRow(uint8_t row)
{
    cursor_col = 0;
    cursor_row = row;
}

void AgroDisplay::drawBorder(uint16_t)
{
}

void AgroDisplay::setCursor(uint8_t col, uint8_t row)
{
    cursor_col = col;
    cursor_row = row;
}

void AgroDisplay::setTextColor(uint16_t)
{
}

void AgroDisplay::setTextSize(uint8_t)
{
}

size_t AgroDisplay::write(uint8_t)
{
    cursor_col++;
    return 1;
}

#endif

void AgroDisplay::lock()
{
    if (mutex) xSemaphoreTake(mutex, portMAX_DELAY);
}

void AgroDisplay::unlock()
{
    if (mutex) xSemaphoreGive(mutex);
}
