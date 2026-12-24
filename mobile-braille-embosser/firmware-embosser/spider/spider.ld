/* The Spider's SD card bootloader takes the first 32 KB. */
MEMORY
{
    FLASH (rx) : ORIGIN = 0x08008000, LENGTH = 480K
    RAM (rwx)  : ORIGIN = 0x20000000, LENGTH = 128K
}
ENTRY(reset_handler)
SECTIONS
{
    .text : {
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH
    .ARM.exidx : { *(.ARM.exidx*) } > FLASH
    data_from = LOADADDR(.data);
    .data : {
        data_start = .;
        *(.data*)
        . = ALIGN(4);
        data_end = .;
    } > RAM AT > FLASH
    .bss (NOLOAD) : {
        bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        bss_end = .;
    } > RAM
    stack_top = ORIGIN(RAM) + LENGTH(RAM);
    ASSERT(bss_end + 8K < stack_top, "less than 8 KB left for the stack")
}
