#include <stdint.h>

/* PL011 UART Registers */
#define UART0_BASE      0x09000000
#define UART0_DR        (*((volatile uint32_t *)(UART0_BASE + 0x00)))
#define UART0_FR        (*((volatile uint32_t *)(UART0_BASE + 0x18)))
#define UART0_IBRD      (*((volatile uint32_t *)(UART0_BASE + 0x24)))
#define UART0_FBRD      (*((volatile uint32_t *)(UART0_BASE + 0x28)))
#define UART0_LCR_H     (*((volatile uint32_t *)(UART0_BASE + 0x2C)))
#define UART0_CR        (*((volatile uint32_t *)(UART0_BASE + 0x30)))
#define UART0_IMSC      (*((volatile uint32_t *)(UART0_BASE + 0x38)))
#define UART0_ICR       (*((volatile uint32_t *)(UART0_BASE + 0x44)))

/* Flag Register bits */
#define FR_TXFF         (1 << 5)    /* Transmit FIFO Full */
#define FR_RXFE         (1 << 4)    /* Receive FIFO Empty */

void uart_init()
{
    /* Disable UART */
    UART0_CR = 0;

    /* 
     * Baud Rate Calculation for 115200 with 24MHz clock:
     * Divider = 24000000 / (16 * 115200) = 13.0208
     * Integer part = 13
     * Fractional part = 0.0208 * 64 = 1.33 => 1
     */
    UART0_IBRD = 13;
    UART0_FBRD = 1;

    /* 8 bits, no parity, 1 stop bit, Enable FIFO */
    UART0_LCR_H = (1 << 4) | (1 << 5) | (1 << 6);

    /* Enable UART, TX, RX */
    UART0_CR = (1 << 0) | (1 << 8) | (1 << 9);
}

void uart_putc(char c)
{
    /* Wait until Transmit FIFO is not full */
    while (UART0_FR & FR_TXFF);
    UART0_DR = c;
}

void uart_puts(const char *s)
{
    while (*s) {
        uart_putc(*s++);
    }
}

char uart_getc()
{
    /* Wait until Receive FIFO is not empty */
    while (UART0_FR & FR_RXFE);
    return (char)UART0_DR;
}

void main()
{
    uart_init();
    uart_puts("Hello from C-based Bare Metal Driver!\n");
    uart_puts("Type something: ");
    
    while (1) {
        char c = uart_getc();
        uart_putc(c); /* Echo back */
    }
}
