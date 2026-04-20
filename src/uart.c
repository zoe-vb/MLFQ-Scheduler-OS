/* bare minimum clock and UART init for RP2040 */

#define RESETS_BASE         0x4000C000
#define RESETS_RESET        (*(volatile unsigned int *)(RESETS_BASE + 0x00))
#define RESETS_RESET_DONE   (*(volatile unsigned int *)(RESETS_BASE + 0x08))
#define RESETS_UART0_BIT    (1u << 22)
#define RESETS_IO_BANK0_BIT (1u << 5)
#define RESETS_PADS_BANK0_BIT (1u << 8)

#define XOSC_BASE           0x40024000
#define XOSC_CTRL           (*(volatile unsigned int *)(XOSC_BASE + 0x00))
#define XOSC_STATUS         (*(volatile unsigned int *)(XOSC_BASE + 0x04))
#define XOSC_STARTUP        (*(volatile unsigned int *)(XOSC_BASE + 0x0C))

#define CLOCKS_BASE         0x40008000
#define CLK_PERI_CTRL       (*(volatile unsigned int *)(CLOCKS_BASE + 0x48))

#define UART0_BASE          0x40034000
#define UART0_DR            (*(volatile unsigned int *)(UART0_BASE + 0x000))
#define UART0_FR            (*(volatile unsigned int *)(UART0_BASE + 0x018))
#define UART0_IBRD          (*(volatile unsigned int *)(UART0_BASE + 0x024))
#define UART0_FBRD          (*(volatile unsigned int *)(UART0_BASE + 0x028))
#define UART0_LCR_H         (*(volatile unsigned int *)(UART0_BASE + 0x02C))
#define UART0_CR            (*(volatile unsigned int *)(UART0_BASE + 0x030))

#define IO_BANK0_BASE       0x40014000
#define GPIO_CTRL(pin)      (*(volatile unsigned int *)(IO_BANK0_BASE + 0x004 + ((pin) * 8)))

#define PADS_BANK0_BASE     0x4001C000
#define PAD_CTRL(pin)       (*(volatile unsigned int *)(PADS_BANK0_BASE + 0x004 + ((pin) * 4)))
#define PAD_IE              (1u << 6)
#define PAD_OD              (1u << 7)

#ifndef UART0_TX_PIN
#define UART0_TX_PIN        16u
#endif

#ifndef UART0_RX_PIN
#define UART0_RX_PIN        17u
#endif

#ifndef UART0_BAUD
#define UART0_BAUD          115200u
#endif

#ifndef UART0_CLOCK_HZ
#define UART0_CLOCK_HZ      12000000u
#endif

#define GPIO_FUNC_UART      2u

#define UART_FR_TXFF        (1 << 5)    /* TX FIFO full */
#define UART_INIT_TIMEOUT   1000000u
#define UART_TX_TIMEOUT     1000000u

void uart_init(void)
{
    unsigned int pad;
    unsigned int div_x64;
    unsigned int timeout;
    const unsigned int required_resets = RESETS_UART0_BIT | RESETS_IO_BANK0_BIT | RESETS_PADS_BANK0_BIT;

    /* enable 12MHz XOSC */
    XOSC_STARTUP = 47;
    XOSC_CTRL = 0xFABAA0;
    while (!(XOSC_STATUS & (1u << 31))) {}

    /* switch clk_peri to XOSC */
    CLK_PERI_CTRL = (1u << 11) | (4u << 5); /* ENABLE | AUXSRC=XOSC_CLKSRC */

    /* unreset UART0, IO bank and pad control block */
    RESETS_RESET &= ~required_resets;
    timeout = UART_INIT_TIMEOUT;
    while (((RESETS_RESET_DONE & required_resets) != required_resets) && timeout)
        timeout--;

    if (timeout == 0)
        return;

    /* ensure pads are active (input enabled, output not disabled) */
    pad = PAD_CTRL(UART0_TX_PIN);
    pad |= PAD_IE;
    pad &= ~PAD_OD;
    PAD_CTRL(UART0_TX_PIN) = pad;

    pad = PAD_CTRL(UART0_RX_PIN);
    pad |= PAD_IE;
    pad &= ~PAD_OD;
    PAD_CTRL(UART0_RX_PIN) = pad;

    /* set selected pins to UART function */
    GPIO_CTRL(UART0_TX_PIN) = GPIO_FUNC_UART;
    GPIO_CTRL(UART0_RX_PIN) = GPIO_FUNC_UART;

    /* disable UART while configuring divisors */
    UART0_CR = 0;

    /* baud divisor in fixed point x64: div = UARTCLK / (16 * baud) */
    div_x64 = ((UART0_CLOCK_HZ * 4u) + (UART0_BAUD / 2u)) / UART0_BAUD;
    if (div_x64 < 64u)
        div_x64 = 64u;

    UART0_IBRD  = div_x64 / 64u;
    UART0_FBRD  = div_x64 & 0x3fu;
    UART0_LCR_H = 0x70;    /* 8 bits, FIFO enable */
    UART0_CR    = 0x301;   /* RX+TX enable, UART enable */
}

void uart_putc(char c)
{
    unsigned int timeout = UART_TX_TIMEOUT;

    while ((UART0_FR & UART_FR_TXFF) && timeout)
        timeout--;

    if (timeout == 0)
        return;

    UART0_DR = c;
}

void uart_puts(const char *s)
{
    while (*s) uart_putc(*s++);
}