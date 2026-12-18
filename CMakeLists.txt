cmake_minimum_required(VERSION 3.22)

project(stm32_temp_monitor C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_HOST_TESTS "Build host unit tests instead of ARM firmware" OFF)

if(BUILD_HOST_TESTS)
    enable_testing()

    add_library(app_lib STATIC
        src/app/temp_monitor.c
    )
    target_include_directories(app_lib PUBLIC include)
    target_compile_options(app_lib PRIVATE
        -Wall -Wextra -Werror -O0 -g --coverage
    )
    target_link_options(app_lib PUBLIC --coverage)

    add_executable(unit_tests
        tests/unit/unity/unity.c
        tests/unit/mock_hal.c
        tests/unit/test_temp_monitor.c
    )
    target_include_directories(unit_tests PRIVATE
        include
        tests/unit
        tests/unit/unity
    )
    target_compile_options(unit_tests PRIVATE -Wall -Wextra -Werror -O0 -g)
    target_link_libraries(unit_tests PRIVATE app_lib)

    add_test(NAME temp_monitor_unit_tests COMMAND unit_tests)
else()
    set(LINKER_SCRIPT "${CMAKE_SOURCE_DIR}/src/hal/stm32f446re.ld")

    add_executable(firmware.elf
        src/main.c
        src/app/temp_monitor.c
        src/hal/hal_stm32f4.c
        src/hal/startup_stm32f446re.c
    )
    target_include_directories(firmware.elf PRIVATE include src/hal)
    target_link_options(firmware.elf PRIVATE
        -T${LINKER_SCRIPT}
        -Wl,-Map=${CMAKE_BINARY_DIR}/firmware.map
    )
    set_target_properties(firmware.elf PROPERTIES
        LINK_DEPENDS "${LINKER_SCRIPT}"
    )

    add_custom_command(TARGET firmware.elf POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:firmware.elf> ${CMAKE_BINARY_DIR}/firmware.bin
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:firmware.elf> ${CMAKE_BINARY_DIR}/firmware.hex
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:firmware.elf>
        COMMENT "Generating firmware.bin, firmware.hex and printing size"
    )
endif()
