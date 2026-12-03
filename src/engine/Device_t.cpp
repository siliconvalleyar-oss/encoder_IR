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

// Versión por defecto en caso de que el Makefile no la defina.
#ifndef VERSION
#define VERSION "dev"
#endif

#include <cstdio>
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

    constexpr int STEP_DELAY_US = 1000;  // 1 ms por paso
    constexpr int DISPLAY_EVERY = 25;    // refresco de la OLED cada 25 pasos

    int steps = 0;          // pasos desde el último sensor
    int revolutions = 0;    // vueltas detectadas
    int display_counter = 0;
    bool last_ir = stepper_read_ir();

    while (!g_stop) {
        stepper_step(STEP_DELAY_US);
        ++steps;

        const bool ir = stepper_read_ir();
        if (ir && !last_ir) {
            // Flanco de subida: el objeto pasó por el sensor.
            ++revolutions;
            std::printf("Vuelta %d completada: %d pasos\n", revolutions, steps);
            steps = 0;
            display_counter = DISPLAY_EVERY; // forzar refresco inmediato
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
                oled_->setCursor(0, 12);
                oled_->print("Vueltas: ");
                oled_->print(revolutions);
                oled_->setCursor(0, 24);
                oled_->print("IR: ");
                oled_->print(ir ? "HIGH" : "LOW");
                oled_->OLEDupdate();
            }
        }
    }

    std::printf("\nDetenido. Vueltas: %d | pasos desde el último sensor: %d\n",
                revolutions, steps);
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
