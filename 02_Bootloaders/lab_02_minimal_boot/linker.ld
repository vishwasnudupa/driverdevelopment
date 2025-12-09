ENTRY(_start)

SECTIONS
{
    /* QEMU loads the kernel at 0x40000000 */
    . = 0x40000000;

    .text : {
        *(.text)
    }

    .data : {
        *(.data)
    }

    .bss : {
        *(.bss)
    }
}
