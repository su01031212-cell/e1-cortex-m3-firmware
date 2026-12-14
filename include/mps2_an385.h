/*
 * Minimal register definitions for the ARM MPS2 AN385 (Cortex-M3) board.
 * Written from the ARM documentation; no vendor SDK / CMSIS / HAL is used.
 */
#ifndef MPS2_AN385_H
#define MPS2_AN385_H

#include <stdint.h>

/* ------------------------------------------------------------------ */
/* CMSDK APB UART0 - MPS2 AN385: 0x40004000                            */
/* ------------------------------------------------------------------ */
#define UART0_BASE      0x40004000u

typedef struct {
    volatile uint32_t DATA;       /* 0x00  write: transmit, read: receive */
    volatile uint32_t STATE;      /* 0x04  bit0 TX full, bit1 RX full     */
    volatile uint32_t CTRL;       /* 0x08  bit0 TX enable, bit1 RX enable */
    volatile uint32_t INTSTATUS;  /* 0x0C */
    volatile uint32_t INTCLEAR;   /* 0x10 */
    volatile uint32_t BAUDDIV;    /* 0x14 */
} UartRegs;

#define UART0 ((UartRegs *)UART0_BASE)

/* ------------------------------------------------------------------ */
/* Cortex-M3 System Control Block                                      */
/* ------------------------------------------------------------------ */
#define SCB_BASE        0xE000ED00u

typedef struct {
    volatile uint32_t CPUID;      /* 0x00 */
    volatile uint32_t ICSR;       /* 0x04 */
    volatile uint32_t VTOR;       /* 0x08 */
    volatile uint32_t AIRCR;      /* 0x0C */
    volatile uint32_t SCR;        /* 0x10 */
    volatile uint32_t CCR;        /* 0x14 */
    volatile uint32_t SHPR1;      /* 0x18 */
    volatile uint32_t SHPR2;      /* 0x1C */
    volatile uint32_t SHPR3;      /* 0x20 */
    volatile uint32_t SHCSR;      /* 0x24 */
    volatile uint32_t CFSR;       /* 0x28 */
    volatile uint32_t HFSR;       /* 0x2C */
    volatile uint32_t DFSR;       /* 0x30 */
    volatile uint32_t MMFAR;      /* 0x34 */
    volatile uint32_t BFAR;       /* 0x38 */
    volatile uint32_t AFSR;       /* 0x3C */
} ScbRegs;

#define SCB ((ScbRegs *)SCB_BASE)

/* ------------------------------------------------------------------ */
/* DWT - Data Watchpoint and Trace (Cortex-M3 debug)                    */
/* ------------------------------------------------------------------ */
#define DWT_BASE        0xE0001000u

typedef struct {
    volatile uint32_t CTRL;        /* 0x00 bit0 CYCCNTENA */
    volatile uint32_t CYCCNT;      /* 0x04 cycle counter  */
    volatile uint32_t COMP0;       /* 0x08 */
} DwtRegs;

#define DWT ((DwtRegs *)DWT_BASE)

/* ------------------------------------------------------------------ */
/* SysTick                                                              */
/* ------------------------------------------------------------------ */
#define SYST_BASE       0xE000E010u

typedef struct {
    volatile uint32_t CTRL;    /* 0x00 */
    volatile uint32_t LOAD;    /* 0x04 */
    volatile uint32_t VAL;     /* 0x08 */
    volatile uint32_t CALIB;   /* 0x0C */
} SystickRegs;

#define SYST ((SystickRegs *)SYST_BASE)

/* ------------------------------------------------------------------ */
/* MPS2 board specific addresses                                        */
/* ------------------------------------------------------------------ */
#define MPS2_SCC_BASE      0x4002A000u   /* Serial Configuration Controller */
#define CORESIGHT_ROM_BASE 0xE00FF000u   /* ROM table inside PPB            */

/* ------------------------------------------------------------------ */
/* Small helper for the two debug probes: read an absolute address      */
/* ------------------------------------------------------------------ */
static inline uint32_t rd32(uint32_t addr)
{
    return *(volatile uint32_t *)addr;
}

#endif /* MPS2_AN385_H */
