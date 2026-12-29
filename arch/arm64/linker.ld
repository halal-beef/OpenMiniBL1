ENTRY(_start)

SECTIONS
{
    . = 0x02022000;

    /DISCARD/ : {
        *(.interp)
        *(.note*)
        *(.comment)
        *(.dynamic)
        *(.dynsym)
        *(.dynstr)
        *(.rela*)
        *(.rela.*)
        *(.gnu*)
    }

    .header : {
        KEEP(*(.header))
    }

    .text : {
        *(.text.startup*)
        *(.text*)
    }

    .rodata : { *(.rodata*) }
    .data   : { *(.data*) }

    .bss (NOLOAD) : {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    }
}
