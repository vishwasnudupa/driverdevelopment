/*
 * loader.s - Loads a payload from memory and jumps to it.
 * 
 * In a real scenario, this would read from Disk/Flash.
 * Here, we assume the payload is loaded at 0x40100000 by QEMU (-device loader).
 */

.global _start

_start:
    /* 1. Print "Loading..." */
    ldr x0, =0x09000000     /* UART Base */
    mov w1, #'L'
    str w1, [x0]
    
    /* 2. Relocate/Copy Payload (Simulated)
     * Let's say we want to move code from 0x40100000 to 0x40200000
     * just to show we can move data.
     */
    ldr x1, =0x40100000     /* Source */
    ldr x2, =0x40200000     /* Dest */
    mov x3, #16             /* Copy 16 bytes (tiny payload) */

copy_loop:
    ldr w4, [x1], #4        /* Load word, increment src */
    str w4, [x2], #4        /* Store word, increment dst */
    subs x3, x3, #4
    b.ne copy_loop

    /* 3. Jump to the new location */
    ldr x0, =0x09000000
    mov w1, #'J'
    str w1, [x0]            /* Print 'J' (Jump) */
    
    ldr x30, =0x40200000    /* Target Address */
    br x30                  /* Branch to Register */

hang:
    b hang
