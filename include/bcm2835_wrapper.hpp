// =============================================================================
// bcm2835_wrapper.hpp
// =============================================================================
// Herramienta de envoltorio para bcm2835.
// Si bcm2835.h está disponible (en Raspberry Pi), usará las funciones reales.
// Si no (compilación en x86), proporcionará macros stub para que el código compile.
//
// Este archivo debe incluirse ANTES que <bcm2835.h> en los archivos .cpp.
//
// =============================================================================

// Verificar si bcm2835.h está disponible en los rutas estándar
// Usamos un truco: definimos BCM2835_AVAILABLE solo si podemos incluir el header.
// En la práctica, en Raspberry Pi el paquete bcm2835-dev instala el header.
// En sistemas x86, dejaremos la definición vacía y las macros stub se activarán
// en el archivo .cpp después de este include.

// Intento de inclusion - si falla, las definiciones stub en el .cpp tomarán efecto
// Para forzar el modo stub en x86, definimos BCM2835_SIMULATION cuando no se encuentra el header.

// Como medida pragmática, definiremos la macro aquí basándonos en si podemos incluir:
// Si el build encuentra bcm2835.h, usará las funciones reales.
// Si no, el .cpp debe encargarse de definir las stubs itself.

// Por ahora, incluimos la cabecera y dejamos el manejo al archivo .cpp.
// Los archivos .cpp incluyen "bcm2835_wrapper.hpp" ANTES que <bcm2835.h>

// *************************************************************************
// NOTA: La forma más robusta es que cada .cpp tenga su propio manejo condicional.
// *************************************************************************

// ***** INTENTO DE DETECCION AUTOMATICA *****
// Podemos intentar incluir y ver si funciona, pero eso es complicado en C++ puro.
// En su lugar, seguiremos el patrón del proyecto: en Raspberry Pi nativa, bcm2835
// estará instalado. En cross-compilation, el sysroot lo tendrá. En x86 de desarrollo,
// usaremos definiciones stub.

// ***** DECISION FINAL *****
// Cada archivo .cpp que necesita bcm2835 deberá tener su propio #ifdef bloque al inicio,
// como ya hacemos en Device_t.cpp y StepperMotor.cpp. Este archivo wrapper sirve como
// documentación y lugar central para futuras mejoras.

// Por ahora, NO incluimos nada aquí y confiamos en que los .cpp tengan su propio #ifdef.
// Esto es más simple y funciona.

// *======================================================================*
// *----- DEFINICIONES PARA COMPILACION EN X86 (SIN BCM2835) --------------*
// *======================================================================*

// Cuando se compila en x86 sin bcm2835, estas definiciones evitan errores:
// Se definen en el propio .cpp después del #include <bcm2835.h> o cuando
// el header no está disponible.

// Si alguien quiere forzar el modo simulación, puede definir esto en la línea de comandos:
// -DBCM2835_SIMULATION

// ***** FUNCIONES STUB PARA X86 *****//
// Cuando BCM2835_NO está definido o el header no existe, estas macros funcionarán:
//#define bcm2835_init()            true
//#define bcm2835_close()           ((void)0)
//#define bcm2835_gpio_fsel(pin, func)   ((void)(pin), (void)(func))
//#define bcm2835_gpio_write(pin, val)   ((void)(pin), (void)(val))
//#define bcm2835_gpio_lev(pin)          (0)
//#define usleep(us)                  usleep((useconds_t)(us))

// =============================================================================
// Fin de bcm2835_wrapper.hpp
// =============================================================================