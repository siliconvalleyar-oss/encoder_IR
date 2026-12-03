/**
 * @file SSD1306_OLED.cpp
 * @brief Implementación de la clase SSD1306 sobre la capa I2C de Linux.
 *
 * @details El acceso al display se hace por ioctl sobre /dev/i2c-N
 * (SSD1306_I2C), sin depender de bcm2835. El dibujo se realiza sobre el
 * frame buffer interno y se vuelca con OLEDupdate().
 */

#include "SSD1306_OLED.hpp"

#include <cstdio>
#include <cstring>
#include <unistd.h>

// --- Constructor / destructor ------------------------------------------------

SSD1306::SSD1306(int16_t oledwidth, int16_t oledheight)
    : SSD1306_graphics(oledwidth, oledheight),
      _OLED_WIDTH(oledwidth),
      _OLED_HEIGHT(oledheight) {
    bufferWidth = static_cast<uint8_t>(oledwidth);
    bufferHeight = static_cast<uint8_t>(oledheight);
    _OLED_PAGE_NUM = static_cast<int8_t>(oledheight / 8);

    const size_t bufSize =
        static_cast<size_t>(_OLED_WIDTH) * static_cast<size_t>(_OLED_PAGE_NUM);
    buffer = new uint8_t[bufSize]();
}

SSD1306::~SSD1306() {
    OLED_I2C_OFF();
    delete[] buffer;
    buffer = nullptr;
}

// --- Capa I2C ----------------------------------------------------------------

void SSD1306::OLED_I2C_ON(void) {
    if (_I2C_fd >= 0) {
        return;
    }
    _I2C_fd = SSD1306LinuxI2C::i2c_open(SSD1306LinuxI2C::I2C_DEV_PATH,
                                       _I2C_address);
}

void SSD1306::OLED_I2C_OFF(void) {
    if (_I2C_fd >= 0) {
        SSD1306LinuxI2C::i2c_close(_I2C_fd);
        _I2C_fd = -1;
    }
}

void SSD1306::I2C_Write_Byte(uint8_t value, uint8_t Cmd) {
    if (_I2C_fd < 0) {
        return;
    }
    SSD1306LinuxI2C::i2c_write_byte(_I2C_fd, value, Cmd);
}

// --- Inicialización ----------------------------------------------------------

void SSD1306::OLEDbegin(uint16_t I2C_speed, uint8_t I2c_address) {
    _I2C_speed = I2C_speed;   // La velocidad real la fija el driver del kernel.
    _I2C_address = I2c_address;

    OLED_I2C_ON();
    if (_I2C_fd < 0) {
        std::printf("Error: no se pudo abrir el bus I2C para el OLED.\n");
        return;
    }
    OLEDinit();
}

void SSD1306::OLEDReset(void) {
    // Este montaje no usa pin de reset hardware: se reinicia por comandos.
    SSD1306_command(SSD1306_DISPLAY_OFF);
    usleep(SSD1306_INITDELAY * 1000);
}

void SSD1306::OLEDinit(void) {
    OLEDReset();

    SSD1306_command(SSD1306_SET_DISPLAY_CLOCK_DIV_RATIO);
    SSD1306_command(0x80);
    SSD1306_command(SSD1306_SET_MULTIPLEX_RATIO);
    SSD1306_command(static_cast<uint8_t>(_OLED_HEIGHT - 1));
    SSD1306_command(SSD1306_SET_DISPLAY_OFFSET);
    SSD1306_command(0x00);
    SSD1306_command(SSD1306_SET_START_LINE | 0x00);
    SSD1306_command(SSD1306_CHARGE_PUMP);
    SSD1306_command(0x14);   // Habilitar bomba de carga (3.3 V)
    SSD1306_command(SSD1306_MEMORY_ADDR_MODE);
    SSD1306_command(0x00);   // Direccionamiento horizontal
    SSD1306_command(SSD1306_SET_SEGMENT_REMAP | 0x01);
    SSD1306_command(SSD1306_COM_SCAN_DIR_DEC);
    SSD1306_command(SSD1306_SET_COM_PINS);
    SSD1306_command(_OLED_HEIGHT == 64 ? 0x12 : 0x02);
    SSD1306_command(SSD1306_SET_CONTRAST_CONTROL);
    SSD1306_command(0xCF);
    SSD1306_command(SSD1306_SET_PRECHARGE_PERIOD);
    SSD1306_command(0xF1);
    SSD1306_command(SSD1306_SET_VCOM_DESELECT);
    SSD1306_command(0x40);
    SSD1306_command(SSD1306_DISPLAY_ALL_ON_RESUME);
    SSD1306_command(SSD1306_NORMAL_DISPLAY);

    OLEDclearBuffer();
    OLEDupdate();

    SSD1306_command(SSD1306_DEACTIVATE_SCROLL);
    SSD1306_command(SSD1306_DISPLAY_ON);
    usleep(SSD1306_INITDELAY * 1000);
}

void SSD1306::OLEDPowerDown(void) {
    SSD1306_command(SSD1306_DISPLAY_OFF);
    OLED_I2C_OFF();
}

// --- Frame buffer ------------------------------------------------------------

void SSD1306::OLEDclearBuffer(void) {
    if (buffer == nullptr) {
        return;
    }
    std::memset(buffer, 0,
                static_cast<size_t>(_OLED_WIDTH) *
                    static_cast<size_t>(_OLED_PAGE_NUM));
}

void SSD1306::drawPixel(int16_t x, int16_t y, uint8_t color) {
    // Los límites dependen de la rotación activa (_width/_height).
    if ((x < 0) || (y < 0) || (x >= _width) || (y >= _height)) {
        return;
    }

    int16_t t;
    switch (rotation) {
        case 1:
            t = x;
            x = static_cast<int16_t>(WIDTH - 1 - y);
            y = t;
            break;
        case 2:
            x = static_cast<int16_t>(WIDTH - 1 - x);
            y = static_cast<int16_t>(HEIGHT - 1 - y);
            break;
        case 3:
            t = x;
            x = y;
            y = static_cast<int16_t>(HEIGHT - 1 - t);
            break;
        default:
            break;
    }

    if ((x < 0) || (y < 0) || (x >= _OLED_WIDTH) || (y >= _OLED_HEIGHT)) {
        return;
    }

    const uint16_t index =
        static_cast<uint16_t>(x) +
        static_cast<uint16_t>(y / 8) * static_cast<uint16_t>(_OLED_WIDTH);
    const uint8_t bit = static_cast<uint8_t>(1u << (y & 7));

    if (color == WHITE) {
        buffer[index] |= bit;
    } else if (color == BLACK) {
        buffer[index] &= static_cast<uint8_t>(~bit);
    } else {
        buffer[index] ^= bit;   // INVERSE
    }
}

void SSD1306::OLEDupdate(void) {
    OLEDupdateRange(0, static_cast<uint8_t>(_OLED_PAGE_NUM - 1));
}

void SSD1306::OLEDupdateRange(uint8_t page_start, uint8_t page_end) {
    if ((_I2C_fd < 0) || (buffer == nullptr)) {
        return;
    }
    if (page_start > page_end ||
        page_end >= static_cast<uint8_t>(_OLED_PAGE_NUM)) {
        return;
    }

    SSD1306_command(SSD1306_SET_COLUMN_ADDR);
    SSD1306_command(0x00);
    SSD1306_command(static_cast<uint8_t>(_OLED_WIDTH - 1));
    SSD1306_command(SSD1306_SET_PAGE_ADDR);
    SSD1306_command(page_start);
    SSD1306_command(page_end);

    const size_t offset = static_cast<size_t>(page_start) *
                          static_cast<size_t>(_OLED_WIDTH);
    const size_t count = static_cast<size_t>(page_end - page_start + 1) *
                         static_cast<size_t>(_OLED_WIDTH);

    // Un solo flujo de datos en lugar de una escritura I2C por byte: el volcado
    // del framebuffer pasa de ~70 ms a pocos milisegundos, así el motor no se
    // detiene en cada refresco de la pantalla.
    SSD1306LinuxI2C::i2c_write_block(_I2C_fd, SSD1306_DATA_CONTINUE,
                                     buffer + offset, count);
}

void SSD1306::OLEDBuffer(int16_t x, int16_t y, uint8_t w, uint8_t h,
                         uint8_t* data) {
    if ((_I2C_fd < 0) || (data == nullptr)) {
        return;
    }
    if ((x < 0) || (y < 0) || ((x + w) > _OLED_WIDTH) ||
        ((y + h) > _OLED_HEIGHT)) {
        return;
    }
    if (((y % 8) != 0) || ((h % 8) != 0)) {
        // La escritura directa trabaja por páginas completas de 8 filas.
        return;
    }

    SSD1306_command(SSD1306_SET_COLUMN_ADDR);
    SSD1306_command(static_cast<uint8_t>(x));
    SSD1306_command(static_cast<uint8_t>(x + w - 1));
    SSD1306_command(SSD1306_SET_PAGE_ADDR);
    SSD1306_command(static_cast<uint8_t>(y / 8));
    SSD1306_command(static_cast<uint8_t>((y + h) / 8 - 1));

    const size_t count = static_cast<size_t>(w) * static_cast<size_t>(h / 8);
    for (size_t i = 0; i < count; ++i) {
        SSD1306_data(data[i]);
    }
}

void SSD1306::OLEDFillScreen(uint8_t pixel, uint8_t mircodelay) {
    for (int8_t page = 0; page < _OLED_PAGE_NUM; ++page) {
        OLEDFillPage(static_cast<uint8_t>(page), pixel, mircodelay);
    }
}

void SSD1306::OLEDFillPage(uint8_t page_num, uint8_t pixels, uint8_t delay) {
    if (page_num >= static_cast<uint8_t>(_OLED_PAGE_NUM)) {
        return;
    }

    uint8_t* page = buffer + (static_cast<size_t>(page_num) *
                              static_cast<size_t>(_OLED_WIDTH));
    std::memset(page, pixels, static_cast<size_t>(_OLED_WIDTH));

    if (_I2C_fd >= 0) {
        SSD1306_command(SSD1306_SET_COLUMN_ADDR);
        SSD1306_command(0x00);
        SSD1306_command(static_cast<uint8_t>(_OLED_WIDTH - 1));
        SSD1306_command(SSD1306_SET_PAGE_ADDR);
        SSD1306_command(page_num);
        SSD1306_command(page_num);

        for (int16_t i = 0; i < _OLED_WIDTH; ++i) {
            SSD1306_data(page[i]);
        }
    }

    if (delay > 0) {
        usleep(static_cast<useconds_t>(delay) * 1000);
    }
}

void SSD1306::OLEDBitmap(int16_t x, int16_t y, int16_t w, int16_t h,
                         const uint8_t* data, bool invert) {
    if (data == nullptr) {
        return;
    }

    // Bitmap monocromo horizontal: 1 bit por pixel, filas de izquierda a
    // derecha, bit mas significativo primero y ancho multiplo de 8.
    for (int16_t j = 0; j < h; ++j) {
        for (int16_t i = 0; i < w; ++i) {
            const size_t index = static_cast<size_t>(j) *
                                     static_cast<size_t>(w) +
                                 static_cast<size_t>(i);
            bool on = ((data[index / 8] >> (7 - (index % 8))) & 0x01) != 0;
            if (invert) {
                on = !on;
            }
            drawPixel(static_cast<int16_t>(x + i),
                      static_cast<int16_t>(y + j), on ? WHITE : BLACK);
        }
    }
}

// --- Control del display -----------------------------------------------------

void SSD1306::OLEDEnable(uint8_t on) {
    SSD1306_command(on ? SSD1306_DISPLAY_ON : SSD1306_DISPLAY_OFF);
}

void SSD1306::OLEDContrast(uint8_t OLEDcontrast) {
    SSD1306_command(SSD1306_SET_CONTRAST_CONTROL);
    SSD1306_command(OLEDcontrast);
}

void SSD1306::OLEDInvert(bool on) {
    SSD1306_command(on ? SSD1306_INVERT_DISPLAY : SSD1306_NORMAL_DISPLAY);
}

// --- Scroll ------------------------------------------------------------------

void SSD1306::OLED_StartScrollRight(uint8_t start, uint8_t stop) {
    SSD1306_command(SSD1306_RIGHT_HORIZONTAL_SCROLL);
    SSD1306_command(0x00);
    SSD1306_command(start);
    SSD1306_command(0x00);
    SSD1306_command(stop);
    SSD1306_command(0x00);
    SSD1306_command(0xFF);
    SSD1306_command(SSD1306_ACTIVATE_SCROLL);
}

void SSD1306::OLED_StartScrollLeft(uint8_t start, uint8_t stop) {
    SSD1306_command(SSD1306_LEFT_HORIZONTAL_SCROLL);
    SSD1306_command(0x00);
    SSD1306_command(start);
    SSD1306_command(0x00);
    SSD1306_command(stop);
    SSD1306_command(0x00);
    SSD1306_command(0xFF);
    SSD1306_command(SSD1306_ACTIVATE_SCROLL);
}

void SSD1306::OLED_StartScrollDiagRight(uint8_t start, uint8_t stop) {
    SSD1306_command(SSD1306_SET_VERTICAL_SCROLL_AREA);
    SSD1306_command(0x00);
    SSD1306_command(static_cast<uint8_t>(_OLED_HEIGHT));
    SSD1306_command(SSD1306_VERTICAL_AND_RIGHT_HORIZONTAL_SCROLL);
    SSD1306_command(0x00);
    SSD1306_command(start);
    SSD1306_command(0x00);
    SSD1306_command(stop);
    SSD1306_command(0x01);
    SSD1306_command(SSD1306_ACTIVATE_SCROLL);
}

void SSD1306::OLED_StartScrollDiagLeft(uint8_t start, uint8_t stop) {
    SSD1306_command(SSD1306_SET_VERTICAL_SCROLL_AREA);
    SSD1306_command(0x00);
    SSD1306_command(static_cast<uint8_t>(_OLED_HEIGHT));
    SSD1306_command(SSD1306_VERTICAL_AND_LEFT_HORIZONTAL_SCROLL);
    SSD1306_command(0x00);
    SSD1306_command(start);
    SSD1306_command(0x00);
    SSD1306_command(stop);
    SSD1306_command(0x01);
    SSD1306_command(SSD1306_ACTIVATE_SCROLL);
}

void SSD1306::OLED_StopScroll(void) {
    SSD1306_command(SSD1306_DEACTIVATE_SCROLL);
}
