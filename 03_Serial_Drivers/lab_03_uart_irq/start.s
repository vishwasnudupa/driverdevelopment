.global _start
.extern main
.extern irq_handler

.section .text
_start:
    /* 1. Setup Vector Table */
    ldr x0, =vector_table
    msr vbar_el1, x0

    /* 2. Setup Stack */
    ldr x30, =0x48000000
    mov sp, x30

    /* 3. Enable Interrupts (Clear 'I' bit in DAIF) */
    msr daifclr, #2

    /* 4. Jump to C */
    bl main
hang:
    b hang

/* Minimal Vector Table */
.align 11
vector_table:
    .org 0x000  /* Current EL with SP0 */
    b .
    .org 0x080  /* Current EL with SPx (IRQ) */
    b irq_wrapper
    .org 0x100
    b .
    .org 0x180
    b .
    /* ... others ignored for now ... */

irq_wrapper:
    /* Save Context */
    stp x0, x1, [sp, #-16]!
    stp x2, x3, [sp, #-16]!
    /* ... save others ... */
    
    bl irq_handler
    
    /* Restore Context */
    ldp x2, x3, [sp], #16
    ldp x0, x1, [sp], #16
    eret
