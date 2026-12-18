#!/usr/bin/env bash
set -euo pipefail

RESULTS_DIR=${1:-renode-results}
mkdir -p "${RESULTS_DIR}"

renode-test --results-dir "${RESULTS_DIR}" tests/sim/temp_monitor.robot
