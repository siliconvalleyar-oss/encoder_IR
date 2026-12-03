/**
 * @file main.cpp
 * @brief Punto de entrada principal de la aplicación BASIC para Raspberry Pi.
 *
 * @details Punto de entrada que integra el funcionamiento de la pantalla OLED
 * SSD1306. Crea una instancia de Device::Device_t mediante un unique_ptr y
 * ejecuta su método run(), que inicializa el display (acceso I2C por /dev/i2c-N)
 * y dibuja la demostración básica en la pantalla.
 *
 * Si se pasa el argumento --version, solo se muestra la versión sin tocar el
 * hardware. Con --limits se ejecuta la búsqueda de límites de carrera con el
 * motor y el sensor IR. La memoria se libera automáticamente al salir del main.
 *
 * Ejecución recomendada (necesita permisos de root para acceder a /dev/i2c-*):
 *     sudo ./bin/App
 *     sudo ./bin/App --version
 *
 * @author Proyecto BASIC (Raspberry Pi)
 * @version 1.1.0
 */

#include <memory>
#include <cstring>
#include <cstdio>

#include "Device_t.hpp"

// Funciones del motor paso a paso definidas en StepperMotor.cpp.
extern bool stepper_motor_init();

/**
 * @brief Punto de entrada de la aplicación.
 * @param argc Número de argumentos de la línea de comandos.
 * @param argv Vector de argumentos de la línea de comandos.
 * @return Código de retorno del proceso (0 = éxito).
 */
int main(int argc, char* argv[]) {
    // Soporte de argumentos:
    //   --version / -v : solo muestra la versión y termina.
    //   --fill         : enciende toda la pantalla (validación visual blanca).
    //   --limits       : busca los límites de carrera con el sensor IR.
    bool showVersion = false;
    bool fillMode = false;
    bool limitsMode = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0 || std::strcmp(argv[i], "-v") == 0) {
            showVersion = true;
        } else if (std::strcmp(argv[i], "--fill") == 0) {
            fillMode = true;
        } else if (std::strcmp(argv[i], "--limits") == 0) {
            limitsMode = true;
        }
    }

    // Búsqueda de límites: solo motor y sensor, sin tocar la pantalla OLED.
    if (limitsMode) {
        if (!stepper_motor_init()) {
            std::printf("Error: no se pudo inicializar el motor paso a paso.\n");
            return 1;
        }
        const auto limits = find_limits(200, 25000);
        std::printf("Límite 1: %d pasos | Límite 2: %d pasos\n",
                    limits.first, limits.second);
        return 0;
    }

    // Crea el dispositivo (incluye la pantalla OLED) con memoria gestionada.
    // run() se encarga de: OLEDbegin() -> dibujar -> cerrar (acceso I2C vía /dev/i2c).
    auto device = std::make_unique<Device::Device_t>();
    if (fillMode) {
        return device->fillWhite();
    }
    
    return device->run(showVersion);
}
