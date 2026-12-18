param(
    [Parameter(Position = 0)]
    [ValidateSet("docker-build", "build", "test", "lint", "sim", "size", "all", "clean")]
    [string]$Target = "all"
)

$ErrorActionPreference = "Stop"
$Image = "stm32-cicd-toolchain:local"
$RepoRoot = (Resolve-Path "$PSScriptRoot\..").Path

function Invoke-InDocker {
    param([string]$Command)
    docker run --rm -v "${RepoRoot}:/workspace" $Image bash -c $Command
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

switch ($Target) {
    "docker-build" {
        docker build -t $Image -f docker/Dockerfile .
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    "build" {
        Invoke-InDocker "cmake -B build/arm -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake && cmake --build build/arm"
    }
    "test" {
        Invoke-InDocker "bash scripts/run_unit_tests.sh"
    }
    "lint" {
        Invoke-InDocker "bash scripts/lint.sh"
    }
    "sim" {
        Invoke-InDocker "cmake -B build/arm -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake && cmake --build build/arm && bash scripts/run_sim_tests.sh"
    }
    "size" {
        Invoke-InDocker "cmake -B build/arm -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake && cmake --build build/arm && python3 scripts/size_check.py --elf build/arm/firmware.elf --budget size_budget.json --output size_report.json"
    }
    "all" {
        & $PSCommandPath "docker-build"
        & $PSCommandPath "build"
        & $PSCommandPath "test"
        & $PSCommandPath "lint"
        & $PSCommandPath "sim"
        & $PSCommandPath "size"
    }
    "clean" {
        Remove-Item -Recurse -Force -ErrorAction SilentlyContinue build, coverage, renode-results, size_report.json
    }
}
