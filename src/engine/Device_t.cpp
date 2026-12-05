/**
 * @file Device_t.cpp
 * @brief Implementación de la clase Device::Device_t para pantalla OLED y motor paso a paso.
 *
 * @details Gestiona la pantalla OLED SSD1306 vía I2C y un motor paso a paso A4988
 * con sensor IR conectado a GPIO4. En sistemas reales de Raspberry Pi usa bcm2835;
 * en compilación nativa x86 (BCM2835_SIMULATION) usa stubs sin hardware.
 *
 * @author Proyecto BASIC (Raspberry Pi)
 * @version 1.2.0
 */

#include "Device_t.hpp"

#include <fstream>
#include <utility>
#include <nlohmann/json.hpp>

// Versión por defecto en caso de que el Makefile no la defina.
#ifndef VERSION
#define VERSION "dev"
#endif

#include <cstdio>
#include <cstdlib>
#include <csignal>
#include <unistd.h>

// Declaraciones de funciones del motor paso a paso (definidas en StepperMotor.cpp)
extern bool stepper_motor_init();
extern void stepper_set_direction(bool dir);
extern void stepper_step(int delay_us);
extern bool stepper_read_ir();

namespace Device {

namespace {

// Bandera de parada activada por SIGINT/SIGTERM (Ctrl+C).
volatile std::sig_atomic_t g_stop = 0;

void requestStop(int /*signal*/) {
    g_stop = 1;
}

// OLED que usa el callback de avance de find_limits() (nullptr si no hay
// display disponible).
SSD1306* g_limits_oled = nullptr;

// Pinta en la OLED la fase y los pasos de la búsqueda de límites.
void limitsStatus(const char* phase, int steps, int limit1, int limit2) {
    if (!g_limits_oled) {
        return;
    }
    g_limits_oled->OLEDclearBuffer();
    g_limits_oled->setTextSize(1);
    g_limits_oled->setTextColor(WHITE);
    g_limits_oled->setCursor(0, 0);
    g_limits_oled->print("Limites");
    g_limits_oled->setCursor(0, 16);
    g_limits_oled->print(phase);
    g_limits_oled->setCursor(0, 28);
    g_limits_oled->print("Pasos: ");
    g_limits_oled->print(steps);
    g_limits_oled->setCursor(0, 40);
    g_limits_oled->print("Der: ");
    g_limits_oled->print(limit1);
    g_limits_oled->setCursor(0, 52);
    g_limits_oled->print("Izq: ");
    g_limits_oled->print(limit2);
    g_limits_oled->OLEDupdate();
}

} // namespace

// --- Constructor ---
Device_t::Device_t()
    : oled_(std::make_unique<SSD1306>(OLED_WIDTH, OLED_HEIGHT)) {
    std::printf("Device inicializando...\n");
    // El bus I2C no se abre aquí: se hace en run()/fillWhite() para que
    // opciones como --version no toquen el hardware.
}

// --- Destructor ---
Device_t::~Device_t() {
    std::printf("Device destruido. Recursos liberados.\n");
    if (oled_) {
        oled_->OLEDPowerDown();
    }
}

// --- Configuración en tiempo de ejecución ---
void Device_t::setStepDelayUs(int us) {
    if (us < 50) us = 50;
    if (us > 20000) us = 20000;
    step_delay_us_ = us;
}

void Device_t::setDisplayEvery(int steps) {
    if (steps < 1) steps = 1;
    if (steps > 100000) steps = 100000;
    display_every_ = steps;
}

void Device_t::setSlowDelayUs(int us) {
    if (us < 200) us = 200;
    if (us > 100000) us = 100000;
    slow_delay_us_ = us;
}

void Device_t::setStartDelayUs(int us) {
    if (us < 200) us = 200;
    if (us > 100000) us = 100000;
    start_delay_us_ = us;
}

void Device_t::setCalibrationTolerance(int tolerance) {
    if (tolerance < 1) tolerance = 1;
    if (tolerance > 1000) tolerance = 1000;
    calibration_tolerance_ = tolerance;
}

void Device_t::setMinSteps(int steps) {
    if (steps < 1) steps = 1;
    if (steps > 100000) steps = 100000;
    min_steps_ = steps;
}

// --- Método run principal ---
int Device_t::run(bool showVersion) {
    if (showVersion) {
        printVersion();
        return 0;
    }

    printVersion();

    if (oled_) {
        oled_->OLEDbegin();
        if (!oled_->OLEDisReady()) {
            std::printf("Advertencia: el display OLED no responde; se continúa "
                        "solo por consola.\n");
        }
        hwReady_ = oled_->OLEDisReady();
    }

    // Inicializar motor paso a paso.
    if (!stepper_motor_init()) {
        std::printf("Error: no se pudo inicializar el motor paso a paso.\n");
        return 1;
    }
    stepper_set_direction(true); // Sentido inicial

    // Parada ordenada con Ctrl+C.
    std::signal(SIGINT, requestStop);
    std::signal(SIGTERM, requestStop);
    g_stop = 0;

    std::printf("\nContando pasos por vuelta con el sensor IR (GPIO4).\n");
    std::printf("Cada flanco de subida del sensor cierra una vuelta.\n");
    std::printf("Presione Ctrl+C para detener.\n\n");

    // Valores configurables con --step-delay y --refresh. El sensor se lee una
    // vez por paso, así que la bandera debe cubrir al menos un paso frente al
    // sensor (con 200 pasos/vuelta, 1,8 grados) para no perder flancos.
    const int STEP_DELAY_US = step_delay_us_;
    // Cada refresco vuelca solo las dos páginas de las líneas de texto (~6 ms
    // por I2C con escritura en bloque), así que se espacia con pasos fijos para
    // que el giro sea continuo y la pausa entre refrescos siempre la misma.
    const int DISPLAY_EVERY = display_every_;
    // Desfase mínimo admitido entre vueltas; luego se usa el 1 % del conteo
    // de referencia, porque el muestreo del sensor varía unos pasos.
    constexpr int REV_STEPS_MIN_TOLERANCE = 1;
    // Rampa de arranque y frenado: se sale de parado más despacio y se acelera
    // hasta el régimen; al detener se frena igual para no perder pasos.
    constexpr int RAMP_DELTA_US = 25;
    const int START_DELAY_US = (start_delay_us_ > STEP_DELAY_US) ? start_delay_us_
                                                                : STEP_DELAY_US;
    int step_delay = START_DELAY_US;

    std::printf("Paso: %d us | Arranque: %d us | Refresco OLED cada %d pasos\n",
                STEP_DELAY_US, START_DELAY_US, DISPLAY_EVERY);

    int steps = 0;           // pasos desde el último sensor
    int revolutions = 0;     // vueltas detectadas
    int display_counter = 0;
    bool first_refresh = true; // el primer volcado limpia páginas de otra pantalla
    int ref_rev_steps = 0;   // pasos de la primera vuelta completa
    int rev_tolerance = REV_STEPS_MIN_TOLERANCE;
    int rev_mismatch = 0;    // vueltas cuyo conteo se sale de la tolerancia
    bool last_ir = stepper_read_ir();

    while (!g_stop) {
        stepper_step(step_delay);
        if (step_delay > STEP_DELAY_US) {
            step_delay -= RAMP_DELTA_US;
            if (step_delay < STEP_DELAY_US) step_delay = STEP_DELAY_US;
        }
        ++steps;

        const bool ir = stepper_read_ir();
        if (ir && !last_ir) {
            // Flanco de subida: el objeto pasó por el sensor.
            ++revolutions;
            // La vuelta 1 es parcial (el conteo empieza a mitad de giro), así
            // que la referencia se toma de la primera vuelta completa.
            if (revolutions == 2 && ref_rev_steps == 0) {
                ref_rev_steps = steps;
                rev_tolerance = (steps / 100 > REV_STEPS_MIN_TOLERANCE)
                                    ? steps / 100
                                    : REV_STEPS_MIN_TOLERANCE;
            } else if (ref_rev_steps > 0 &&
                       std::abs(steps - ref_rev_steps) > rev_tolerance) {
                ++rev_mismatch;
                std::printf("Aviso: vuelta %d con %d pasos (referencia %d)\n",
                            revolutions, steps, ref_rev_steps);
            }
            std::printf("Vuelta %d completada: %d pasos\n", revolutions, steps);
            steps = 0;
        }
        last_ir = ir;

        // Refresca la OLED de forma periódica para no saturar el bus I2C.
        if (++display_counter >= DISPLAY_EVERY) {
            display_counter = 0;
            if (oled_ && oled_->OLEDisReady()) {
                oled_->OLEDclearBuffer();
                oled_->setTextSize(1);
                oled_->setTextColor(WHITE);
                oled_->setCursor(0, 0);
                oled_->print("Pasos: ");
                oled_->print(steps);
                oled_->setCursor(0, 8);
                oled_->print("V: ");
                oled_->print(revolutions);
                oled_->print("  IR: ");
                oled_->print(ir ? "HIGH" : "LOW");
                if (first_refresh) {
                    oled_->OLEDupdate();
                    first_refresh = false;
                } else {
                    oled_->OLEDupdateRange(0, 1);
                }
            }
        }
    }

    // Frenado: se dan pasos aumentando el retardo hasta el de arranque.
    while (step_delay < START_DELAY_US) {
        step_delay += RAMP_DELTA_US;
        if (step_delay > START_DELAY_US) step_delay = START_DELAY_US;
        stepper_step(step_delay);
    }

    std::printf("\nDetenido. Vueltas: %d | pasos desde el último sensor: %d\n",
                revolutions, steps);
    if (ref_rev_steps > 0) {
        std::printf("Pasos por vuelta de referencia: %d (+-%d) | vueltas fuera "
                    "de tolerancia: %d\n",
                    ref_rev_steps, rev_tolerance, rev_mismatch);
        if (rev_mismatch > 0) {
            std::printf("Posible pérdida de flancos: aumente --step-delay.\n");
        }
    }
    return 0;
}

// --- Método runContinuous: giro continuo con reversa en cada flanco del sensor IR ---
// El motor da un paso a la vez, sin pausas entre pasos. El sensor solo invierte
// el sentido en su flanco de subida: si se invirtiera mientras la señal sigue
// activa (como antes), el eje oscilaría en el sitio en vez de girar.
int Device_t::runContinuous() {
    printVersion();

    if (!stepper_motor_init()) {
        std::printf("Error: no se pudo inicializar el motor paso a paso.\n");
        return 1;
    }

    std::signal(SIGINT, requestStop);
    std::signal(SIGTERM, requestStop);
    g_stop = 0;

    // Misma rampa que run(): se arranca algo más lento y se llega al régimen.
    constexpr int RAMP_DELTA_US = 25;
    const int STEP_DELAY_US = step_delay_us_;
    const int START_DELAY_US = (start_delay_us_ > STEP_DELAY_US)
                                   ? start_delay_us_
                                   : STEP_DELAY_US;
    int step_delay = START_DELAY_US;

    std::printf("Giro continuo a %d us/paso.", STEP_DELAY_US);
    std::printf(" Cada flanco del sensor IR invierte el sentido.\n");
    std::printf("Presione Ctrl+C para detener.\n\n");

    bool dir = true;
    stepper_set_direction(dir);
    bool last_ir = stepper_read_ir(); // arranca con el estado actual del sensor
    int reversals = 0;

    while (!g_stop) {
        stepper_step(step_delay);
        if (step_delay > STEP_DELAY_US) {
            step_delay -= RAMP_DELTA_US;
            if (step_delay < STEP_DELAY_US) step_delay = STEP_DELAY_US;
        }

        const bool ir = stepper_read_ir();
        if (ir && !last_ir) {
            dir = !dir;
            stepper_set_direction(dir);
            ++reversals;
            std::printf("Reversa %d (flanco del sensor IR)\n", reversals);
            usleep(50000); // 50 ms de delay para que el motor pueda girar antes de la próxima detección
        }
        last_ir = ir;
    }

    // Frenado: se alarga el retardo hasta el de arranque, sin cambiar de sentido.
    while (step_delay < START_DELAY_US) {
        step_delay += RAMP_DELTA_US;
        if (step_delay > START_DELAY_US) step_delay = START_DELAY_US;
        stepper_step(step_delay);
    }
    std::printf("Motor detenido tras %d reversa(s).\n", reversals);
    return 0;
}

// --- Método runLimits ---
int Device_t::runLimits() {
    printVersion();

    // La OLED es opcional: si no responde, el avance sale solo por consola.
    if (oled_) {
        oled_->OLEDbegin();
        hwReady_ = oled_->OLEDisReady();
        if (!hwReady_) {
            std::printf("Advertencia: el display OLED no responde; el avance se "
                        "muestra solo por consola.\n");
        }
    }

    if (!stepper_motor_init()) {
        std::printf("Error: no se pudo inicializar el motor paso a paso.\n");
        return 1;
    }

    LimitSearchConfig config;
    config.fast_delay_us = step_delay_us_;
    config.slow_delay_us = slow_delay_us_;
    config.start_delay_us = start_delay_us_;

    g_limits_oled = hwReady_ ? oled_.get() : nullptr;
    const auto limits =
        find_limits(config, g_limits_oled ? limitsStatus : nullptr);
    g_limits_oled = nullptr;

    std::printf("Tope derecho: %d pasos | Recorrido útil: %d pasos\n",
                limits.right_steps, limits.left_steps);
    if (!limits.ok) {
        std::printf("Aviso: calibración incompleta; revise el sensor y repita.\n");
    }

    // Se guarda el resultado para que el arranque de la CNC parta del origen
    // (tope derecho) con el recorrido útil ya conocido.
    nlohmann::json j;
    j["limite_1"] = limits.right_steps;   // compatibilidad con consumidores previos
    j["limite_2"] = limits.left_steps;
    j["tope_derecho"] = limits.right_steps;
    j["tope_izquierdo"] = limits.left_steps;
    j["recorrido"] = limits.left_steps;
    j["origen"] = "derecho";
    j["calibrado"] = limits.ok;
    j["version"] = VERSION;

    std::ofstream o("limits.json");
    o << j.dump(4) << std::endl;
    o.close();

    std::printf("Guardado config a: limits.json\n");

    // Deja visible el resultado de la calibración.
    if (oled_ && hwReady_) {
        oled_->OLEDclearBuffer();
        oled_->setTextSize(1);
        oled_->setTextColor(WHITE);
        oled_->setCursor(0, 0);
        oled_->print(limits.ok ? "HOME LISTO" : "SIN CALIBRAR");
        oled_->setCursor(0, 16);
        oled_->print("Der: ");
        oled_->print(limits.right_steps);
        oled_->setCursor(0, 28);
        oled_->print("Izq: ");
        oled_->print(limits.left_steps);
        oled_->setCursor(0, 40);
        oled_->print("Origen: derecho");
        oled_->OLEDupdate();
    }
    return 0;
}

// --- Método runDemo ---
int Device_t::runDemo() {
    drawBasicDemo();
    return 0;
}

// --- Método fillWhite ---
int Device_t::fillWhite() {
    printVersion();

    if (!oled_) {
        return 1;
    }

    oled_->OLEDbegin();
    if (!oled_->OLEDisReady()) {
        std::printf("Error: el display OLED no responde en el bus I2C.\n");
        return 1;
    }
    hwReady_ = true;

    // Llena el buffer y el display de blanco (patrón de validación visual).
    oled_->OLEDFillScreen(WHITE, 0);
    std::printf("Pantalla en blanco durante 5 segundos...\n");
    sleep(5);
    return 0;
}

std::string Device_t::version() const {
    return VERSION;
}

void Device_t::printVersion() const {
    std::printf("App v%s\n", VERSION);
    std::printf("Compilado para: %s\n",
#ifdef __aarch64__
                "ARM64 (aarch64)"
#elif defined(__arm__)
                "ARM (32 bits)"
#else
                "x86-64"
#endif
    );
}

// --- drawBasicDemo ---
void Device_t::drawBasicDemo() {
    if (!oled_) {
        return;
    }

    oled_->OLEDbegin();
    if (!oled_->OLEDisReady()) {
        return;
    }
    hwReady_ = true;

    oled_->OLEDclearBuffer();
    oled_->setTextColor(WHITE);
    oled_->setTextSize(1);
    oled_->setCursor(0, 0);
    oled_->print("BASIC RPi");
    oled_->setCursor(0, 10);
    oled_->print("v");
    oled_->print(VERSION);
    oled_->OLEDupdate();
}

} // namespace Device
