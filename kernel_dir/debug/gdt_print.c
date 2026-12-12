#include "../../includes/kfs1.h"

/*
 * Affiche la GDT actuellement active, sans la modifier.
 *
 * "sgdt" (Store GDT, l'inverse de lgdt) copie le registre GDTR en mémoire :
 *   2 octets de limite (taille de la table - 1) puis 4 octets de base.
 * On lit ensuite chaque descripteur de 8 octets et on remet ensemble les
 * morceaux de base et de limite.
 */

struct gdtr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));   /* pas d'octets de remplissage entre les champs */

#define GDT_PRINT_MAX 16     /* garde-fou si la limite est énorme */

static void print_entry(int index, const uint8_t *d)
{
    uint32_t base  = d[2] | (d[3] << 8) | (d[4] << 16) | ((uint32_t)d[7] << 24);
    uint32_t limit = d[0] | (d[1] << 8) | ((d[6] & 0x0F) << 16);
    uint8_t access = d[5];
    uint8_t flags  = d[6] >> 4;

    /* Octets dans l'ordre de la mémoire (comme on les a calculés) */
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

/* Valeur actuelle d'un registre de segment (le sélecteur chargé). */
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
