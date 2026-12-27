#include "../../includes/kfs1.h"

/*
 * Prints the currently active GDT, without modifying it.
 *
 * "sgdt" (Store GDT, the opposite of lgdt) copies the GDTR register to memory:
 *   2 bytes of limit (size of the table - 1), then 4 bytes of base.
 * Each 8-byte descriptor is then read, and the pieces of base and limit
 * are put back together.
 */

struct gdtr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));   /* no padding bytes between the fields */

#define GDT_PRINT_MAX 16     /* safety limit if the GDT limit is huge */

static void print_entry(int index, const uint8_t *d)
{
    uint32_t base  = d[2] | (d[3] << 8) | (d[4] << 16) | ((uint32_t)d[7] << 24);
    uint32_t limit = d[0] | (d[1] << 8) | ((d[6] & 0x0F) << 16);
    uint8_t access = d[5];
    uint8_t flags  = d[6] >> 4;

    /* Bytes in memory order (as we computed them) */
    ft_printf("%02d %02x  %02x %02x %02x %02x %02x %02x %02x %02x",
              index, index * 8,
              d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7]);

    if (!(access & 0x80)) {                  /* bit P = 0 */
        ft_printf("  (not present)\n");
        return;
    }
    ft_printf("  %08x %05x  %02x  %x  %s ring%d\n",
              base, limit, access, flags,
              (access & 0x08) ? "code" : "data",   /* bit E */
              (access >> 5) & 3);                  /* bits DPL */
}

/* Current value of a segment register (the loaded selector). */
#define READ_SEG(reg, out) __asm__ volatile ("mov %%" reg ", %0" : "=r"(out))

void print_gdt(void)
{
    struct gdtr gdtr;
    uint16_t cs, ds, ss;

    __asm__ volatile ("sgdt %0" : "=m"(gdtr));
    READ_SEG("cs", cs);
    READ_SEG("ds", ds);
    READ_SEG("ss", ss);

    int count = (gdtr.limit + 1) / 8;
    ft_printf("GDTR: base %08x  limit %04x  (%d entries)  CS=%02x DS=%02x SS=%02x\n",
              gdtr.base, gdtr.limit, count, cs, ds, ss);
    if (count > GDT_PRINT_MAX) {
        ft_printf("showing the first %d only\n", GDT_PRINT_MAX);
        count = GDT_PRINT_MAX;
    }
    ft_printf("#  sel bytes in memory" "          base     limit  acc fl type\n");
    for (int i = 0; i < count; i++)
        print_entry(i, (const uint8_t *)(gdtr.base + i * 8));
}
