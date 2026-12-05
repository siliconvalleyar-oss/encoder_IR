/**
 * @file Device_t.hpp
 * @brief Clase principal del dispositivo que controla la pantalla OLED SSD1306.
 *
 * @details Define la clase Device::Device_t que encapsula la inicialización y el
 * uso básico de la pantalla OLED (acceso I2C por /dev/i2c-N). Permite mostrar
 * información por consola y en el display, así como manejar el argumento --version.
 *
 * @author Proyecto BASIC (Raspberry Pi)
 * @version 1.1.0
 */

#ifndef DEVICE_T_HPP
#define DEVICE_T_HPP

// La biblioteca OLED define una macro global "swap(a,b)" (en
// SSD1306_OLED_graphics.hpp) que interfiere con std::swap de la STL. Para
// evitarlo incluimos primero las cabeceras de la STL y, tras los includes de
// la librería OLED, anulamos dicha macro con #undef swap.
#include <memory>
#include <cstdint>
#include <string>
#include <utility>

// Incluye la cabecera de la pantalla OLED (SSD1306), que usa la capa I2C Linux.
#include "SSD1306_OLED.hpp"

// Anula la macro swap definida por la librería OLED para no romper std::swap.
#ifdef swap
#undef swap
#endif

// Parámetros y declaración de la búsqueda de límites (implementada en
// StepperMotor.cpp).
#include "LimitSearch.hpp"

/**
 * @namespace Device
 * @brief Espacio de nombres que agrupa los componentes de alto nivel del dispositivo.
 */
namespace Device {

/**
 * @class Device_t
 * @brief Encapsula el ciclo de vida y el funcionamiento de la pantalla OLED.
 *
 * @details La clase crea internamente un objeto SSD1306 con memoria gestionada
 * automáticamente (unique_ptr). El método run() inicializa el display y dibuja
 * una serie de elementos básicos (texto, rectángulos, círculos) como demostración.
 */
class Device_t {
public:
    /** @brief Ancho del display en píxeles. */
    static constexpr int16_t OLED_WIDTH = 128;
    /** @brief Alto del display en píxeles. */
    static constexpr int16_t OLED_HEIGHT = 64;

    /**
     * @brief Constructor de la clase.
     * @details Crea la instancia de la pantalla OLED con las dimensiones del display.
     */
    Device_t();

    /**
     * @brief Destructor de la clase.
     * @details Apaga la pantalla OLED antes de liberar la memoria.
     */
    ~Device_t();

    // Elimina copia y asignación para evitar dobles liberaciones del display.
    Device_t(const Device_t&) = delete;
    Device_t& operator=(const Device_t&) = delete;

    /**
     * @brief Ejecuta la lógica principal del dispositivo.
     * @param showVersion Si es true, solo muestra la versión y termina.
     * @return Código de salida (0 = éxito).
     */
    int run(bool showVersion = false);

    /**
     * @brief Ejecuta la demostración principal del display.
     * @return Código de salida (0 = éxito).
     */
    int runDemo();

    /**
     * @brief Ajusta el retardo entre pasos del motor.
     * @param us Microsegundos entre pasos (se limita a 50..20000).
     */
    void setStepDelayUs(int us);

    /**
     * @brief Ajusta cada cuántos pasos se refresca la OLED.
     * @param steps Pasos entre refrescos (se limita a 1..100000).
     */
    void setDisplayEvery(int steps);

    /**
     * @brief Ajusta el retardo de la aproximación fina de calibración.
     * @param us Microsegundos entre pasos (se limita a 200..100000).
     */
    void setSlowDelayUs(int us);

    /**
     * @brief Ajusta el retardo inicial de la rampa de arranque.
     * @param us Microsegundos entre pasos (se limita a 200..100000).
     */
    void setStartDelayUs(int us);
    /**
     * @brief Ajusta la tolerancia de calibración de vueltas.
     * @param tolerance Tolerancia máxima de diferencia de pasos por vuelta (ej. 5 = ±5 pasos)
     */
    void setCalibrationTolerance(int tolerance);
    /**
     * @brief Ajusta el mínimo de pasos para considerar calibración exitosa.
     * @param steps Mínimo de pasos detectados para éxito
     */
    void setMinSteps(int steps);

    /**
     * @brief Busca los límites de carrera mostrando el avance en la OLED.
     * @details Inicializa el motor y el display (si responde) y ejecuta
     * find_limits(), refrescando la pantalla con la fase, los pasos y los
     * límites detectados. Al terminar deja la posición calibrada en pantalla.
     * @return Código de salida (0 = éxito).
     */
    int runLimits();

    /**
     * @brief Ejecuta el motor en giro continuo con reversa en cada flanco del sensor IR.
     * @details El motor da un paso a la vez, sin pausas entre pasos. Cada flanco de
     * subida del sensor IR (LOW -> HIGH) invierte la dirección; mientras la señal
     * siga activa el sentido no cambia, así el eje no oscila. El bucle continúa hasta
     * recibir SIGINT/SIGTERM (Ctrl+C).
     * @return Código de salida (0 = éxito).
     */
    int runContinuous();

    /**
     * @brief Enciende todos los píxeles de la pantalla (vacía en blanco).
     * @details Útil para validar visualmente que el display muestra contenido
     * (patrón inconfundible de pantalla completa). Mantiene la imagen visible
     * unos segundos antes de salir.
     * @return Código de salida (0 = éxito).
     */
    int fillWhite();

    /**
     * @brief Devuelve la versión de la aplicación compilada.
     * @return Cadena con el número de versión.
     */
    std::string version() const;

private:
    /**
     * @brief Muestra la versión por consola.
     */
    void printVersion() const;

    /**
     * @brief Dibuja una demostración básica en la pantalla OLED.
     * @details Escribe el título y dibuja formas geométricas básicas.
     */
    void drawBasicDemo();

    /** @brief Instancia de la pantalla OLED (memoria gestionada automáticamente). */
    std::unique_ptr<SSD1306> oled_;

    /** @brief Indica si el display se inicializó (para apagado seguro en destructor). */
    bool hwReady_ = false;

    /** @brief Retardo entre pasos del motor, en microsegundos. */
    int step_delay_us_ = 400;

    /** @brief Pasos entre cada refresco de la OLED. */
    int display_every_ = 600;

    /** @brief Retardo de la aproximación fina de calibración, en microsegundos. */
    int slow_delay_us_ = 1500;

    /** @brief Retardo inicial de la rampa de arranque, en microsegundos. */
    int start_delay_us_ = 2000;
    /**
     * @brief Tolerancia de calibración de vueltas.
     * @brief Máximo número de pasos permitidos de diferencia entre vueltas consecutivas.
     */
    int calibration_tolerance_ = 5;

    /**
     * @brief Mínimos pasos para considerar calibración exitosa.
     * @brief Número mínimo de pasos que deben detectarse para considerar la calibración completada.
     */
    int min_steps_ = 10;
};

} // namespace Device

#endif // DEVICE_T_HPP
