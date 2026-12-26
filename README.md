# sht4x-async-driver

Asynchronous C++17 driver for the Sensirion SHT4x temperature and humidity sensors (SHT40, SHT41, SHT43, SHT45).

Commands return immediately. The I2C transfers and the conversion wait run from interrupts, so the main loop keeps
running while the sensor measures (up to 8.3 ms) or heats (up to 1.1 s).

The driver needs an I2C bus and a one-shot timer, both behind small interfaces, and does not depend on a vendor HAL.
An STM32 HAL port and a NUCLEO-F401RE example are included.

Commands, timings, CRC and conversion formulas follow the [SHT4x datasheet][datasheet].

## How it works

The SHT4x does not stretch the clock. The host sends a command, waits for the conversion, then reads 6 bytes.
The driver runs this sequence from interrupts:

```
startMeasurement()      I2C TX done         timer expired        I2C RX done
IDLE ──────────► WRITING ──────────► WAITING ──────────► READING ──────────► READY
```

`readMeasurements()` checks the CRC, converts the values and returns the driver to `IDLE`.
A soft reset has no response, so it goes from `WAITING` straight to `IDLE`.

`begin()` is the only blocking call. It resets the sensor and reads its serial number.

## Usage

Add the library to a CMake project:

```cmake
add_subdirectory(sht4x-async-driver)
target_link_libraries(app PRIVATE sht4x::sht4x)
```

Create the driver with a bus, a timer and a millisecond delay function (used only by `begin()`):

```cpp
#include <sht4x/sht4x.h>

sht4x::Sht4x sensor(bus, timer, delayMs);   // default address 0x44

if (sensor.begin() != sht4x::Status::OK) {
    // see sensor.lastError()
}
sensor.startMeasurement();                  // returns immediately
```

Forward the interrupt events to the driver:

| Event | Call |
|-------|------|
| I2C transmit or receive complete | `sensor.onI2cComplete()` |
| I2C error | `sensor.onI2cError(cause)` |
| One-shot timer expired | `sensor.onTimerExpired()` |

Poll for the result in the main loop:

```cpp
sht4x::Measurements m{};
if (sensor.isReady() && sensor.readMeasurements(m) == sht4x::Status::OK) {
    // m.Temperature: 0.01 °C   (2345 = 23.45 °C)
    // m.Humidity:    0.01 %RH  (4567 = 45.67 %RH)
}
```

### API

| Function | Description |
|----------|-------------|
| `begin()` | Soft reset and serial number read. Blocking. |
| `startMeasurement(precision)` | `HIGH` (default), `MEDIUM` or `LOW`; waits 10, 5 or 2 ms. |
| `startHeater(mode)` | 20, 110 or 200 mW for 0.1 or 1 s. Ends with a high precision measurement. |
| `softReset()` | Resets the sensor. |
| `readMeasurements(out)` | Returns the result, or `NOT_READY`. |
| `isBusy()`, `isReady()` | Current state. |
| `hasError()`, `lastError()` | Last failure. Cleared when the next command starts. |
| `serialNumber()` | Serial number read by `begin()`. |

The heater is rated for a maximum duty cycle of 10 %. The driver does not enforce this.

### Error handling

| Status | Meaning |
|--------|---------|
| `BUSY` | A command is in progress, or the bus is in use |
| `NOT_READY` | No measurement to read |
| `NOT_INITIALIZED` | `begin()` has not succeeded |
| `I2C_NACK` | No acknowledge from the sensor |
| `I2C_TIMEOUT` | Transfer timed out |
| `I2C_BUS_STUCK` | The bus never became free |
| `I2C_ERROR` | Any other bus error |
| `TIMER_ERROR` | The one-shot timer could not be started |
| `CRC_ERROR` | Checksum mismatch |

The driver reports errors but does not retry. After a failure it accepts a new command, so the recovery policy
stays in the application. The example shows one.

## Porting

Implement these interfaces for the target platform:

| Interface | Role |
|-----------|------|
| `periph::II2cBus` | `transfer()` blocking, `startTransfer()` interrupt-driven. Addresses are 7-bit. |
| `periph::IOneShotTimer` | `start(ms)` fires once. Must support up to 1100 ms if the 1 s heater modes are used. |
| `periph::IPeriodicTimer` | Optional. Used by the example to schedule measurements, not by the driver. |

`ports/stm32_hal/` implements all three on top of the STM32 HAL. It includes `stm32f4xx_hal.h`; change the include
for other families. In CubeMX, enable the I2C event, I2C error and timer interrupts, and set *auto-reload preload*:

- one-shot timer: **disabled**, the new period must apply immediately
- periodic timer: **enabled**, `update()` takes effect at the next period

## Example: NUCLEO-F401RE

Measures once per second and prints the result over the ST-LINK virtual COM port (115200 8N1):

```
T=2345 RH=4567 (x0.01)
```

Send a number followed by Enter to change the period, from 100 to 6553 ms.

| Sensor | Board |
|--------|-------|
| VDD | 3V3 |
| GND | GND |
| SCL | PB8 (D15) |
| SDA | PB9 (D14) |

The internal pull-ups are off. Use a breakout board with pull-ups or add external ones.

| Peripheral | Use |
|------------|-----|
| I2C1, 400 kHz | Sensor |
| TIM10 | One-shot conversion delay |
| TIM3 | Periodic measurement tick |
| USART2 | Output and period input |

On an error the example retries the measurement. The third error triggers a soft reset and the fifth calls `begin()`
again. If the bus is stuck, the I2C peripheral is re-initialized and a soft reset is sent.

### Build

Requires CMake 3.22 or newer, Ninja and `arm-none-eabi-gcc`.

```bash
cd examples/nucleo_f401re
cmake --preset Debug
cmake --build --preset Debug
```

## Repository layout

```
include/sht4x/     driver API
include/periph/    bus and timer interfaces
src/               driver implementation
ports/stm32_hal/   STM32 HAL port
examples/          board examples
```

## Limitations

- Bus recovery is limited: the example re-initializes the I2C peripheral but does not generate clock pulses to free
  a bus whose SDA line is held low.
- If the bus is held busy, starting a transfer can block for about 25 ms inside the STM32 HAL.

## References

- [SHT4x datasheet][datasheet], Sensirion

[datasheet]: https://sensirion.com/resource/datasheet/sht4x
