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
 * motor y el sensor IR. --step-delay <us>, --slow-delay <us>, --start-delay
 * <us> y --refresh <pasos> permiten ajustar sin recompilar la velocidad, la
 * calibración fina, la rampa de arranque y el refresco de la OLED.
 * La memoria se libera automáticamente al salir del main.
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
#include <cstdlib>

#include "Device_t.hpp"

/**
 * @brief Punto de entrada de la aplicación.
 * @param argc Número de argumentos de la línea de comandos.
 * @param argv Vector de argumentos de la línea de comandos.
 * @return Código de retorno del proceso (0 = éxito).
 */
int main(int argc, char* argv[]) {
    // Soporte de argumentos:
    //   --version / -v    : solo muestra la versión y termina.
    //   --fill            : enciende toda la pantalla (validación visual blanca).
    //   --limits          : busca los límites de carrera con el sensor IR.
    //   --step-delay <us>  : retardo entre pasos del motor.
    //   --slow-delay <us>  : retardo de la calibración fina.
    //   --start-delay <us> : retardo inicial de la rampa de arranque.
    //   --refresh <pasos>  : cada cuántos pasos se refresca la OLED.
    bool showVersion = false;
    bool fillMode = false;
bool limitsMode = false;
bool continuousMode = false;
int stepDelayUs = 400;
int slowDelayUs = 1500;
int startDelayUs = 2000;
int displayEvery = 600;
int calibrationTolerance = 5;  // Tolerancia de vueltas para considerar "correcto"
int minSteps = 10;             // Pasos mínimos para considerar calibración exitosa
for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0 || std::strcmp(argv[i], "-v") == 0) {
            showVersion = true;
        } else if (std::strcmp(argv[i], "--fill") == 0) {
            fillMode = true;
        } else if (std::strcmp(argv[i], "--limits") == 0) {
            limitsMode = true;
        } else if (std::strcmp(argv[i], "--continuous") == 0) {
            continuousMode = true;
        } else if (std::strcmp(argv[i], "--step-delay") == 0 && i + 1 < argc) {
            stepDelayUs = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--slow-delay") == 0 && i + 1 < argc) {
            slowDelayUs = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--start-delay") == 0 && i + 1 < argc) {
            startDelayUs = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--refresh") == 0 && i + 1 < argc) {
            displayEvery = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--calibration-tolerance") == 0 && i + 1 < argc) {
            calibrationTolerance = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--min-steps") == 0 && i + 1 < argc) {
            minSteps = std::atoi(argv[++i]);
        }
    }

    // Crea el dispositivo (incluye la pantalla OLED) con memoria gestionada.
    auto device = std::make_unique<Device::Device_t>();
    device->setStepDelayUs(stepDelayUs);
    device->setSlowDelayUs(slowDelayUs);
    device->setStartDelayUs(startDelayUs);
    device->setDisplayEvery(displayEvery);
    device->setCalibrationTolerance(calibrationTolerance);
    device->setMinSteps(minSteps);

    // Búsqueda de límites: motor, sensor y estado en la OLED.
    if (limitsMode) {
        return device->runLimits();
    }

    // run() se encarga de: OLEDbegin() -> dibujar -> cerrar (acceso I2C vía /dev/i2c).
    if (fillMode) {
        return device->fillWhite();
    }

    if (continuousMode) {
        return device->runContinuous();
    }

    return device->run(showVersion);
}
