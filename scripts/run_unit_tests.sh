#!/usr/bin/env bash
set -euo pipefail

MIN_COVERAGE=${MIN_COVERAGE:-80}
BUILD_DIR=${1:-build/host}
COV_DIR=${2:-coverage}

cmake -B "${BUILD_DIR}" -G Ninja -DBUILD_HOST_TESTS=ON
cmake --build "${BUILD_DIR}"
ctest --test-dir "${BUILD_DIR}" --output-on-failure

mkdir -p "${COV_DIR}"
lcov --capture \
     --directory "${BUILD_DIR}" \
     --output-file "${COV_DIR}/coverage.info" \
     --rc branch_coverage=1

lcov --extract "${COV_DIR}/coverage.info" \
     "*/src/app/*" \
     --output-file "${COV_DIR}/app_coverage.info" \
     --rc branch_coverage=1

genhtml "${COV_DIR}/app_coverage.info" \
        --output-directory "${COV_DIR}/html" \
        --branch-coverage

SUMMARY=$(lcov --summary "${COV_DIR}/app_coverage.info" 2>&1)
echo "${SUMMARY}"

LINE_PCT=$(echo "${SUMMARY}" | awk '/lines\.*:/ { gsub(/%/, "", $2); print int($2) }')
if [ -z "${LINE_PCT}" ]; then
    echo "ERROR: Could not parse line coverage percentage." >&2
    exit 1
fi

echo "Application line coverage: ${LINE_PCT}% (threshold: ${MIN_COVERAGE}%)"
if [ "${LINE_PCT}" -lt "${MIN_COVERAGE}" ]; then
    echo "ERROR: Coverage ${LINE_PCT}% is below minimum threshold ${MIN_COVERAGE}%!" >&2
    exit 1
fi
