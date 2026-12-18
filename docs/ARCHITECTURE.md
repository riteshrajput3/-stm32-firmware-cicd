# Architecture

## Layered Firmware Design

The firmware is split into two strictly separated layers:

1. **Application Layer (`src/app/`, `include/app/`)**:
   - Pure C11 with zero register or MCU-specific headers.
   - Communicates exclusively through the HAL interfaces in `include/hal/`.
   - Compiled natively on the host (`gcc`) for fast unit testing and `gcov`/`lcov` coverage analysis.

2. **Hardware Abstraction Layer (`src/hal/`, `include/hal/`)**:
   - Bare-metal STM32F446RE driver implementation (`hal_stm32f4.c`) using direct memory-mapped register structs (`stm32f446xx_regs.h`).
   - Minimal C startup (`startup_stm32f446re.c`) and linker script (`stm32f446re.ld`) targeting 512 KB Flash (`0x08000000`) and 128 KB SRAM (`0x20000000`).
   - Peripherals used:
     - `USART2` (`PA2`/`PA3`, AF7, 115200 baud) for structured log output.
     - `GPIOA` (`PA5`) for status/alert LED.
     - `I2C1` (`PB8`/`PB9`, AF4, 100 kHz) for reading the temperature sensor at `0x48`.
     - `SysTick` (1 kHz) for millisecond timing.

## State Machine (`temp_monitor`)

```mermaid
stateDiagram-v2
    [*] --> IDLE: temp_monitor_init()
    IDLE --> SAMPLING: temp_monitor_step()
    SAMPLING --> SAMPLING: temp < threshold
    SAMPLING --> ALERT: temp >= threshold (LED ON)
    ALERT --> ALERT: temp >= threshold - hysteresis (Toggle LED)
    ALERT --> SAMPLING: temp < threshold - hysteresis (LED OFF)
```

- Temperatures are represented in **millidegrees Celsius (`int32_t`)** to avoid floating-point ABI overhead and ensure exact integer comparisons.
- Default configuration in `src/main.c`: threshold `30000 mC` (30.0 °C), hysteresis `2000 mC` (2.0 °C), sample period `200 ms`.

## Renode Virtual Hardware

`renode/stm32f446re.repl` extends Renode's built-in `platforms/cpus/stm32f4.repl` with:
- `userLED: Miscellaneous.LED @ gpioPortA` wired to pin `5`.
- `tempSensor: Sensors.TMP108 @ i2c1 0x48` whose `Temperature` property is dynamically driven by Robot Framework during simulation tests.
