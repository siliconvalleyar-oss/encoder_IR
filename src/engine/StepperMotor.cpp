// StepperMotor.cpp - Control de motor paso a paso A4988 con pin IR lógica HIGH activa
// Compilado nativo para Raspberry Pi 2W con bcm2835

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <unistd.h>
#include <iostream>

// Configuración, callback y declaración de find_limits().
#include "LimitSearch.hpp"

// --- Modo simulación x86 (sin hardware RPi) ---
// Cuando se compila con -DBCM2835_SIMULATION (ej. en compilación cruzada x86),
// estas funciones son stubs que no acceden al hardware pero permiten compilar.

#ifdef BCM2835_SIMULATION

// Valores por defecto para modo simulación
static constexpr int PIN_STEP = 20;
static constexpr int PIN_DIR   = 21;
static constexpr int PIN_EN    = 26;   // GPIO26 Enable del driver A4988 / módulo Poloru
static constexpr int PIN_IR    = 19;   // GPIO19 Sensor IR - ACTIVO ALTO: HIGH = objeto pasando
static constexpr int STEPS_PER_REV = 200;

// Estado de la máquina de búsqueda de límites
// Contador de pasos y variables de flanco detection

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

// Leer estado sensor límite (simulación: alterna entre HIGH y LOW estático)
bool stepper_read_limit() {
    // GPIO19 ahora es pin ENABLE, no hay sensor de límite físico en esta configuración
    // En simulación, no hay límite activo
    (void)PIN_EN; // evitar warning de variable sin usar
    return false;
}

// Buscar límites de carrera con dos sensores físicos (GPIO 4 y GPIO 19).
// - Límite 1: sensor en GPIO 4 (IR original, lógica activa HIGH)
// - Límite 2: sensor en GPIO 19 (límite contrario, lógica activa HIGH)
// El motor avanza, detecta el primer flanco de subida en GPIO 4, invierte y
// detecta el flanco de subida en GPIO 12, luego calibra y returns.
LimitSearchResult find_limits(const LimitSearchConfig& config,
                              LimitStatusCallback status) {
    std::printf("=== Búsqueda de límites con sensores GPIO4 y GPIO19 ===\n");
    (void)config;
    if (status) status("Fase 1: Avance inicial", 0, 0, 0);

    // --- Fase 1: avance rápido hasta detectar el tope en GPIO 4 ---
    stepper_set_direction(true);
    int steps_to_limit1 = 0;
    bool found1 = false;
    int delay = config.fast_delay_us > 0 ? config.fast_delay_us : 400;
    const int max_steps_search = config.max_steps > 0 ? config.max_steps : 25000;

    while (steps_to_limit1 < max_steps_search && !found1) {
        stepper_step(delay);
        ++steps_to_limit1;
        if (delay > config.fast_delay_us) {
            delay -= 25;
            if (delay < config.fast_delay_us) delay = config.fast_delay_us;
        }
        if (stepper_read_ir()) {     // sensor GPIO 4 activo HIGH
            found1 = true;
            break;
        }
        if (status && (steps_to_limit1 % 500) == 0) {
            status("Avance", steps_to_limit1, 0, 0);
        }
    }
    if (!found1) {
        std::printf("No se encontró el límite GPIO4 en %d pasos; motor detenido.\n",
                    max_steps_search);
        LimitSearchResult r{0, 0, false};
        return r;
    }
    std::printf("Límite 1 (GPIO4) detectado a %d pasos (rápido).\n", steps_to_limit1);
    if (status) status("Avance", steps_to_limit1, 0, 0);

    // --- Fase 2: inverter dirección y buscar tope en GPIO 19 ---
    stepper_set_direction(false);
    int steps_to_limit2 = 0;
    bool found2 = false;
    delay = config.fast_delay_us > 0 ? config.fast_delay_us : 400;

    bool released = false;
    while (steps_to_limit2 < max_steps_search && !found2) {
        stepper_step(delay);
        ++steps_to_limit2;
        if (delay > config.fast_delay_us) {
            delay -= 25;
            if (delay < config.fast_delay_us) delay = config.fast_delay_us;
        }
        // GPIO19 ahora es pin ENABLE, no hay sensor de límite físico
// El motor se activa/desactiva mediante el pin ENABLE (GPIO19)
        // Lógica: el motor está activo cuando GPIO19 está LOW
        // No hay detención por sensor de límite en esta configuración
        // (la búsqueda de límites se basa solo en el sensor IR GPIO12)
        if (status && released && (steps_to_limit2 % 500) == 0) {
            status("Inverso", steps_to_limit2, steps_to_limit1, 0);
        }
    }
    if (!found2) {
        std::printf("No se encontró el límite GPIO19 en %d pasos; motor detenido.\n",
                    max_steps_search);
        LimitSearchResult r{steps_to_limit1, 0, false};
        return r;
    }
    std::printf("Límite 2 (GPIO19) detectado a %d pasos (rápido).\n", steps_to_limit2);
    if (status) status("Fase 2: Inverso detectado", steps_to_limit2, steps_to_limit1, 0);

    // --- Fase 3: inverter dirección y buscar GPIO4 (regreso al ciclo completo),
    //         con hysteresis: no prestar atención a GPIO19 mientras buscamos GPIO4
    stepper_set_direction(true);
    int steps_to_limit3 = 0;
    bool found3 = false;
    delay = config.fast_delay_us > 0 ? config.fast_delay_us : 400;

    // Hysteresis: g_last_activated ya está en 2 (GPIO19), así que ignoramos GPIO19
    // mientras buscamos GPIO4. La lógica de released ya se encarga de no repetir.
    while (steps_to_limit3 < max_steps_search && !found3) {
        stepper_step(delay);
        ++steps_to_limit3;
        if (delay > config.fast_delay_us) {
            delay -= 25;
            if (delay < config.fast_delay_us) delay = config.fast_delay_us;
        }
        // Ignorar GPIO19 si fue el último activado (hysteresis)
        // y detectar GPIO4
        if (stepper_read_ir()) {     // sensor GPIO 4 activo HIGH
            found3 = true;
            break;
        }
        // Actualizar released para hysteresis hacia atrás
        released = !stepper_read_ir();
        if (status && (steps_to_limit3 % 500) == 0) {
            status("Retorno buscando GPIO4", steps_to_limit3, 0, 0);
        }
    }

    if (!found3) {
        std::printf("No se encontró GPIO4 en el retorno tras detectar GPIO19 (%d pasos).\n",
                    max_steps_search);
    } else {
        std::printf("GPIO4 re-detectado en el retorno tras %d pasos.\n", steps_to_limit3);
    }

    if (status) status("Fase 3: Retorno a GPIO4", steps_to_limit3, steps_to_limit1, steps_to_limit2);

    // --- Fase 4: retroceso lento para salir del tope ---
    stepper_set_direction(true);
    int backoff_steps = 0;
    while (backoff_steps < max_steps_search && stepper_read_ir()) {
        stepper_step(config.slow_delay_us > 0 ? config.slow_delay_us : 1500);
        ++backoff_steps;
    }

    // --- Fase 4: aproximación lenta hasta el borde de ambos sensores ---
    stepper_set_direction(false);
    int calibration_steps = 0;
    while (calibration_steps < max_steps_search &&
           !stepper_read_ir()) {
        stepper_step(config.slow_delay_us > 0 ? config.slow_delay_us : 1500);
        ++calibration_steps;
    }

    std::printf("Calibrado: retroceso %d pasos y aproximación fina %d pasos.\n",
                backoff_steps, calibration_steps);
    if (status) status("Calibración completada", calibration_steps, steps_to_limit1, steps_to_limit2);

    std::printf("=== Búsqueda completada ===\n");

    // Desactivar motor: poner ENABLE (GPIO19) en LOW para liberar el driver
    // Este código solo se ejecuta en hardware real de Raspberry Pi
    #ifndef BCM2835_SIMULATION
    bcm2835_gpio_write(PIN_EN, LOW);  // LOW = deshabilitar/liberar motor
    #endif

    // Motor desactivado: la búsqueda ha finalizado. El campo calibrado en limits.json indicará el resultado y liberará el driver GPIO19.

    LimitSearchResult result;
    // right_steps: GPIO4 (fase 1 y fase 3 de regreso)
    // left_steps: GPIO19 (fase 2)
    result.right_steps = steps_to_limit3 > 0 ? steps_to_limit3 : steps_to_limit1;
    result.left_steps  = steps_to_limit2;  // GPIO19 es el "izquierdo"
    result.ok = true;
    return result;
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
static constexpr int PIN_EN    = 26;   // GPIO26 Enable del driver A4988 / módulo Pololu
static constexpr int PIN_IR    = 19;   // GPIO19 Sensor IR - ACTIVO ALTO: HIGH = objeto pasando
static constexpr int STEPS_PER_REV = 200;

// Rampa de arranque: se parte de un retardo mayor y se acelera hasta el rápido
// para no perder pasos al arrancar desde parado.
static constexpr int LIMIT_RAMP_DELTA_US = 25;
// Ancho del pulso STEP (el A4988 pide >= 1 us; 2 us deja margen).
static constexpr int STEP_PULSE_US = 2;
// Separación mínima entre avisos de estado. Cada aviso refresca la OLED por
// I2C (~25 ms de parada), así que se limita por tiempo y no por pasos: con un
// aviso cada 500 pasos, a 400 us/paso tocaba uno cada 200 ms y cortaba el giro.
static constexpr int LIMIT_STATUS_INTERVAL_MS = 500;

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

// Establecer dirección del motor. El A4988 exige que DIR esté estable al
// menos 200 ns antes del pulso de STEP; se dejan 10 us de margen.
void stepper_set_direction(bool dir) {
    bcm2835_gpio_write(PIN_DIR, dir ? HIGH : LOW);
    delayMicroseconds(10);
    std::printf("[bcm2835] Dirección: %s\n", dir ? "HIGH (un sentido)" : "LOW (otro sentido)");
}

// Generar un pulso de paso: un pulso corto y fijo en alto y el resto del
// período en bajo (mismo criterio que el demo de referencia de la Pololu). Así
// cada paso ocupa exactamente delay_us y el eje avanza de a un paso, sin la
// pausa de mantener STEP en alto media vuelta.
void stepper_step(int delay_us) {
    bcm2835_gpio_write(PIN_STEP, HIGH);
    delayMicroseconds(STEP_PULSE_US);
    bcm2835_gpio_write(PIN_STEP, LOW);
    if (delay_us > STEP_PULSE_US) {
        delayMicroseconds(delay_us - STEP_PULSE_US);
    }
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

// Calibración de topes para arranque de CNC (homing):
//   1. Avance rápido hasta detectar el tope derecho con el sensor.
//   2. Al detectarlo, invierte el sentido y busca el tope izquierdo,
//      esperando primero a que el sensor se libere.
//   3. Retrocede despacio para salir del tope izquierdo.
//   4. Avanza despacio hasta el borde exacto del sensor (calibración fina).
//   5. Vuelve despacio al tope derecho y retrocede unos pasos para liberar el
//      sensor: la máquina queda en el origen (home) lista para trabajar.
// Retorna el tope derecho, el recorrido útil hasta el izquierdo y si la
// calibración terminó completa.
LimitSearchResult find_limits(const LimitSearchConfig& config,
                              LimitStatusCallback status) {
    const int fast_delay = (config.fast_delay_us > 0) ? config.fast_delay_us
                                                      : LimitSearchConfig{}.fast_delay_us;
    const int slow_delay = (config.slow_delay_us > fast_delay)
                               ? config.slow_delay_us
                               : fast_delay;
    const int start_delay = (config.start_delay_us > fast_delay)
                                ? config.start_delay_us
                                : fast_delay;
    const int max_steps_search = (config.max_steps > 0) ? config.max_steps : 25000;

    std::printf("=== Búsqueda de límites de carrera ===\n");
    std::printf("Avance rápido: %d us/paso | Calibración fina: %d us/paso\n",
                fast_delay, slow_delay);

    // Avisos de estado limitados por tiempo: el movimiento no se corta a
    // intervalos fijos de pasos y la OLED se refresca a cadencia constante.
    auto last_status = std::chrono::steady_clock::now();
    auto notify = [&](const char* phase, int steps, int limit1, int limit2) {
        if (!status) {
            return;
        }
        const auto now = std::chrono::steady_clock::now();
        if (now - last_status <
            std::chrono::milliseconds(LIMIT_STATUS_INTERVAL_MS)) {
            return;
        }
        last_status = now;
        status(phase, steps, limit1, limit2);
    };
    // Cambio de fase: se informa siempre, sin esperar el intervalo.
    auto notify_now = [&](const char* phase, int steps, int limit1, int limit2) {
        if (!status) {
            return;
        }
        last_status = std::chrono::steady_clock::now();
        status(phase, steps, limit1, limit2);
    };

    // Fase 1: avance rápido con rampa de arranque hasta el primer tope.
    stepper_set_direction(true);
    notify_now("Avance", 0, 0, 0);
    int steps_to_limit1 = 0;
    bool found1 = false;
    int delay = start_delay;
    while (steps_to_limit1 < max_steps_search) {
        stepper_step(delay);
        ++steps_to_limit1;
        // Acelera progresivamente hasta el retardo de régimen.
        if (delay > fast_delay) {
            delay -= LIMIT_RAMP_DELTA_US;
            if (delay < fast_delay) delay = fast_delay;
        }
        if (stepper_read_ir()) {
            found1 = true;
            break;
        }
        notify("Avance", steps_to_limit1, 0, 0);
    }
    if (!found1) {
        std::printf("No se encontró el tope derecho en %d pasos; motor detenido.\n",
                    max_steps_search);
        return LimitSearchResult{0, 0, false};
    }
    std::printf("Límite 1 detectado a %d pasos (rápido).\n", steps_to_limit1);
    notify_now("Avance", steps_to_limit1, steps_to_limit1, 0);

    // Fase 2: invertir el sentido y buscar el tope contrario. Primero hay que
    // salir del tope actual (IR -> LOW) para no confundirlo con el de enfrente.
    // También arranca con rampa desde parado tras la inversión.
    stepper_set_direction(false);
    notify_now("Inverso", 0, steps_to_limit1, 0);
    int steps_to_limit2 = 0;
    bool released = false;
    bool found2 = false;
    delay = start_delay;
    while (steps_to_limit2 < max_steps_search) {
        stepper_step(delay);
        ++steps_to_limit2;
        if (delay > fast_delay) {
            delay -= LIMIT_RAMP_DELTA_US;
            if (delay < fast_delay) delay = fast_delay;
        }
        const bool ir = stepper_read_ir();
        if (!released) {
            released = !ir;
        } else if (ir) {
            found2 = true;
            break;
        }
        if (released) {
            notify("Inverso", steps_to_limit2, steps_to_limit1, 0);
        }
    }
    if (!found2) {
        std::printf("No se encontró el tope izquierdo en %d pasos; motor detenido.\n",
                    max_steps_search);
        return LimitSearchResult{steps_to_limit1, 0, false};
    }
    std::printf("Límite 2 detectado a %d pasos del punto de inversión (rápido).\n",
                steps_to_limit2);
    notify_now("Inverso", steps_to_limit2, steps_to_limit1, steps_to_limit2);

    // Fase 3: retroceso lento para salir del tope antes de la aproximación fina.
    stepper_set_direction(true);
    notify_now("Aprox.", 0, steps_to_limit1, steps_to_limit2);
    int backoff_steps = 0;
    while (backoff_steps < max_steps_search && stepper_read_ir()) {
        stepper_step(slow_delay);
        ++backoff_steps;
        notify("Aprox.", backoff_steps, steps_to_limit1, steps_to_limit2);
    }

    // Fase 4: aproximación lenta hasta el borde del sensor (calibración).
    stepper_set_direction(false);
    int calibration_steps = 0;
    while (calibration_steps < max_steps_search && !stepper_read_ir()) {
        stepper_step(slow_delay);
        ++calibration_steps;
        notify("Aprox.", calibration_steps, steps_to_limit1, steps_to_limit2);
    }
    std::printf("Calibrado: retroceso de %d pasos y aproximación fina de %d pasos.\n",
                backoff_steps, calibration_steps);
    notify_now("Calibrado", calibration_steps, steps_to_limit1,
               steps_to_limit2);

    // Fase 5: volver despacio al tope derecho para dejar el origen de la CNC.
    // Primero hay que liberar el sensor izquierdo (IR -> LOW) y recién después
    // detectar el tope derecho, igual que en la fase 2.
    stepper_set_direction(true);
    notify_now("Home", 0, steps_to_limit1, steps_to_limit2);
    int home_steps = 0;
    bool home_released = false;
    bool home_found = false;
    while (home_steps < max_steps_search) {
        stepper_step(slow_delay);
        ++home_steps;
        const bool ir = stepper_read_ir();
        if (!home_released) {
            home_released = !ir;
        } else if (ir) {
            home_found = true;
            break;
        }
        notify("Home", home_steps, steps_to_limit1, steps_to_limit2);
    }

    // Retroceso corto desde el tope derecho: el sensor queda libre y el eje
    // apoyado en el origen, no forzado contra el final de carrera.
    int home_backoff_steps = 0;
    if (home_found) {
        stepper_set_direction(false);
        while (home_backoff_steps < max_steps_search && stepper_read_ir()) {
            stepper_step(slow_delay);
            ++home_backoff_steps;
            notify("Home", home_backoff_steps, steps_to_limit1,
                   steps_to_limit2);
        }
    }

    // Recorrido útil medido en la vuelta lenta al origen (de tope a tope). Si el
    // origen no apareció, se conserva la medida rápida de la fase 2.
    const int travel_steps = home_found ? home_steps : steps_to_limit2;

    std::printf("Origen: tope derecho, sensor libre tras %d pasos.\n",
                home_backoff_steps);
    std::printf("Recorrido útil (tope derecho -> izquierdo): %d pasos.\n",
                travel_steps);
    std::printf("Listo para trabajar: 0 = origen, %d = tope izquierdo.\n",
                travel_steps);
    notify_now(home_found ? "HOME LISTO" : "SIN HOME", travel_steps,
               steps_to_limit1, travel_steps);

    std::printf("=== Búsqueda completada ===\n");
    // Motor desactivado: la búsqueda ha finalizado. El campo calibrado en limits.json indicará el resultado y liberará el driver GPIO19.

    LimitSearchResult result;
    result.right_steps = steps_to_limit1;
    result.left_steps = travel_steps;
    result.ok = found1 && found2 && home_found;
    return result;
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
    const LimitSearchResult limits = find_limits(LimitSearchConfig{}, nullptr);
    std::printf("Tope derecho: %d pasos, recorrido útil: %d pasos\n",
                limits.right_steps, limits.left_steps);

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