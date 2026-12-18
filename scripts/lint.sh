#!/usr/bin/env bash
set -euo pipefail

COMPILE_DB_DIR=${1:-build/host}

if [ ! -f "${COMPILE_DB_DIR}/compile_commands.json" ]; then
    echo "Generating compile_commands.json in ${COMPILE_DB_DIR}..."
    cmake -B "${COMPILE_DB_DIR}" -G Ninja -DBUILD_HOST_TESTS=ON
fi

echo "=== Running cppcheck ==="
CPPCHECK_ARGS=(
    --enable=warning,style,performance,portability
    --std=c11
    --inline-suppr
    --error-exitcode=1
    -I include
    src/app/temp_monitor.c
    src/main.c
)

if [ -f /usr/share/cppcheck/addons/misra.py ]; then
    echo "MISRA addon detected, enabling MISRA checks..."
    CPPCHECK_ARGS+=(--addon=misra)
fi

cppcheck "${CPPCHECK_ARGS[@]}"

echo "=== Running clang-tidy ==="
clang-tidy -p "${COMPILE_DB_DIR}" src/app/temp_monitor.c

echo "Static analysis passed."
