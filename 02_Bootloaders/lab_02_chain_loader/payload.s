/* payload.s - The code being loaded */
.global _start
_start:
    ldr x0, =0x09000000
    mov w1, #'!'
    str w1, [x0]
    
    mov w1, #'W'
    str w1, [x0]
    
    mov w1, #'O'
    str w1, [x0]
    
    mov w1, #'W'
    str w1, [x0]
    
    b .
