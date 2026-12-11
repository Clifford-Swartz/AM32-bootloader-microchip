/*
 * GCC linker script for AM32 4 KB Bootloader on Microchip PIC32CM1216MC00032
 *   0x00000000 - 0x00000FDF : Bootloader code & vectors
 *   0x00000FE0 - 0x00000FFF : .devinfo (32 bytes, AM32 Configurator handshake)
 *   0x20000000 - 0x20003FFF : 16 KB SRAM
 */

OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(Reset_Handler)

MEMORY
{
    rom     (rx)  : ORIGIN = 0x00000000, LENGTH = 0x00000FE0
    devinfo (r)   : ORIGIN = 0x00000FE0, LENGTH = 0x00000020
    ram     (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00004000
}

STACK_SIZE = 0x0400;
HEAP_SIZE  = 0x0000;

SECTIONS
{
    .vectors :
    {
        . = ALIGN(4);
        _sfixed = .;
        KEEP(*(.vectors .vectors.*))
        . = ALIGN(4);
    } > rom

    .text :
    {
        . = ALIGN(4);
        *(.text .text.* .gnu.linkonce.t.*)
        *(.glue_7t) *(.glue_7)
        *(.rodata .rodata* .gnu.linkonce.r.*)
        . = ALIGN(4);
        __preinit_array_start = .;
        KEEP(*(.preinit_array))
        __preinit_array_end = .;
        __init_array_start = .;
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array))
        __init_array_end = .;
        _efixed = .;
    } > rom

    . = ALIGN(4);
    _etext = .;

    .devinfo :
    {
        . = ALIGN(4);
        KEEP(*(.devinfo))
        . = ALIGN(4);
    } > devinfo

    .relocate : AT(_etext)
    {
        . = ALIGN(4);
        _srelocate = .;
        *(.ramfunc .ramfunc.*)
        *(.data .data.*)
        . = ALIGN(4);
        _erelocate = .;
    } > ram

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        _szero = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
        _ezero = .;
    } > ram

    .stack (NOLOAD) :
    {
        . = ALIGN(8);
        _sstack = .;
        . = . + STACK_SIZE;
        . = ALIGN(8);
        _estack = .;
    } > ram

    _end = .;
}
