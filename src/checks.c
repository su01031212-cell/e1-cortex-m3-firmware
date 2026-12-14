/*
 * Emulator / real-hardware checks.
 *
 * Three independent probes are used.  Each one reads a documented
 * Cortex-M3 resource and compares the observation with the behaviour of
 * a real MPS2 AN385 board:
 *
 *   1. CPUID      - the CPU revision is fixed by silicon.  QEMU's
 *                   cortex-m3 model reports r0p1 (0x410FC231); the
 *                   Cortex-M3 in the AN385 FPGA image is r2p0
 *                   (0x412FC230).
 *   2. DWT CYCCNT - the Cortex-M3 DWT cycle counter must count once per
 *                   clock when enabled.  QEMU does not implement DWT, so
 *                   the registers stay 0.
 *   3. CoreSight  - a real Cortex-M3 exposes a ROM table at 0xE00FF000
 *      ROM table   with non-zero component IDs.  QEMU leaves the whole
 *                   page at 0.
 *
 * The three use different mechanisms (CPU id, debug counter, memory
 * mapped component IDs), so a common cause is unlikely.
 */
#include "mps2_an385.h"
#include "uart.h"

#define CPUID_QEMU_R0P1        0x410FC231u
#define CPUID_AN385_M3_R2P0    0x412FC230u

static void print_line(const char *key, uint32_t value)
{
    uart_puts("    ");
    uart_puts(key);
    uart_puts(" = ");
    uart_puthex(value);
    uart_puts("\r\n");
}

/* ---------------- 1. CPUID ------------------------------------------ */
static int check_cpuid(void)
{
    uint32_t cpuid = SCB->CPUID;
    uint32_t implementer = (cpuid >> 24) & 0xFFu;
    uint32_t variant = (cpuid >> 20) & 0xFu;
    uint32_t part = (cpuid >> 4) & 0xFFFu;
    uint32_t revision = cpuid & 0xFu;
    int emulator = -1;

    uart_puts("\r\n[probe 1] CPUID (SCB->CPUID @ 0xE000ED00)\r\n");
    print_line("raw CPUID          ", cpuid);
    uart_puts("    implementer        = ");
    uart_puthex(implementer);
    uart_puts(",  part = ");
    uart_puthex(part);
    uart_puts("  (ARM Cortex-M3)\r\n");
    uart_puts("    revision           = r");
    uart_putdec(variant);
    uart_puts("p");
    uart_putdec(revision);
    uart_puts("\r\n");
    print_line("expected on HW AN385", CPUID_AN385_M3_R2P0);
    uart_puts("    QEMU cortex-m3     = r0p1 (0x410FC231)\r\n");

    if (cpuid == CPUID_QEMU_R0P1) {
        emulator = 1;                       /* QEMU reports r0p1 */
    } else if (implementer == 0x41u && part == 0xC23u) {
        emulator = 0;                       /* another Cortex-M3 revision: silicon */
    }
    uart_puts("    verdict            = ");
    uart_puts(emulator == 1 ? "EMULATOR" :
              emulator == 0 ? "REAL HARDWARE" : "UNKNOWN");
    uart_puts("\r\n");
    return emulator;
}

/* ---------------- 2. DWT cycle counter ------------------------------ */
static int check_dwt(void)
{
    uint32_t c0, c1, delta;

    uart_puts("\r\n[probe 2] DWT cycle counter (0xE0001000)\r\n");
    DWT->CTRL |= 1u;            /* CYCCNTENA */
    c0 = DWT->CYCCNT;
    for (volatile uint32_t i = 0; i < 1000u; i++) {
    }
    c1 = DWT->CYCCNT;
    delta = c1 - c0;

    print_line("DWT->CTRL          ", DWT->CTRL);
    print_line("CYCCNT before      ", c0);
    print_line("CYCCNT after       ", c1);
    print_line("delta              ", delta);
    uart_puts("    expected on HW     : counter advances (1 per core clock)\r\n");

    uart_puts("    verdict            = ");
    if (delta == 0u) {
        uart_puts("EMULATOR\r\n");
        return 1;
    }
    uart_puts("REAL HARDWARE\r\n");
    return 0;
}

/* ---------------- 3. CoreSight ROM table ---------------------------- */
static int check_rom_table(void)
{
    uint32_t entry0 = rd32(CORESIGHT_ROM_BASE + 0x000u);
    uint32_t entry1 = rd32(CORESIGHT_ROM_BASE + 0x004u);
    uint32_t cid0 = rd32(CORESIGHT_ROM_BASE + 0xFD0u);
    uint32_t pid0 = rd32(CORESIGHT_ROM_BASE + 0xFE0u);

    uart_puts("\r\n[probe 3] CoreSight ROM table (0xE00FF000)\r\n");
    print_line("ROM entry 0        ", entry0);
    print_line("ROM entry 1        ", entry1);
    print_line("CID0 (0xE00FFFD0)  ", cid0);
    print_line("PID0 (0xE00FFFE0)  ", pid0);
    uart_puts("    expected on HW     : non-zero entries, CID0 = 0x0D (ARM)\r\n");

    uart_puts("    verdict            = ");
    if (entry0 == 0u && entry1 == 0u && cid0 == 0u) {
        uart_puts("EMULATOR\r\n");
        return 1;
    }
    uart_puts("REAL HARDWARE\r\n");
    return 0;
}

/* ---------------- overall judgement --------------------------------- */
void run_checks(void)
{
    int v1 = check_cpuid();
    int v2 = check_dwt();
    int v3 = check_rom_table();
    int emu_votes = (v1 == 1) + (v2 == 1) + (v3 == 1);
    int hw_votes = (v1 == 0) + (v2 == 0) + (v3 == 0);

    uart_puts("\r\n==================== RESULT ====================\r\n");
    uart_puts("    votes for EMULATOR : ");
    uart_putdec((uint32_t)emu_votes);
    uart_puts(" / 3\r\n");
    uart_puts("    votes for HARDWARE : ");
    uart_putdec((uint32_t)hw_votes);
    uart_puts(" / 3\r\n");
    uart_puts("    FINAL              : ");
    if (emu_votes >= 2) {
        uart_puts("EMULATOR (QEMU) - not real silicon\r\n");
    } else if (hw_votes >= 2) {
        uart_puts("REAL HARDWARE\r\n");
    } else {
        uart_puts("UNKNOWN (probes disagree)\r\n");
    }
}
