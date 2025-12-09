.global _start
.extern main

.section .text
_start:
    /* Setup Stack Pointer (somewhere safe in RAM) */
    ldr x30, =0x48000000
    mov sp, x30

    /* Jump to C code */
    bl main

    /* Hang if main returns */
hang:
    b hang
