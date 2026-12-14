#include "mps2_an385.h"
#include "uart.h"
#include "checks.h"

extern uint32_t g_vectors[];

static void boot_info(void)
{
    uint32_t sp;

    __asm volatile ("mov %0, sp" : "=r"(sp));

    uart_puts("[boot]\r\n");
    uart_puts("    current MSP        = ");
    uart_puthex(sp);
    uart_puts("\r\n    SCB->VTOR          = ");
    uart_puthex(SCB->VTOR);
    uart_puts("\r\n    vector[0] (SP)     = ");
    uart_puthex(g_vectors[0]);
    uart_puts("\r\n    vector[1] (reset)  = ");
    uart_puthex(g_vectors[1]);
    uart_puts("\r\n");
}

int main(void)
{
    uart_init();

    uart_puts("\r\n");
    uart_puts("==============================================\r\n");
    uart_puts(" E1 - Cortex-M3 bare-metal firmware\r\n");
    uart_puts(" target : MPS2 AN385 (qemu -M mps2-an385)\r\n");
    uart_puts(" vectors: 16 exceptions + 32 IRQs, no SDK\r\n");
    uart_puts(" output : UART0 0x40004000, no semihosting\r\n");
    uart_puts("==============================================\r\n");

    boot_info();
    run_checks();

    uart_puts("\r\n[halt] main loop, waiting forever\r\n");
    for (;;) {
    }
}
