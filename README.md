# STM32F446RE Hardware-Free Embedded CI/CD

[![CI](https://github.com/riteshrajput3/-stm32-firmware-cicd/actions/workflows/ci.yml/badge.svg)](https://github.com/riteshrajput3/-stm32-firmware-cicd/actions/workflows/ci.yml)
[![Release](https://github.com/riteshrajput3/-stm32-firmware-cicd/actions/workflows/release.yml/badge.svg)](https://github.com/riteshrajput3/-stm32-firmware-cicd/actions/workflows/release.yml)
[![Docker Toolchain](https://github.com/riteshrajput3/-stm32-firmware-cicd/actions/workflows/docker-image.yml/badge.svg)](https://github.com/riteshrajput3/-stm32-firmware-cicd/actions/workflows/docker-image.yml)

A production-style, hardware-free embedded firmware repository for the **STM32F446RE (Nucleo-F446RE)** with a complete CI/CD pipeline: reproducible Dockerized builds, host unit tests with coverage enforcement, Renode simulation tests with Robot Framework, static analysis, flash/RAM size budgeting, and automated GitHub Releases.

## Overview

The firmware implements a bare-metal C11 temperature monitoring application:
- Reads a simulated I2C temperature sensor (`TMP108` at `0x48` on `I2C1`).
- Runs a deterministic state machine (`IDLE -> SAMPLING -> ALERT`) with configurable hysteresis.
- Logs state transitions and millidegree-Celsius readings over `USART2` (`115200 8N1`).
- Drives and toggles the user LED (`PA5`) on alert conditions.

## Architecture

```mermaid
flowchart TB
    subgraph App["Application Layer (src/app) - Hardware Independent"]
        SM["temp_monitor State Machine\n(IDLE -> SAMPLING -> ALERT)"]
    end

    subgraph HAL["HAL Interface (include/hal)"]
        GPIO["hal_gpio.h"]
        UART["hal_uart.h"]
        I2C["hal_i2c.h"]
        TIME["hal_time.h"]
    end

    subgraph Targets["Target Implementations"]
        STM32["STM32F446RE Bare-Metal HAL\n(src/hal/hal_stm32f4.c)"]
        MOCK["Host Unit Test Mocks\n(tests/unit/mock_hal.c)"]
    end

    subgraph Sim["Renode Virtual Hardware"]
        MCU["STM32F4 + USART2 + GPIOA LED + I2C1 TMP108"]
    end

    App --> HAL
    HAL --> STM32
    HAL --> MOCK
    STM32 --> MCU
```

## CI/CD Pipeline

```mermaid
flowchart LR
    A["Push / PR"] --> B["Docker Toolchain Build\n(Pinned GCC 13.3 + Renode 1.15.3)"]
    B --> C["ARM Firmware Build\n(.elf, .bin, .hex)"]
    C --> D["Host Unit Tests\n(Unity + lcov >= 80%)"]
    D --> E["Static Analysis\n(cppcheck + clang-tidy)"]
    E --> F["Renode Simulation\n(Robot Framework)"]
    F --> G["Size Budget Check\n(size_budget.json + PR Comment)"]
    G --> H["Upload Artifacts"]
```

## Quick Start (Docker - Recommended)

No local ARM toolchain or physical STM32 board is required. Only Docker is needed.

1. **Build the pinned toolchain container:**
   ```bash
   docker build -t stm32-cicd-toolchain:local -f docker/Dockerfile .
   ```
   Or using `make` (Linux/macOS/WSL) or PowerShell (Windows):
   ```bash
   make docker-build
   ```
   ```powershell
   .\scripts\run.ps1 docker-build
   ```

2. **Build the ARM firmware:**
   ```bash
   make build
   ```
   ```powershell
   .\scripts\run.ps1 build
   ```

3. **Run every verification stage:**
   ```bash
   make test   # Host unit tests (Unity) + lcov coverage >= 80%
   make lint   # cppcheck + clang-tidy
   make sim    # Headless Renode simulation + Robot Framework tests
   make size   # Flash/RAM budget check against size_budget.json
   ```
   On Windows PowerShell (without `make`):
   ```powershell
   .\scripts\run.ps1 all
   ```

## Running Stages Directly (Inside Container or Local Linux)

```bash
# 1. ARM firmware build
cmake -B build/arm -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
cmake --build build/arm

# 2. Host unit tests + coverage
bash scripts/run_unit_tests.sh

# 3. Static analysis
bash scripts/lint.sh

# 4. Renode Robot Framework simulation
bash scripts/run_sim_tests.sh

# 5. Size budget check
python3 scripts/size_check.py --elf build/arm/firmware.elf --budget size_budget.json --output size_report.json
```

## Repository Structure

```text
├── .github/workflows/       # ci.yml, release.yml, docker-image.yml
├── cmake/                   # arm-none-eabi.cmake toolchain file
├── docker/                  # Pinned Ubuntu 24.04 + ARM GCC + Renode Dockerfile
├── docs/                    # ARCHITECTURE.md and ROADMAP.md
├── include/
│   ├── app/                 # Hardware-independent application headers
│   └── hal/                 # Hardware abstraction layer interfaces
├── renode/                  # stm32f446re.repl & stm32f446re.resc
├── scripts/                 # lint.sh, run_unit_tests.sh, run_sim_tests.sh, size_check.py
├── src/
│   ├── app/                 # temp_monitor.c (unit tested on host)
│   ├── hal/                 # STM32F446RE registers, startup, linker script, HAL
│   └── main.c
├── tests/
│   ├── sim/                 # Robot Framework simulation tests
│   └── unit/                # Unity v2.6.0 tests and HAL mocks
├── .clang-tidy
├── CMakeLists.txt
├── Makefile
└── size_budget.json
```

## Releases

Pushing a semantic version tag (`v*.*.*`) triggers `.github/workflows/release.yml`, which builds the firmware in the pinned container, generates `SHA256SUMS.txt` and a conventional-commit changelog, and publishes a GitHub Release with `.elf`, `.bin`, and `.hex` assets.
