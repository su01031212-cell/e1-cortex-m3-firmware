# E1 — Cortex-M3 bare-metal firmware (MPS2 AN385)

Small bare-metal firmware for the **ARM MPS2 AN385** board (Cortex-M3), developed for
the Quarkslab internship task E1.  It is written from scratch: no vendor SDK, HAL,
IDE startup file and no RTOS.  The only output channel is the on-board CMSDK APB
UART0 (no semihosting).

The firmware prints a short banner, prints the boot state, then runs **three
independent checks** that decide whether it is executing on an emulator (QEMU
`mps2-an385`) or on real silicon, and prints the raw register values and the verdict.

## Repository layout

```
Makefile                 build / run / capture / clean
linker.ld                memory layout, vector table at 0x00000000
src/startup.s            vector table (16 exceptions + 32 IRQs) and Reset_Handler
src/main.c               banner, boot report, calls the checks, idle loop
src/uart.c / uart.h      CMSDK APB UART0 polling driver + hex/dec output
src/checks.c / checks.h  the three emulator checks and the final judgement
src/handlers.c           fault and default handlers (HardFault prints a marker)
include/mps2_an385.h     handwritten register definitions (SCB, DWT, SysTick, UART, SCC)
tools/capture.py         optional helper for `make capture`
artifacts/firmware.elf   built ELF (evidence)
artifacts/uart.txt       UART log captured from QEMU (evidence)
docs/probe-rejected.log  raw log of the one-off probe that shortlisted the checks
```

## Submission checklist

| Requirement | Where |
|---|---|
| Source | `src/`, `include/` |
| Makefile (`make run` builds and runs) | `Makefile` |
| ELF file | `artifacts/firmware.elf` |
| Boot process / check principle / measured vs expected / failed attempts / tools & AI | this file, `README.zh.md` |
| Raw evidence | `artifacts/uart.txt`, `docs/probe-rejected.log` |

## Requirements

* Arm GNU Toolchain for `arm-none-eabi` — tested with **13.2.rel1** (`arm-none-eabi-gcc 13.2.1`)
* QEMU with the `mps2-an385` machine — tested with **QEMU 10.2.0**
* GNU make — tested with **4.4.1**
* A POSIX shell (`make` recipes use `mkdir -p` / `rm -rf`; on Windows use Git Bash, MSYS2 or WSL)
* Optional: Python 3 for `make capture`

Example build/run:

```sh
make              # -> build/firmware.elf
make run          # qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -kernel build/firmware.elf
make capture      # run 3 s, print the UART log, exit
make clean
```

`make run` leaves QEMU running (the firmware ends in an idle loop, like any bare-metal
program).  Press **Ctrl-A** then **X** to quit.  `make capture` is the non-interactive
variant used to produce `artifacts/uart.txt`.

## Demo

![demo](docs/demo.gif)

Terminal replay of the actual UART output captured in `artifacts/uart.txt`
(`make run` reproduces it live under QEMU).

## Boot sequence

1. **Reset.** On reset the Cortex-M3 loads the initial stack pointer from `0x00000000`
   and the reset vector from `0x00000004`.  The linker script places `.isr_vector`
   first, so the vector table starts at address 0.
   * `vector[0]` = `_estack` = `0x20400000` (top of SSRAM2)
   * `vector[1]` = `Reset_Handler | 1` (Thumb bit set) — the dump shows `0x000000C1`
2. **Reset_Handler** (`src/startup.s`):
   * copies `.data` from its load address in SSRAM1 to its run address in
     SSRAM2 (`_sidata` → `_sdata .. _edata`);
   * zeroes `.bss` (`_sbss .. _ebss`);
   * writes `SCB->VTOR = &g_vectors`;
   * calls `main()`.
3. **main()**: initialises UART0 (`BAUDDIV=16`, `CTRL=1` → TX enable), prints the
   banner and the boot report (current MSP, VTOR, vector[0], vector[1]), runs the
   three probes, prints the result and stays in a `for(;;)` loop.
4. **Faults.** `HardFault_Handler` prints `[HARDFAULT]` and halts; the other exception
   and IRQ slots fall into `Default_Handler`.

Memory layout used by `linker.ld`:

| Region | Address | Size | Contents |
|---|---|---|---|
| SSRAM1 (`CODE`) | `0x00000000` | 4 MB | `.isr_vector`, `.text`, `.rodata`, load image of `.data` |
| SSRAM2 (`RAM`)  | `0x20000000` | 4 MB | `.data`, `.bss`, stack (`_estack = 0x20400000`) |

The linker script also keeps the vector table with `KEEP(*(.isr_vector))` so the
linker cannot discard it.

## UART (no semihosting)

CMSDK APB UART0 is mapped at `0x40004000`.  The driver only uses:

| Offset | Register | Use |
|---|---|---|
| `0x00` | `DATA` | write a byte to transmit |
| `0x04` | `STATE` | bit 0 = TX buffer full |
| `0x08` | `CTRL` | bit 0 = TX enable |
| `0x14` | `BAUDDIV` | set to 16 |

`uart_putc()` polls `STATE` until TX is not full, then writes `DATA`.  No `bkpt 0xAB`
or any other semihosting call is used, and QEMU is started without `-semihosting`.

## Emulator checks

The task asks for at least two independent checks.  Three are implemented; each
reads a different kind of hardware resource.

### Probe 1 — CPU identification (`SCB->CPUID`, `0xE000ED00`)

The CPUID register encodes implementer, part number (0xC23 = Cortex-M3), revision and
patch level.  The revision is fixed by the silicon.

* QEMU `cortex-m3` model reports **`0x410FC231`** → Cortex-M3 **r0p1**
* The Cortex-M3 in the MPS2 AN385 FPGA image is **r2p0**, CPUID **`0x412FC230`**

Verdict: emulator if the read value equals the QEMU revision (`0x410FC231`); real
hardware if it is a different Cortex-M3 revision (the AN385 image uses r2p0,
`0x412FC230`); otherwise unknown.

### Probe 2 — DWT cycle counter (`DWT`, `0xE0001000`)

`DWT->CTRL` bit 0 (`CYCCNTENA`) enables the 32-bit cycle counter `DWT->CYCCNT`.  On
real Cortex-M3 hardware the counter advances once per core clock; reading it before
and after a 1000-iteration busy loop must show a non-zero delta.

QEMU does not model the DWT: `DWT->CTRL` reads back `0x00000000` and both `CYCCNT`
reads are `0x00000000`, so the delta is 0 → emulator.

### Probe 3 — CoreSight ROM table (`0xE00FF000`)

A real Cortex-M3 exposes a CoreSight ROM table for its debug components at
`0xE00FF000`.  The table starts with component entries and has standard component ID
registers at `0xE00FFFD0..`; `CID0` for an ARM component is `0x0D`.

QEMU returns `0x00000000` for the entries, `CID0` and `PID0` → emulator.

### Verdict logic

Each probe votes EMULATOR, REAL HARDWARE or UNKNOWN.  The final verdict is the majority;
a tie or disagreement is reported as UNKNOWN rather than guessed.

## Measured values (QEMU) and expected values (real AN385)

Measurement environment: QEMU 10.2.0 `qemu-system-arm -M mps2-an385 -cpu cortex-m3`,
host Windows 11, Arm GNU Toolchain 13.2.rel1.  Full log in `artifacts/uart.txt`.

| # | Probe | Address | Measured on QEMU | Expected on real AN385 | Verdict |
|---|---|---|---|---|---|
| 1 | `SCB->CPUID` | `0xE000ED00` | `0x410FC231` (r0p1) | `0x412FC230` (r2p0) | emulator |
| 2 | `DWT->CTRL` after enable | `0xE0001000` | `0x00000000` | bit 0 set (counter enabled) | emulator |
| 2 | `DWT->CYCCNT` before/after loop | `0xE0001004` | `0x00000000` / `0x00000000`, delta 0 | counter increments | emulator |
| 3 | ROM table entry 0 / 1 | `0xE00FF000` / `0xE00FF004` | `0x00000000` / `0x00000000` | non-zero entries | emulator |
| 3 | ROM table `CID0` | `0xE00FFFD0` | `0x00000000` | `0x0D` (ARM component) | emulator |

Final output:

```
[probe 1] CPUID ...            verdict = EMULATOR
[probe 2] DWT cycle counter... verdict = EMULATOR
[probe 3] CoreSight ROM table  verdict = EMULATOR
==================== RESULT ====================
    votes for EMULATOR : 3 / 3
    votes for HARDWARE : 0 / 3
    FINAL              : EMULATOR (QEMU) - not real silicon
```

The reasoning behind the expected values is from the ARM Cortex-M3 Technical
Reference Manual (DDI 0337) and the ARM MPS2 Technical Reference Manual (100112):
the CPUID revision is a property of the core, the DWT is part of the Cortex-M3 debug
system, and the ROM table is the standard CoreSight discovery table.  A board built
from a different Cortex-M3 revision may change the exact value in probe 1; probes 2
and 3 are independent of the revision.

## Failed / abandoned attempts

These were tried on the same QEMU and rejected as discriminators:

| Candidate | Measured on QEMU | Why it was dropped |
|---|---|---|
| SCS `PID4` / `PID0` / `CID0` (`0xE000EFD0`, `0xE000EFE0`, `0xE000EFF0`) | `0x00` / `0x00` / `0x0D` | QEMU models `CID0 = 0x0D` exactly like ARM's component IDs, so it does not separate emulator from silicon |
| CMSDK UART ID registers (`0x40004FD0`, `0x40004FE0`, `0x40004FF0`) | `0x04` / `0x21` / `0x0D` | QEMU reproduces the standard PrimeCell/CMSDK IDs; no difference |
| `SYST_CALIB` (`0xE000E01C`) | `0x0000270F` (9999) | `TENMS` is implementation-defined on real parts; without a documented AN385 value it cannot be a hard criterion |
| MPS2 SCC (`0x4002A000`) | `0x00000000` at offset 0, `0xFFFFFFFF` elsewhere | the SCC register map/ID values are not documented well enough to state an expected value; inconclusive |
| `0x40000000` (MPS2 system controller) | `0x00000000` | same problem — no reliable expected value |
| Semihosting-based detection (`BKPT 0xAB`) | — | forbidden by the task and unnecessary |

The pattern in the failures is the same: QEMU is quite faithful for the *documented*
peripheral ID registers, so those cannot detect it.  What it does not implement are
the debug/CPU-property resources used by the final three probes.

## Tools and AI use

* **Toolchain:** Arm GNU Toolchain 13.2.rel1 (`arm-none-eabi-gcc 13.2.1`), GNU make 4.4.1.
* **Emulator:** QEMU 10.2.0 (`qemu-system-arm -M mps2-an385 -cpu cortex-m3`).
* **Host:** Windows 11, PowerShell; the final capture used QEMU with
  `-serial file:build/uart.txt`.
* **AI assistance:** an AI assistant was used to plan the probe set, review the
  startup/linker code and debug the output formatting.  All measured values in this
  README come from actual runs on the QEMU above; none were fabricated.

## References

* ARM Cortex-M3 Technical Reference Manual, DDI 0337 (CPUID, DWT, ROM table).
* ARM MPS2 and MPS2+ Technical Reference Manual, 100112 (memory map, UART, SCC).
* QEMU documentation: `docs/system/arm/mps2.rst` (mps2-an385 machine, UART
  assignment, remapping caveat).
* CMSDK APB UART register map (DATA/STATE/CTRL/BAUDDIV).

## AI chat records

Excerpts from the actual AI session used for this task (the text is quoted from
the session; the layout was rendered for this README):

![AI chat 1](docs/ai-1.png)

![AI chat 2](docs/ai-2.png)

![AI chat 3](docs/ai-3.png)
