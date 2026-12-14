#include "mps2_an385.h"
#include "uart.h"

/* CMSDK APB UART: enable transmitter, set a baud divider.
 * QEMU ignores the divider, real hardware needs it.                    */
void uart_init(void)
{
    UART0->BAUDDIV = 16u;   /* 25 MHz / (16 * 16) ~ 97.6 kbaud */
    UART0->CTRL = 0x1u;     /* TX enable */
}

void uart_putc(char c)
{
    while (UART0->STATE & 0x1u) {
        /* wait while TX buffer is full */
    }
    UART0->DATA = (uint32_t)(unsigned char)c;
}

void uart_puts(const char *s)
{
    while (*s) {
        uart_putc(*s++);
    }
}

void uart_puthex(uint32_t value)
{
    static const char digits[] = "0123456789ABCDEF";
    uart_puts("0x");
    for (int i = 28; i >= 0; i -= 4) {
        uart_putc(digits[(value >> i) & 0xF]);
    }
}

void uart_putdec(uint32_t value)
{
    char buf[11];
    int i = 0;

    if (value == 0) {
        uart_putc('0');
        return;
    }
    while (value > 0) {
        buf[i++] = (char)('0' + (value % 10));
        value /= 10;
    }
    while (i > 0) {
        uart_putc(buf[--i]);
    }
}
