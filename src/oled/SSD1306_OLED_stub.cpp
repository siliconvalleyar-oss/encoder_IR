// stub OLED implementation for x86 simulation
// Este archivo se usa cuando BCM2835_SIMULATION está definido

#include "SSD1306_OLED.hpp"

SSD1306::SSD1306(int16_t, int16_t) {
    // Constructor stub
    buffer = nullptr;
    _OLED_WIDTH = 128;
    _OLED_HEIGHT = 32;
}

SSD1306::~SSD1306() {
    // Destructor stub
}

void SSD1306::setTextColor(uint8_t) { /* STUB */ }
void SSD1306::setTextSize(uint8_t) { /* STUB */ }
void SSD1306::setCursor(int16_t, int16_t) { /* STUB */ }
void SSD1306::print(const char*) { /* STUB */ }
void SSD1306::print(int) { /* STUB */ }
void SSD1306::print(const char*, ...) { /* STUB */ }
void SSD1306::drawRect(int16_t, int16_t, int16_t, int16_t, uint8_t) { /* STUB */ }
void SSD1306::fillRect(int16_t, int16_t, int16_t, int16_t, uint8_t) { /* STUB */ }
void SSD1306::OLEDbegin(uint16_t, uint8_t) { /* STUB */ }
void SSD1306::OLEDclearBuffer(void) { /* STUB */ }
void SSD1306::OLEDupdate(void) { /* STUB */ }
void SSD1306::OLEDFillScreen(uint8_t, uint8_t) { /* STUB */ }
void SSD1306::drawPixel(int16_t, int16_t, uint8_t) { /* STUB */ }