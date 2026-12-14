/*
 * Cortex-M3 / MPS2 AN385 startup: vector table + reset handler.
 * Hand written, no CMSIS startup file.
 */
    .syntax unified
    .cpu cortex-m3
    .thumb

/* ------------------------------------------------------------------ */
/* Vector table: 16 core exceptions + 32 external interrupts           */
/* ------------------------------------------------------------------ */
    .section .isr_vector, "a", %progbits
    .align 2
    .global g_vectors
    .type g_vectors, %object
g_vectors:
    .word _estack                /* 0x00: initial stack pointer   */
    .word Reset_Handler          /* 0x04: reset                   */
    .word NMI_Handler            /* 0x08                          */
    .word HardFault_Handler      /* 0x0C                          */
    .word MemManage_Handler      /* 0x10                          */
    .word BusFault_Handler       /* 0x14                          */
    .word UsageFault_Handler     /* 0x18                          */
    .word 0                      /* 0x1C reserved                 */
    .word 0
    .word 0
    .word 0
    .word SVC_Handler            /* 0x2C                          */
    .word DebugMon_Handler       /* 0x30                          */
    .word 0                      /* 0x34 reserved                 */
    .word PendSV_Handler         /* 0x38                          */
    .word SysTick_Handler        /* 0x3C                          */
    .rept 32
    .word Default_Handler        /* external interrupts IRQ0..31   */
    .endr
    .size g_vectors, .-g_vectors

/* ------------------------------------------------------------------ */
/* Reset handler: copy .data, zero .bss, call main                     */
/* ------------------------------------------------------------------ */
    .section .text.Reset_Handler, "ax", %progbits
    .thumb_func
    .global Reset_Handler
    .type Reset_Handler, %function
Reset_Handler:
    /* .data: _sidata (load address in code) -> _sdata .. _edata (RAM) */
    ldr     r0, =_sidata
    ldr     r1, =_sdata
    ldr     r2, =_edata
copy_data:
    cmp     r1, r2
    bhs     copy_done
    ldr     r3, [r0], #4
    str     r3, [r1], #4
    b       copy_data
copy_done:

    /* .bss: _sbss .. _ebss -> zero */
    ldr     r1, =_sbss
    ldr     r2, =_ebss
    movs    r3, #0
zero_bss:
    cmp     r1, r2
    bhs     zero_done
    str     r3, [r1], #4
    b       zero_bss
zero_done:

    /* Point VTOR at our vector table (reset value is 0 already) */
    ldr     r0, =g_vectors
    ldr     r1, =0xE000ED08      /* SCB->VTOR */
    str     r0, [r1]

    bl      main
    b       .
    .size Reset_Handler, .-Reset_Handler
