/**
 * @file LimitSearch.hpp
 * @brief Tipos compartidos de la búsqueda de límites de carrera.
 *
 * @details Declara los parámetros de la búsqueda, el callback de avance y la
 * función find_limits(), implementada en StepperMotor.cpp. Se separa de
 * Device_t.hpp para que el motor no dependa de la pantalla OLED.
 *
 * @author Proyecto BASIC (Raspberry Pi)
 * @version 1.0.0
 */

#ifndef LIMIT_SEARCH_HPP
#define LIMIT_SEARCH_HPP

#include <utility>

/**
 * @brief Parámetros de la búsqueda de límites de carrera.
 */
struct LimitSearchConfig {
    /** @brief Retardo del avance rápido, en microsegundos. */
    int fast_delay_us = 400;
    /** @brief Retardo de la aproximación fina (calibración), en microsegundos. */
    int slow_delay_us = 1500;
    /** @brief Retardo inicial de la rampa de arranque, en microsegundos. */
    int start_delay_us = 2000;
    /** @brief Máximo de pasos a probar en cada sentido. */
    int max_steps = 25000;
};

/**
 * @brief Notificación del avance de la búsqueda de límites.
 * @param phase Nombre de la fase en curso ("Avance", "Inverso", ...).
 * @param steps Pasos dados en la fase actual.
 * @param limit1 Pasos del límite 1 ya detectado (0 si aún no).
 * @param limit2 Pasos del límite 2 ya detectado (0 si aún no).
 */
using LimitStatusCallback = void (*)(const char* phase, int steps, int limit1,
                                     int limit2);

/**
 * @brief Busca los límites de carrera del motor con el sensor IR.
 * @details Avanza rápido (con rampa de arranque) hasta el primer tope; al
 * detectarlo invierte el sentido y busca el final de carrera opuesto; por
 * último retrocede y se aproxima despacio hasta el borde del sensor para
 * calibrar la posición.
 * @param config Velocidades de búsqueda y tope de pasos.
 * @param status Callback opcional para informar del avance (p. ej. a la OLED).
 * @return Par {pasos hasta el límite 1, pasos hasta el límite 2}.
 */
std::pair<int, int> find_limits(const LimitSearchConfig& config,
                                LimitStatusCallback status = nullptr);

#endif // LIMIT_SEARCH_HPP
