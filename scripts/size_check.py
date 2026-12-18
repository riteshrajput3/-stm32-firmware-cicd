#!/usr/bin/env python3
"""Parse arm-none-eabi-size output, enforce flash/RAM budgets, and emit JSON + Markdown."""

import argparse
import json
import os
import re
import subprocess
import sys
from pathlib import Path


def parse_size_output(output: str) -> dict:
    """Parse Berkeley-format output from arm-none-eabi-size."""
    lines = [line.strip() for line in output.splitlines() if line.strip()]
    for line in lines:
        match = re.match(r"^(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+([0-9a-fA-F]+)\s+(.+)$", line)
        if match:
            text = int(match.group(1))
            data = int(match.group(2))
            bss = int(match.group(3))
            dec = int(match.group(4))
            filename = match.group(6).strip()
            return {
                "file": filename,
                "text": text,
                "data": data,
                "bss": bss,
                "dec": dec,
                "flash_bytes": text + data,
                "ram_bytes": data + bss,
            }
    raise ValueError(f"Could not parse size output:\n{output}")


def format_markdown(usage: dict, budget: dict, flash_ok: bool, ram_ok: bool) -> str:
    flash_pct = (usage["flash_bytes"] / budget["flash_budget_bytes"]) * 100.0
    ram_pct = (usage["ram_bytes"] / budget["ram_budget_bytes"]) * 100.0
    flash_status = "PASS" if flash_ok else "EXCEEDED"
    ram_status = "PASS" if ram_ok else "EXCEEDED"

    return "\n".join([
        "### Firmware Size Report",
        "",
        "| Memory | Used (bytes) | Budget (bytes) | Usage | Status |",
        "| --- | ---: | ---: | ---: | --- |",
        f"| Flash (`.text` + `.data`) | {usage['flash_bytes']} | {budget['flash_budget_bytes']} | {flash_pct:.1f}% | {flash_status} |",
        f"| RAM (`.data` + `.bss`) | {usage['ram_bytes']} | {budget['ram_budget_bytes']} | {ram_pct:.1f}% | {ram_status} |",
        "",
        f"Sections: `.text={usage['text']}`, `.data={usage['data']}`, `.bss={usage['bss']}`",
        "",
    ])


def main() -> int:
    parser = argparse.ArgumentParser(description="Check STM32 firmware size against budget.")
    parser.add_argument("--elf", default="build/arm/firmware.elf", help="Path to firmware ELF")
    parser.add_argument("--budget", default="size_budget.json", help="Path to size_budget.json")
    parser.add_argument("--output", default="size_report.json", help="Output JSON report path")
    parser.add_argument("--size-cmd", default="arm-none-eabi-size", help="Size binary to invoke")
    parser.add_argument("--raw-output", default=None, help="Optional raw size output (for testing)")
    args = parser.parse_args()

    budget = json.loads(Path(args.budget).read_text(encoding="utf-8"))

    if args.raw_output is not None:
        raw = args.raw_output
    else:
        proc = subprocess.run(
            [args.size_cmd, args.elf],
            check=True,
            capture_output=True,
            text=True,
        )
        raw = proc.stdout

    usage = parse_size_output(raw)
    flash_ok = usage["flash_bytes"] <= budget["flash_budget_bytes"]
    ram_ok = usage["ram_bytes"] <= budget["ram_budget_bytes"]

    report = {
        **usage,
        "flash_budget_bytes": budget["flash_budget_bytes"],
        "ram_budget_bytes": budget["ram_budget_bytes"],
        "flash_ok": flash_ok,
        "ram_ok": ram_ok,
        "passed": flash_ok and ram_ok,
    }
    Path(args.output).write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")

    summary_md = format_markdown(usage, budget, flash_ok, ram_ok)
    print(summary_md)

    step_summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if step_summary:
        with open(step_summary, "a", encoding="utf-8") as fh:
            fh.write(summary_md)

    if not report["passed"]:
        print("ERROR: Firmware size budget exceeded!", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
