/* 
 * boot.s - A minimal bootloader for QEMU 'virt' machine
 * 
 * QEMU loads the kernel at 0x40000000.
 * The UART0 (PL011) is at address 0x09000000.
 */

.global _start

.section .text
_start:
    /* 1. Print 'H' to UART */
    ldr x0, =0x09000000     /* Load UART base address */
    mov w1, #'H'            /* Move 'H' into w1 */
    str w1, [x0]            /* Store w1 to UART Data Register */

    /* 2. Print 'i' */
    mov w1, #'i'
    str w1, [x0]

    /* 3. Print '!' */
    mov w1, #'!'
    str w1, [x0]

    /* 4. Hang forever */
hang:
    b hang
