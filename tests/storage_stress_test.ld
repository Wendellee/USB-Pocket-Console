ENTRY(storage_stress_tests_run)
SECTIONS
{
    . = 0x00010000;
    .text : { *(.text*) *(.rodata*) }
    . = 0x20000000;
    .data : { *(.data*) }
    .bss (NOLOAD) : { *(.bss*) *(COMMON) }
}
