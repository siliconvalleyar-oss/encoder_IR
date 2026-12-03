// StepperMotor.cpp - Control de motor paso a paso A4988 con pin IR lógica HIGH activa
// Compilado nativo para Raspberry Pi 2W con bcm2835

#include <cstdio>
#include <cstdlib>
#include <utility>
#include <unistd.h>
#include <iostream>

// --- Modo simulación x86 (sin hardware RPi) ---
// Cuando se compila con -DBCM2835_SIMULATION (ej. en compilación cruzada x86),
// estas funciones son stubs que no acceden al hardware pero permiten compilar.

#ifdef BCM2835_SIMULATION

// Valores por defecto para modo simulación
static constexpr int PIN_STEP = 20;
static constexpr int PIN_DIR   = 21;
static constexpr int PIN_EN    = 26;
static constexpr int PIN_IR    = 4;
static constexpr int STEPS_PER_REV = 200;

// Inicializar controlador (simulación: siempre exitoso)
bool stepper_motor_init() {
    std::printf("[sim] bcm2835_init simulado - hardware no disponible\n");
    return true;
}

// Cerrar controlador (simulación)
void stepper_motor_close() {
    std::printf("[sim] bcm2835_close simulado\n");
}

// Establecer dirección del motor (simulación)
void stepper_set_direction(bool dir) {
    std::printf("[sim] Dirección: %s (simulación)\n", dir ? "HIGH" : "LOW");
}

// Generar pulso de paso (simulación - no hace nada visible)
void stepper_step(int delay_us) {
    // En simulación, solo registramos el pulso, no afecta hardware
    (void)delay_us; // evitar warning de variable sin usar
    std::printf("[sim] Paso de motor (delay=%dus simulado)\n", delay_us);
}

// Mover pasos (simulación)
void stepper_move(int steps, int delay_us) {
    std::printf("[sim] Moviendo %d pasos con delay %dus por paso (simulación)\n", steps, delay_us);
    for (int i = 0; i < std::abs(steps); ++i) {
        stepper_step(delay_us);
    }
    std::printf("[sim] Movimiento completado (simulación)\n");
}

// Leer estado sensor IR (simulación: alterna entre HIGH y LOW estático)
bool stepper_read_ir() {
    // En simulación estática, retorna LOW (no hay objeto)
    // Podría alternar si se desea, pero mantén simple para debugging
    static bool ir_state = false;
    ir_state = !ir_state; // toggle cada llamada para simulación
    return ir_state;
}

// Buscar límites de carrera (simulación). Misma interfaz y mismas fases que la
// versión real para que Device_t pueda enlazar en ambos modos.
std::pair<int, int> find_limits(int delay_us, int max_steps_search) {
    std::printf("=== Búsqueda de límites de carrera (simulación) ===\n");
    (void)delay_us;
    (void)max_steps_search;

    // Fase 1: avance rápido hasta el primer tope.
    stepper_set_direction(true);
    const int steps_to_limit1 = 42;
    std::printf("Límite 1 detectado a %d pasos (rápido, simulación)\n",
                steps_to_limit1);

    // Fase 2: inversión de sentido y búsqueda del tope contrario.
    stepper_set_direction(false);
    const int steps_to_limit2 = 158;
    std::printf("Límite 2 detectado a %d pasos (rápido, simulación)\n",
                steps_to_limit2);

    // Fases 3 y 4: retroceso y aproximación lenta hasta el borde (calibración).
    stepper_set_direction(true);
    stepper_set_direction(false);
    const int steps_calibration = 12;
    std::printf("Calibrado con aproximación lenta de %d pasos (simulación)\n",
                steps_calibration);

    std::printf("=== Búsqueda completada ===\n");
    return std::make_pair(steps_to_limit1, steps_to_limit2);
}

// Calibrar motor (simulación)
int stepper_calibrate(int delay_us) {
    std::printf("=== Calibración del motor (simulación) ===\n");
    std::printf("Moviendo hasta activar sensor IR (GPIO4) - simulación...\n");
    int steps = 0;
    const int max_steps = 500;
    while (steps < max_steps) {
        stepper_step(delay_us);
        ++steps;
        if (stepper_read_ir()) {
            std::printf("Sensor IR activado (HIGH) después de %d pasos - objeto detectado! (simulación)\n", steps);
            return steps;
        }
    }
    std::printf("Advertencia: No se activó el sensor IR después de %d pasos (simulación).\n", max_steps);
    return -1;
}

void stepper_print_status(int steps) {
    std::printf("Pasos dados: %d | Vueltas aproximadas: %.2f (simulación)\n",
                steps, static_cast<double>(steps) / 200);
}

void stepper_demo() {
    std::printf("\n--- Demo del motor paso a paso (simulación) ---\n");
    std::printf("Nota: Sin hardware real, motor no gira físicamente.\n");
    std::printf("Lógica: HIGH = objeto pasando, LOW = sin objeto\n");
    std::printf("Ejecutando búsqueda de límites simulada...\n");

    // En simulación, alternate el estado del sensor para simular encontrar límites
    static bool dir = true;
    stepper_set_direction(dir);
    dir = !dir; // cambiar dirección próxima vez

    // Mover pasos simulados "hacia" el límite
    for (int i = 0; i < 10; ++i) {
        stepper_step(1000);
    }

    // "Encontrar" límites simulados (valores fijos para demo)
    std::printf("Límite 1 (simulación): 42 pasos\n");
    std::printf("Límite 2 (simulación): 158 pasos\n");
    std::printf("--- Fin demo simulado ---\n");
}

// Inicializar bcm2835 wrapper (simulación)
void init_bcm2835_wrapper() {
    std::printf("bcm2835 wrapper simulado - hardware no disponible en esta plataforma\n");
}

#else

// --- Implementaciones reales para RPi con bcm2835 ---

#include <bcm2835.h>

static constexpr int PIN_STEP = 20;
static constexpr int PIN_DIR   = 21;
static constexpr int PIN_EN    = 26;   // Enable del driver A4988 / módulo Pololu
static constexpr int PIN_IR    = 4;    // Sensor IR - ACTIVO ALTO: HIGH = objeto pasando
static constexpr int STEPS_PER_REV = 200;

// Búsqueda de límites: retardo corto = avance rápido; retardo largo =
// aproximación fina para localizar el borde exacto del sensor.
static constexpr int LIMIT_FAST_DELAY_US = 200;
static constexpr int LIMIT_SLOW_DELAY_US = 1500;

// Inicializar el controlador bcm2835
bool stepper_motor_init() {
    if (!bcm2835_init()) {
        std::printf("Error: No se pudo inicializar bcm2835.\n");
        return false;
    }
    
    // Configurar pin EN (Enable) como salida y poner LOW para activar driver
    bcm2835_gpio_fsel(PIN_EN, BCM2835_GPIO_FSEL_OUTP);
    bcm2835_gpio_write(PIN_EN, LOW);  // LOW = Enable motor activo
    std::printf("[bcm2835] Enable pin PIN_EN=%d puesto LOW (motor activado)\n", PIN_EN);
    
    // Configurar pin STEP como salida
    bcm2835_gpio_fsel(PIN_STEP, BCM2835_GPIO_FSEL_OUTP);
    // Configurar pin DIR como salida
    bcm2835_gpio_fsel(PIN_DIR, BCM2835_GPIO_FSEL_OUTP);
    // Configurar pin IR como entrada
    bcm2835_gpio_fsel(PIN_IR, BCM2835_GPIO_FSEL_INPT);
    // Establecer dirección inicial (sentido horario)
    bcm2835_gpio_write(PIN_DIR, HIGH);
    
    std::printf("[bcm2835] Motor inicializado - PIN_STEP=%d, PIN_DIR=%d, PIN_EN=%d, PIN_IR=%d\n", PIN_STEP, PIN_DIR, PIN_EN, PIN_IR);
    return true;
}

// Establecer dirección del motor
void stepper_set_direction(bool dir) {
    if (dir) {
        bcm2835_gpio_write(PIN_DIR, HIGH);
    } else {
        bcm2835_gpio_write(PIN_DIR, LOW);
    }
    std::printf("[bcm2835] Dirección: %s\n", dir ? "HIGH (un sentido)" : "LOW (otro sentido)");
}

// Generar un pulso de paso con delay_us microsegundos de delay
void stepper_step(int delay_us) {
    bcm2835_gpio_write(PIN_STEP, HIGH);
    delayMicroseconds(delay_us / 2); // Mitad del delay en alto
    bcm2835_gpio_write(PIN_STEP, LOW);
    delayMicroseconds(delay_us / 2); // Mitad del delay en bajo
}

// Mover un número de pasos con delay_us por paso
void stepper_move(int steps, int delay_us) {
    std::printf("[bcm2835] Moviendo %d pasos con delay %dus por paso\n", steps, delay_us);
    for (int i = 0; i < std::abs(steps); ++i) {
        stepper_step(delay_us);
    }
    std::printf("[bcm2835] Movimiento completado.\n");
}

// Leer estado del sensor IR GPIO4 - LÓGICA ACTIVA ALTO
// HIGH = objeto pasando la barrera (SEÑAL ACTIVA)
// LOW = no pasando la barrera
bool stepper_read_ir() {
    // Sensor activo en HIGH: HIGH = objeto pasando la barrera.
    return bcm2835_gpio_lev(PIN_IR) == HIGH;
}

// Calibrar motor hasta encontrar el sensor IR
int stepper_calibrate(int delay_us) {
    std::printf("=== Calibración del motor ===\n");
    std::printf("Moviendo hasta activar sensor IR (GPIO4)...\n");
    std::printf("Lógica: HIGH = objeto pasando barrera, LOW = sin objeto\n");

    int steps = 0;
    const int max_steps = 500;

    while (steps < max_steps) {
        stepper_step(delay_us);
        ++steps;

        // Detectar HIGH como activación (según tu descripción)
        if (stepper_read_ir()) {  // Retorna true cuando HIGH (objeto pasando)
            std::printf("Sensor IR activado (HIGH) después de %d pasos - objeto detectado!\n", steps);
            return steps;
        }
        
        // Opcional: mostrar estado cada 50 pasos para debugging
        if (steps % 50 == 0) {
            std::printf("Pasos: %d | IR estado: %s\n", steps, 
                        stepper_read_ir() ? "HIGH (objeto)" : "LOW (sin objeto)");
        }
    }

    std::printf("Advertencia: No se activó el sensor IR después de %d pasos.\n", max_steps);
    return -1;
}

// Buscar límites de carrera (homing):
//   1. Avance rápido hasta detectar el primer tope con el sensor.
//   2. Al detectarlo, invierte el sentido y busca el final de carrera opuesto,
//      esperando primero a que el sensor se libere.
//   3. Retrocede despacio para salir del tope.
//   4. Avanza despacio hasta el borde exacto del sensor (calibración fina).
// Retorna par {pasos hasta el límite 1, pasos hasta el límite 2}.
std::pair<int, int> find_limits(int delay_us, int max_steps_search) {
    const int fast_delay = (delay_us > 0) ? delay_us : LIMIT_FAST_DELAY_US;
    const int slow_delay = (fast_delay < LIMIT_SLOW_DELAY_US) ? LIMIT_SLOW_DELAY_US
                                                             : fast_delay;

    std::printf("=== Búsqueda de límites de carrera ===\n");
    std::printf("Avance rápido: %d us/paso | Calibración fina: %d us/paso\n",
                fast_delay, slow_delay);

    // Fase 1: avance rápido hasta el primer tope.
    stepper_set_direction(true);
    int steps_to_limit1 = 0;
    bool found1 = false;
    while (steps_to_limit1 < max_steps_search) {
        stepper_step(fast_delay);
        ++steps_to_limit1;
        if (stepper_read_ir()) {
            found1 = true;
            break;
        }
    }
    if (!found1) {
        std::printf("No se encontró el límite 1 en %d pasos; motor detenido.\n",
                    max_steps_search);
        return std::make_pair(0, 0);
    }
    std::printf("Límite 1 detectado a %d pasos (rápido).\n", steps_to_limit1);

    // Fase 2: invertir el sentido y buscar el tope contrario. Primero hay que
    // salir del tope actual (IR -> LOW) para no confundirlo con el de enfrente.
    stepper_set_direction(false);
    int steps_to_limit2 = 0;
    bool released = false;
    bool found2 = false;
    while (steps_to_limit2 < max_steps_search) {
        stepper_step(fast_delay);
        ++steps_to_limit2;
        const bool ir = stepper_read_ir();
        if (!released) {
            released = !ir;
        } else if (ir) {
            found2 = true;
            break;
        }
    }
    if (!found2) {
        std::printf("No se encontró el límite 2 en %d pasos; motor detenido.\n",
                    max_steps_search);
        return std::make_pair(steps_to_limit1, 0);
    }
    std::printf("Límite 2 detectado a %d pasos del punto de inversión (rápido).\n",
                steps_to_limit2);

    // Fase 3: retroceso lento para salir del tope antes de la aproximación fina.
    stepper_set_direction(true);
    int backoff_steps = 0;
    while (backoff_steps < max_steps_search && stepper_read_ir()) {
        stepper_step(slow_delay);
        ++backoff_steps;
    }

    // Fase 4: aproximación lenta hasta el borde del sensor (calibración).
    stepper_set_direction(false);
    int calibration_steps = 0;
    while (calibration_steps < max_steps_search && !stepper_read_ir()) {
        stepper_step(slow_delay);
        ++calibration_steps;
    }
    std::printf("Calibrado: retroceso de %d pasos y aproximación fina de %d pasos.\n",
                backoff_steps, calibration_steps);

    std::printf("=== Búsqueda completada ===\n");
    return std::make_pair(steps_to_limit1, steps_to_limit2);
}

void stepper_print_status(int steps) {
    std::printf("Pasos dados: %d | Vueltas aproximadas: %.2f\n",
                steps, static_cast<double>(steps) / STEPS_PER_REV);
}

// Demo principal para modo RPi real
void stepper_demo() {
    std::printf("\n--- Demo del motor paso a paso (RPi real) ---\n");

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
        std::printf("¡Objeto detectado por el sensor IR!\n");
    }

    // Leer sensor IR varias veces
    std::printf("\n--- Lectura de sensor IR ---\n");
    for (int i = 0; i < 5; ++i) {
        bool ir = stepper_read_ir();
        std::printf("Lectura %d: sensor %s\n", i + 1, ir ? "HIGH (objeto pasando)" : "LOW (sin objeto)");
    }

    // Buscar límites de carrera
    std::printf("\n--- Búsqueda de límites de carrera ---\n");
    auto [lim1, lim2] = find_limits(LIMIT_FAST_DELAY_US, 25000);
    std::printf("Límite 1: %d pasos, Límite 2: %d pasos\n", lim1, lim2);

    std::printf("--- Fin demo ---\n");
}

// Inicializar bcm2835 al inicio (Llamar una vez en main)
void init_bcm2835_wrapper() {
    if (!bcm2835_init()) {
        std::printf("Error crítico: bcm2835_init falló. Motor desactivado.\n");
    } else {
        std::printf("bcm2835 initialized OK\n");
    }
}

#endif // BCM2835_SIMULATION