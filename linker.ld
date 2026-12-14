/*
 * Linker script for the MPS2 AN385 (Cortex-M3).
 *
 * 0x00000000 - 0x003FFFFF : 4 MB ZBT SSRAM1, code / read-only data
 * 0x20000000 - 0x203FFFFF : 4 MB ZBT SSRAM2/3, .data / .bss / stack
 *
 * The .data load image is stored in SSRAM1 right after .text and copied
 * to SSRAM2 by Reset_Handler - this exercises the startup code.
 */
ENTRY(Reset_Handler)

MEMORY
{
    CODE (rx)  : ORIGIN = 0x00000000, LENGTH = 4M
    RAM  (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    .isr_vector :
    {
        KEEP(*(.isr_vector))
    } > CODE

    .text :
    {
        *(.text.Reset_Handler)
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > CODE

    .data :
    {
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > CODE
    _sidata = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    . = ALIGN(8);
    _end = .;
}
