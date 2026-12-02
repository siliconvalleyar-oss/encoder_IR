/**
 * @file StepperMotor.cpp
 * @brief Control de motor paso a paso con controlador A4988.
 *
 * @details Módulo para controlar un motor paso a paso A4988 conectado a
 * los GPIO de Raspberry Pi. En ARM (RPi nativa o cross) usa bcm2835 para
 * acceder al hardware. En compilación x86 usa funciones stub que imprimen el
 * estado sin acceder al hardware.
 *
 * @author Proyecto BASIC
 * @version 1.0.0
 */

#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <iostream>

// --- Definiciones de pines (numeración GPIO de la Raspberry Pi) ---
static constexpr int PIN_STEP = 20;
static constexpr int PIN_DIR   = 21;
static constexpr int PIN_IR    = 4;

// --- Configuración del motor ---
/** @brief Número de pasos por vuelta completa del motor (NEMA 17 estándar). */
static constexpr int STEPS_PER_REV = 200;

// Estados lógicos
#ifndef HIGH
#define HIGH 1
#endif
#ifndef LOW
#define LOW  0
#endif

// En ARM (32 o 64 bits) usamos bcm2835; en x86, stubs de simulación.
#if defined(__arm__) || defined(__aarch64__)
  #define STEPPER_USE_BCM2835 1
  #include <bcm2835.h>
#else
  #define STEPPER_USE_BCM2835 0
#endif

// --- Inicialización -----------------------------------------------------------

bool stepper_motor_init() {
#if STEPPER_USE_BCM2835
    if (!bcm2835_init()) {
        std::printf("[STEP] Error: bcm2835_init() falló (¿ejecutar con sudo?).\n");
        return false;
    }
    bcm2835_gpio_fsel(PIN_STEP, BCM2835_GPIO_FSEL_OUTP);
    bcm2835_gpio_fsel(PIN_DIR, BCM2835_GPIO_FSEL_OUTP);
    bcm2835_gpio_fsel(PIN_IR, BCM2835_GPIO_FSEL_INPT);
    bcm2835_gpio_write(PIN_STEP, LOW);
    bcm2835_gpio_write(PIN_DIR, LOW);
    std::printf("[STEP] Motor inicializado (GPIO%d=STEP, GPIO%d=DIR, GPIO%d=IR).\n",
                PIN_STEP, PIN_DIR, PIN_IR);
#else
    std::printf("[STUB] Inicializando motor paso a paso...\n");
    std::printf("[STEP] Configurando PIN_STEP=%d como salida.\n", PIN_STEP);
    std::printf("[STEP] Configurando PIN_DIR=%d como salida.\n", PIN_DIR);
    std::printf("[IR]    Configurando PIN_IR=%d como entrada.\n", PIN_IR);
#endif
    return true;
}

// --- Dirección y paso ---------------------------------------------------------

void stepper_set_direction(bool dir) {
#if STEPPER_USE_BCM2835
    bcm2835_gpio_write(PIN_DIR, dir ? HIGH : LOW);
#else
    std::printf("[DIR] Estableciendo dirección: %s\n",
                dir ? "HIGH (un sentido)" : "LOW (otro sentido)");
#endif
    (void)dir; // evitado warning en modo simulación
}

void stepper_step(int delay_us) {
#if STEPPER_USE_BCM2835
    bcm2835_gpio_write(PIN_STEP, HIGH);
    bcm2835_delayMicroseconds(static_cast<uint32_t>(delay_us));
    bcm2835_gpio_write(PIN_STEP, LOW);
    bcm2835_delayMicroseconds(static_cast<uint32_t>(delay_us));
#else
    std::printf("[STEP] Generando pulso HIGH -> LOW (delay=%dus).\n", delay_us);
    (void)delay_us;
#endif
}

void stepper_move(int steps, int delay_us) {
    std::printf("[MOVE] Moviendo %d pasos con delay %dus por paso.\n", steps, delay_us);
    for (int i = 0; i < std::abs(steps); ++i) {
        stepper_step(delay_us);
    }
    std::printf("[MOVE] Movimiento completado.\n");
}

// --- Sensor IR ----------------------------------------------------------------

bool stepper_read_ir() {
#if STEPPER_USE_BCM2835
    // Sensor activo en LOW.
    return bcm2835_gpio_lev(PIN_IR) == LOW;
#else
    // En simulación, alternamos para probar el flujo.
    static bool simulated_state = false;
    simulated_state = !simulated_state; // toggle para testing
    std::printf("[IR]   Leyendo sensor GPIO4: %s\n",
                simulated_state ? "LOW (activado)" : "HIGH (inactivo)");
    return simulated_state; // LOW = activado
#endif
}

int stepper_calibrate(int delay_us) {
    std::printf("=== Calibración del motor ===\n");
    std::printf("Moviendo hasta activar sensor IR (GPIO%d)...\n", PIN_IR);

    int steps = 0;
    const int max_steps = 500;

    while (steps < max_steps) {
        stepper_step(delay_us);
        ++steps;

        if (stepper_read_ir()) {
            std::printf("Sensor IR activado después de %d pasos.\n", steps);
            return steps;
        }
    }

    std::printf("Advertencia: No se activó el sensor IR después de %d pasos.\n", max_steps);
    return -1;
}

void stepper_print_status(int steps) {
    std::printf("Pasos dados: %d | Vueltas aproximadas: %.2f\n",
                steps, static_cast<double>(steps) / STEPS_PER_REV);
}

// Función principal de demostración
void stepper_demo() {
    std::printf("\n--- Demo del motor paso a paso ---\n");

    if (!stepper_motor_init()) {
        std::printf("Error: No se pudo inicializar el motor.\n");
        return;
    }

    // Mover 10 pasos hacia un sentido
    stepper_move(10, 1000); // 1000us = 1ms por paso = velocidad lenta

    // Calibrar (buscar sensor IR)
    int calibrated = stepper_calibrate(500);
    if (calibrated > 0) {
        stepper_print_status(calibrated);
    }

    // Leer sensor IR varias veces
    std::printf("\n--- Lectura de sensor IR ---\n");
    for (int i = 0; i < 5; ++i) {
        bool ir = stepper_read_ir();
        std::printf("Lectura %d: sensor %s\n", i + 1, ir ? "ACTIVADO (LOW)" : "INACTIVO (HIGH)");
    }

    std::printf("--- Fin demo ---\n");
}
