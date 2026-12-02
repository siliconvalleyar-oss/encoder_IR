#include "SSD1306_OLED.hpp"

// Forward declarations for virtual functions from base class SSD1306_graphics
void drawRect(int16_t, int16_t, int16_t, int16_t, uint8_t);
void fillRect(int16_t, int16_t, int16_t, int16_t, uint8_t);

SSD1306::SSD1306(int16_t oledwidth, int16_t oledheight)
    : _OLED_WIDTH(oledwidth), _OLED_HEIGHT(oledheight), buffer(nullptr) {
    size_t bufSize = (size_t)_OLED_WIDTH * (_OLED_HEIGHT / 8);
    buffer = new uint8_t[bufSize]();
}

// Destructor
SSD1306::~SSD1306() {
    if (buffer) {
        delete[] buffer;
        buffer = nullptr;
    }
}

// setTextColor
void SSD1306::setTextColor(uint8_t color) { (void)color; }

// setTextSize
void SSD1306::setTextSize(uint8_t size) { (void)size; }

// setCursor
void SSD1306::setCursor(int16_t, int16_t) { }

// print
void SSD1306::print(const char* str) { if (str) std::printf("[STUB] print: %s\n", str); }
void SSD1306::print(int value) {
    char buf[16]; snprintf(buf, sizeof(buf), "%d", value); print(buf);
}
void SSD1306::print(const char* format, ...) { /* STUB */ }

// drawRect - implementación forzada
void SSD1306::drawRect(int16_t, int16_t, int16_t, int16_t, uint8_t) { /* STUB */ }

// fillRect - implementación forzada
void SSD1306::fillRect(int16_t, int16_t, int16_t, int16_t, uint8_t) { /* STUB */ }

// OLEDbegin
void SSD1306::OLEDbegin(uint16_t, uint8_t) { /* STUB */ }

// OLEDclearBuffer
void SSD1306::OLEDclearBuffer(void) { if (buffer) ::memset(buffer, 0, (size_t)_OLED_WIDTH * (_OLED_HEIGHT / 8)); }

// OLEDupdate
void SSD1306::OLEDupdate(void) { /* STUB */ }

// OLEDFillScreen
void SSD1306::OLEDFillScreen(uint8_t, uint8_t) { /* STUB */ }

// drawPixel
void SSD1306::drawPixel(int16_t, int16_t, uint8_t) { /* STUB */ }
