# Roadmap

## Current Capabilities (v1.0)
- Reproducible Dockerized STM32F446RE build (`arm-none-eabi-gcc` 13.3.rel1, CMake, Ninja).
- Host unit testing with Unity + HAL mocks and `>= 80%` coverage gate.
- Headless Renode simulation with Robot Framework assertions on UART, I2C, and GPIO LED.
- Static analysis (`cppcheck` + `clang-tidy`) and Flash/RAM budget enforcement.
- Automated GitHub Actions CI and tag-driven Releases.

## Planned Enhancements

### 1. Signed OTA Update Server & Bootloader
- Add a dual-bank STM32F4 bootloader with ECDSA/Ed25519 signature verification.
- Publish signed `.bin` firmware bundles from `release.yml` to an OTA update server.
- Simulate OTA download and rollback in Renode.

### 2. Virtual Device Fleet with MQTT & Grafana
- Extend the Renode simulation to bridge `USART2`/virtual Ethernet to a local MQTT broker (Mosquitto).
- Spin up multiple virtual STM32F446RE nodes in CI/Docker Compose publishing temperature telemetry.
- Visualize fleet state transitions and alert rates in Grafana dashboards.

### 3. Hardware-in-the-Loop (HIL) Runner
- Connect a physical **Nucleo-F446RE** board + real TMP102/TMP108 sensor to a self-hosted GitHub Actions runner (`runs-on: [self-hosted, stm32-hil]`).
- Flash release `.elf` artifacts via `OpenOCD` / `probe-rs` and run the same Robot Framework / pytest verification suite against physical UART and GPIO pins.
