#include <stdint.h>

#define UART0_BASE      0x09000000
#define UART0_DR        (*((volatile uint32_t *)(UART0_BASE + 0x00)))
#define UART0_IMSC      (*((volatile uint32_t *)(UART0_BASE + 0x38)))
#define UART0_ICR       (*((volatile uint32_t *)(UART0_BASE + 0x44)))

/* GIC (Generic Interrupt Controller) Distributor & CPU Interface */
#define GICD_BASE       0x08000000
#define GICC_BASE       0x08010000

#define GICD_CTLR       (*((volatile uint32_t *)(GICD_BASE + 0x000)))
#define GICD_ISENABLER  ((volatile uint32_t *)(GICD_BASE + 0x100))
#define GICD_ITARGETSR  ((volatile uint32_t *)(GICD_BASE + 0x800))

#define GICC_CTLR       (*((volatile uint32_t *)(GICC_BASE + 0x000)))
#define GICC_PMR        (*((volatile uint32_t *)(GICC_BASE + 0x004)))
#define GICC_IAR        (*((volatile uint32_t *)(GICC_BASE + 0x00C)))
#define GICC_EOIR       (*((volatile uint32_t *)(GICC_BASE + 0x010)))

/* Ring Buffer */
#define BUFFER_SIZE 128
volatile char rx_buffer[BUFFER_SIZE];
volatile int rx_head = 0;
volatile int rx_tail = 0;

void uart_init() {
    /* Enable RX Interrupts in UART */
    UART0_IMSC = (1 << 4); /* RXIM */
}

void gic_init() {
    /* 1. Distributor Setup */
    GICD_CTLR = 0; /* Disable */
    
    /* Enable UART Interrupt (ID 33 on QEMU virt) */
    /* 33 / 32 = Index 1, Bit 1 */
    GICD_ISENABLER[1] = (1 << 1); 
    
    /* Route to CPU 0 */
    /* 33 / 4 = Index 8. Byte offset 1. */
    /* Simplified: Just write 0x01010101 to all targets for now */
    GICD_ITARGETSR[8] = 0x01010101;

    GICD_CTLR = 1; /* Enable */

    /* 2. CPU Interface Setup */
    GICC_PMR = 0xFF; /* Priority Mask: Allow all */
    GICC_CTLR = 1;   /* Enable */
}

/* Interrupt Handler (called from assembly) */
void irq_handler() {
    uint32_t id = GICC_IAR; /* Acknowledge */

    if (id == 33) {
        /* Read char (clears interrupt source in UART) */
        char c = (char)UART0_DR;
        
        /* Add to Ring Buffer */
        int next = (rx_head + 1) % BUFFER_SIZE;
        if (next != rx_tail) {
            rx_buffer[rx_head] = c;
            rx_head = next;
        }
        
        /* Clear UART Interrupt */
        UART0_ICR = (1 << 4);
    }

    GICC_EOIR = id; /* End of Interrupt */
}

char uart_getc_blocking() {
    /* Wait for data in Ring Buffer */
    while (rx_head == rx_tail);
    
    char c = rx_buffer[rx_tail];
    rx_tail = (rx_tail + 1) % BUFFER_SIZE;
    return c;
}

void main() {
    uart_init();
    gic_init();
    
    /* Enable Interrupts (PSTATE.I) - done in start.s usually, 
       but here we assume start.s does 'msr daifclr, #2' */

    while (1) {
        /* Echo back */
        char c = uart_getc_blocking();
        UART0_DR = c; 
    }
}
