#include <stdint.h>

#define RESETS_BASE             0x4000C000u
#define RESETS_RESET            (*(volatile uint32_t *)(RESETS_BASE + 0x00u))
#define RESETS_RESET_DONE       (*(volatile uint32_t *)(RESETS_BASE + 0x08u))
#define RESETS_IO_BANK0_BIT     (1u << 5)
#define RESETS_PADS_BANK0_BIT   (1u << 8)

#define IO_BANK0_BASE           0x40014000u
#define GPIO25_CTRL             (*(volatile uint32_t *)(IO_BANK0_BASE + 0x0CCu))
#define GPIO_FUNC_SIO           5u

#define PADS_BANK0_BASE         0x4001C000u
#define PAD25_CTRL              (*(volatile uint32_t *)(PADS_BANK0_BASE + 0x068u))
#define PAD_IE                  (1u << 6)
#define PAD_OD                  (1u << 7)

#define SIO_BASE                0xD0000000u
#define SIO_GPIO_OUT_SET        (*(volatile uint32_t *)(SIO_BASE + 0x014u))
#define SIO_GPIO_OUT_CLR        (*(volatile uint32_t *)(SIO_BASE + 0x018u))
#define SIO_GPIO_OE_SET         (*(volatile uint32_t *)(SIO_BASE + 0x024u))
#define LED_MASK                (1u << 25)

#define BOOT_MARK_ON_CYCLES     200000u
#define BOOT_MARK_OFF_CYCLES    200000u
#define BOOT_MARK_GAP_CYCLES    500000u

static void boot_delay(unsigned int cycles)
{
    while (cycles--)
        __asm volatile ("nop");
}

void boot_stage_marker(unsigned int stage)
{
    uint32_t pad;
    unsigned int i;
    const uint32_t required = RESETS_IO_BANK0_BIT | RESETS_PADS_BANK0_BIT;

    RESETS_RESET &= ~required;
    while ((RESETS_RESET_DONE & required) != required);

    GPIO25_CTRL = GPIO_FUNC_SIO;

    pad = PAD25_CTRL;
    pad |= PAD_IE;
    pad &= ~PAD_OD;
    PAD25_CTRL = pad;

    SIO_GPIO_OE_SET = LED_MASK;
    SIO_GPIO_OUT_CLR = LED_MASK;

    if (stage == 0)
        stage = 1;

    for (i = 0; i < stage; i++)
    {
        SIO_GPIO_OUT_SET = LED_MASK;
        boot_delay(BOOT_MARK_ON_CYCLES);
        SIO_GPIO_OUT_CLR = LED_MASK;
        boot_delay(BOOT_MARK_OFF_CYCLES);
    }

    boot_delay(BOOT_MARK_GAP_CYCLES);
}
