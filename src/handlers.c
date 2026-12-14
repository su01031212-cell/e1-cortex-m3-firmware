#include "uart.h"

/* Fault handlers.
 * The HardFault handler prints a marker so a crash is visible on the UART
 * instead of silently stopping the CPU.                                */
void HardFault_Handler(void)
{
    uart_puts("\r\n[HARDFAULT]\r\n");
    for (;;) {
    }
}

void Default_Handler(void)
{
    for (;;) {
    }
}

void NMI_Handler(void)        { Default_Handler(); }
void MemManage_Handler(void)  { Default_Handler(); }
void BusFault_Handler(void)   { Default_Handler(); }
void UsageFault_Handler(void) { Default_Handler(); }
void SVC_Handler(void)        { Default_Handler(); }
void DebugMon_Handler(void)   { Default_Handler(); }
void PendSV_Handler(void)     { Default_Handler(); }
void SysTick_Handler(void)    { Default_Handler(); }
