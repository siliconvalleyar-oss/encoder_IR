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
 * @brief Resultado de la calibración de topes, listo para arrancar una CNC.
 */
struct LimitSearchResult {
    /** @brief Pasos desde el inicio de la búsqueda hasta el tope derecho. */
    int right_steps = 0;
    /** @brief Pasos entre el tope derecho y el izquierdo (recorrido útil). */
    int left_steps = 0;
    /** @brief true si se encontraron ambos topes y el eje quedó en el origen. */
    bool ok = false;
};

/**
 * @brief Calibra los topes derecho e izquierdo y deja el eje en el origen.
 * @details Avanza rápido (con rampa de arranque) hasta el tope derecho; al
 * detectarlo invierte el sentido y busca el tope izquierdo; aproxima despacio
 * ambos bordes para calibrarlos y, por último, vuelve al tope derecho para
 * dejar la máquina en un origen conocido (home), con el sensor libre.
 * @param config Velocidades de búsqueda y tope de pasos.
 * @param status Callback opcional para informar del avance (p. ej. a la OLED).
 * @return Tope derecho, recorrido útil hasta el izquierdo y estado final.
 */
LimitSearchResult find_limits(const LimitSearchConfig& config,
                              LimitStatusCallback status = nullptr);

#endif // LIMIT_SEARCH_HPP
