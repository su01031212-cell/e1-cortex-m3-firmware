#!/usr/bin/env python3
"""Run the firmware under QEMU for a few seconds and print the UART log.

Usage:  python3 tools/capture.py build/firmware.elf build/uart.txt [seconds]

Used by "make capture".  The firmware itself never exits, so the script
stops QEMU after N seconds and dumps the captured UART output.
"""
import os
import subprocess
import sys
import time

elf, out = sys.argv[1], sys.argv[2]
seconds = float(sys.argv[3]) if len(sys.argv) > 3 else 3.0
qemu = os.environ.get("QEMU", "qemu-system-arm")

if os.path.exists(out):
    os.remove(out)

proc = subprocess.Popen(
    [qemu, "-M", "mps2-an385", "-cpu", "cortex-m3", "-nographic",
     "-monitor", "none", "-serial", "file:" + out, "-kernel", elf],
    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

time.sleep(seconds)
proc.terminate()
try:
    proc.wait(timeout=5)
except subprocess.TimeoutExpired:
    proc.kill()

print(open(out, "r", encoding="utf-8", errors="replace").read())
