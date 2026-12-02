# Informe de diagnóstico: errores de compilación

**Proyecto:** encoder_IR (Raspberry Pi, C++17, g++, Makefile)
**Rama:** `mejora/oled`
**Fecha:** 2026-12-02

Este informe describe por qué el proyecto no compila. Se generó a partir del
código presente en el repositorio. La compilación real se realiza únicamente en
la Raspberry Pi:

```sh
ssh pi@rpi2w.local 'cd /home/pi/src/encoder_IR && git pull && make clean && make -j4'
```

---

## 1. Resumen

Los fallos se agrupan en cuatro frentes:

1. **Errores de compilación** en `src/oled/SSD1306_OLED.cpp`: define funciones que
   no están declaradas en la clase y no inicializa la clase base.
2. **Errores de enlazado** (`undefined reference`): la clase `SSD1306` declara
   muchos métodos que nadie implementa, y el Makefile deja fuera la única
   implementación disponible.
3. **Makefile incoherente**: excluye siempre el OLED real, el stub ya no existe y
   la condición que lo añadía nunca se cumple; además `read_prompt.cpp` aporta un
   segundo `main()`.
4. **Hardware simulado**: el motor y el sensor IR son stubs que solo imprimen por
   consola, y el proyecto no enlaza `bcm2835` aunque la documentación lo mencione.

---

## 2. Errores de compilación en `SSD1306_OLED.cpp`

```text
error: no declaration matches 'void SSD1306::setTextColor(uint8_t)'
error: no declaration matches 'void SSD1306::setTextSize(uint8_t)'
error: no declaration matches 'void SSD1306::setCursor(int16_t, int16_t)'
error: no declaration matches 'void SSD1306::print(...)'
error: no declaration matches 'void SSD1306::drawRect(...)'
error: no declaration matches 'void SSD1306::fillRect(...)'
error: no matching function for call to 'SSD1306_graphics::SSD1306_graphics()'
```

Causas:

- `setTextColor`, `setTextSize`, `setCursor`, `print`, `drawRect` y `fillRect`
  **no pertenecen a `SSD1306`**: están declaradas en la clase base
  `SSD1306_graphics` (`include/oled/SSD1306_OLED_graphics.hpp`) y en `Print`.
  Volver a definirlas como `SSD1306::...` no coincide con ninguna declaración.
- Las declaraciones `void drawRect(...)` a nivel de archivo al inicio del `.cpp`
  no sirven para eso: son funciones libres, no los métodos de la base.
- El constructor escribe `SSD1306::SSD1306(...) : _OLED_WIDTH(...), ...` sin
  llamar al constructor de `SSD1306_graphics`. La base **solo** tiene
  `SSD1306_graphics(int16_t w, int16_t h)`, no tiene constructor por defecto, de
  ahí el `no matching function for call`.
- Se usa `std::printf` sin incluir `<cstdio>` (solo llega `<stdio.h>`), lo que
  puede fallar según el compilador.

---

## 3. Errores de enlazado (`undefined reference`)

La cabecera `include/oled/SSD1306_OLED.hpp` declara, entre otros:

```cpp
void OLEDupdate(void);
void OLEDBuffer(...);
void OLEDFillScreen(...);
void OLEDFillPage(...);
void OLEDBitmap(...);
void OLEDinit(void);
void OLEDReset(void);
void OLEDPowerDown(void);
void OLEDEnable(uint8_t);
void OLEDContrast(uint8_t);
void OLEDInvert(bool);
void OLED_StartScrollRight/Left/DiagRight/DiagLeft(...);
void OLED_StopScroll(void);
```

En `src/oled/SSD1306_OLED.cpp` solo hay implementaciones (vacías) de
`OLEDbegin`, `OLEDclearBuffer`, `OLEDupdate`, `OLEDFillScreen` y `drawPixel`.
Faltan `OLEDinit`, `OLEDReset`, `OLEDPowerDown`, `OLEDBuffer`, `OLEDFillPage`,
`OLEDBitmap`, `OLEDEnable`, `OLEDContrast`, `OLEDInvert` y todos los scrolls.

`Device_t` llama a `OLEDPowerDown()` en su destructor
(`src/engine/Device_t.cpp:46`), de modo que el enlazado falla con:

```text
undefined reference to `SSD1306::OLEDPowerDown()'
```

Además el destructor y el constructor se declaran en la cabecera pero el
constructor no inicializa la base (sección 2), así que la cadena de errores
incluye también `SSD1306::~SSD1306()` y `SSD1306::SSD1306(short, short)`.

---

## 4. Makefile

Problemas detectados en `Makefile`:

| Línea / regla | Problema |
|---|---|
| `SRCS := $(filter-out src/oled/SSD1306_OLED.cpp,$(SRCS))` | Excluye **siempre** la implementación real del OLED, también en la Pi. |
| `ifeq ($(BCM2835_SIMULATION),1)` / `ifeq (FALSE,1)` | La condición está rota/forzada: nunca añade el stub. |
| `src/oled/SSD1306_OLED_stub.cpp` | El archivo **ya no existe** en el árbol, pero el Makefile lo referencia. |
| `-DBCM2835_SIMULATION` en `CPPFLAGS` | En la versión original se definía por defecto, así que una compilación nativa en la Pi compilaba en modo simulación sin avisar. |
| `find src -name '*.cpp'` | Incluye `src/read_prompt.cpp`, que tiene su propio `main()` → `multiple definition of main`. |
| `LIBS := -lm` | No se enlaza `libbcm2835`, aunque los comentarios y `include/bcm2835_wrapper.hpp` lo sugieren. |

Con la exclusión del OLED real y sin stub, el resultado es que **no queda ninguna
implementación de `SSD1306`** en el enlazado, lo que explica la avalancha de
`undefined reference` al compilar en la Pi.

---

## 5. Simulación y hardware

- `src/engine/StepperMotor.cpp`: el control del motor A4988 (STEP 20, DIR 21) y
  del sensor IR (GPIO 4) son stubs que imprimen por consola; no hay acceso real a
  GPIO ni uso de `bcm2835`.
- `src/engine/Device_t.cpp`: imprime siempre "modo simulación", incluso en la Pi.
- El OLED sí tiene una capa I2C real por `ioctl` sobre `/dev/i2c-1`
  (`src/oled/SSD1306_I2C.cpp`), pero:
  - requiere permisos sobre `/dev/i2c-1` (`sudo` o grupo `i2c`);
  - `OLEDbegin()` no propaga el error si el display no responde;
  - las funciones de dibujo del `.cpp` actual son stubs vacíos, así que aunque
    enlace no se vería nada en pantalla.

---

## 6. Estado previo del árbol

```text
M Makefile
D src/oled/SSD1306_OLED_stub.cpp
```

- `docs/REPORT.md` estaba vacío (0 bytes); este informe lo reemplaza.
- `src/oled/SSD1306_OLED.cpp` era la versión incompleta descrita arriba.
- No se ejecutó ninguna compilación local: la compilación es remota en la Pi.

---

## 7. Correcciones aplicadas (rama `version_frebuff`)

- `src/oled/SSD1306_OLED.cpp`: implementación completa. El constructor llama a
  `SSD1306_graphics(w, h)`, no se redefinen métodos de la base y están definidos
  todos los métodos propios (`OLEDinit`, `OLEDReset`, `OLEDPowerDown`,
  `OLEDBuffer`, `OLEDFillPage`, `OLEDBitmap`, `OLEDEnable`, `OLEDContrast`,
  `OLEDInvert`, scrolls), además del acceso I2C y el volcado del buffer.
- `Makefile`: se compila siempre `SSD1306_OLED.cpp`; se excluye
  `src/read_prompt.cpp` del enlazado; el stub solo se usa si se define
  `BCM2835_SIMULATION` y el archivo existe.
- Verificado en la Pi con `make clean && make -j4` → `Build completado: bin/App`,
  sin errores ni advertencias, y `./bin/App --version` devuelve 0.

## 8. Verificación en hardware (pendiente)

Compilación y enlace ya verificados en la Pi. Falta la validación visual:

```sh
sudo i2cdetect -y 1          # el display debe aparecer en 0x3C
sudo ./bin/App               # dibuja la demo en el OLED
sudo ./bin/App --fill        # pantalla completa en blanco
```

Limitaciones conocidas:

- `Device_t` sigue imprimiendo "modo simulación" aunque el OLED ya es real.
- El motor y el sensor IR continúan siendo stubs (sin GPIO ni `bcm2835`).
