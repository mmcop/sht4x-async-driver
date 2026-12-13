# sht4x-async-driver

Non-blocking C++17 driver for the Sensirion SHT4x humidity/temperature sensor.

> Work in progress.

---

## Repository layout

```
include/sht4x/     driver API
include/periph/    bus/timer interfaces the driver depends on
src/               driver implementation (no HAL dependency)
ports/stm32_hal/   STM32 HAL implementations of the interfaces
examples/          board examples (STM32CubeMX projects)
```

---

## Building the example (NUCLEO-F401RE)

### Requirements

[STM32CubeCLT](https://www.st.com/en/development-tools/stm32cubeclt.html) provides everything below.
Its `bin` folders must be on `PATH`; the CMake toolchain file looks up `arm-none-eabi-gcc` there.

| Tool | Used for |
|------|----------|
| CMake ≥ 3.22, Ninja | configure / build |
| arm-none-eabi-gcc | compiler, linker |
| STM32_Programmer_CLI | flashing |
| ST-LINK_gdbserver, arm-none-eabi-gdb | debugging |

```bash
which arm-none-eabi-gcc cmake ninja STM32_Programmer_CLI ST-LINK_gdbserver
```

### Build

The compiler is selected by `cmake/gcc-arm-none-eabi.cmake` (referenced from `CMakePresets.json`).
It gives only the name `arm-none-eabi-g++`, which CMake looks up on `PATH`; the resolved path is
stored in `build/Debug/CMakeCache.txt`. The library at the repository root is pulled in with
`add_subdirectory` and compiled with the same toolchain and CPU flags.

```bash
cd examples/nucleo_f401re
cmake --preset Debug            # configure (once, or after CMakeLists changes)
cmake --build --preset Debug    # build -> build/Debug/nucleo_f401re.elf
arm-none-eabi-size build/Debug/nucleo_f401re.elf
```

Use `Release` instead of `Debug` for an optimized (`-Os`) build. Clean build:

```bash
rm -rf build/Debug && cmake --preset Debug && cmake --build --preset Debug
```

### Flash

```bash
STM32_Programmer_CLI -c port=SWD -w build/Debug/nucleo_f401re.elf -v -rst
```

Alternative without SWD tools: copy a `.bin` to the NUCLEO USB drive.

```bash
arm-none-eabi-objcopy -O binary build/Debug/nucleo_f401re.elf build/Debug/nucleo_f401re.bin
cp build/Debug/nucleo_f401re.bin /Volumes/NODE_F401RE/
```

### Serial output

The ST-LINK virtual COM port is connected to USART2 (115200 8N1).

```bash
ls /dev/tty.usbmodem*
screen /dev/tty.usbmodemXXXX 115200    # exit: Ctrl-A, K
```

### Debug (command line)

Terminal 1, GDB server:

```bash
ST-LINK_gdbserver -p 61234 -d -s -cp "$(dirname "$(which STM32_Programmer_CLI)")"
```

`-p` port, `-d` SWD, `-s` verify after download, `-cp` STM32CubeProgrammer path (required).

Terminal 2, GDB:

```bash
arm-none-eabi-gdb build/Debug/nucleo_f401re.elf \
    -ex "target remote localhost:61234" \
    -ex "load" \
    -ex "monitor reset" \
    -ex "break main" \
    -ex "continue"
```

| GDB command | Action |
|-------------|--------|
| `c` / `n` / `s` / `finish` | continue / next line / step into / step out |
| `b sht4x.cpp:42`, `info b`, `d 1` | set / list / delete breakpoints |
| `p var`, `p/x var`, `display var` | print / print hex / print on every step |
| `bt` | call stack |
| `x/8xw 0x40005400` | read 8 words from an address (peripheral registers) |
| `load`, `monitor reset` | reflash after a rebuild, reset the MCU |

### Debug (CLion)

1. Open `examples/nucleo_f401re` (not the repository root) and enable the `Debug` preset.
2. Run → Edit Configurations → **Embedded GDB Server**:

   | Field | Value |
   |-------|-------|
   | Target / Executable | `nucleo_f401re` |
   | Debugger | `<CubeCLT>/GNU-tools-for-STM32/bin/arm-none-eabi-gdb` |
   | 'target remote' args | `tcp:localhost:61234` |
   | GDB Server | `<CubeCLT>/STLink-gdb-server/bin/ST-LINK_gdbserver` |
   | GDB Server args | `-p 61234 -d -s -k -m 0 -cp <CubeCLT>/STM32CubeProgrammer/bin` |
   | Download executable | Always |
   | Reset command | `monitor reset`, after download |

   `<CubeCLT>` is the install folder, e.g. `/opt/ST/STM32CubeCLT_1.22.0`.
3. While debugging, load the SVD file in the **Peripherals** tab to see registers by name:
   `<CubeCLT>/STMicroelectronics_CMSIS_SVD/STM32F401.svd`

CLion and the command line read the same preset and toolchain file, so both produce the same binary.

### Troubleshooting

- **`HAL_xxx was not declared`**: the peripheral is not enabled in CubeMX. `HAL_xxx_MODULE_ENABLED`
  is commented out in `stm32f4xx_hal_conf.h`, and with "copy only necessary files" the HAL source
  is not in `Drivers/`. Enable the peripheral and regenerate.
- **CMake cache error about a different CMake version**: CLion and the terminal use different
  `cmake` binaries on the same `build/` folder. Delete `build/`, or point CLion to the CubeCLT CMake.
- **ST-LINK not found**: check the USB cable (not charge-only) and that no other tool
  (STM32CubeProgrammer GUI, another debug session) holds the ST-LINK.

### Library only (host)

The driver has no HAL dependency and can be built with the host compiler:

```bash
cmake -S . -B build/host
cmake --build build/host
```
