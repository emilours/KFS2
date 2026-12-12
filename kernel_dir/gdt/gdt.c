#include "../../includes/kfs1.h"
#include "../../includes/gdt.h"

/*
 * Création et remplissage de la GDT à l'adresse 0x800.
 *
 * Modèle "flat" : tous les segments ont base = 0 et limite = 4 Go.
 * La segmentation ne découpe donc pas la mémoire ; elle sert à séparer
 * les droits noyau (anneau 0) / utilisateur (anneau 3).
 *
 * Access byte, du bit 7 au bit 0 : P | DPL (2 bits) | S | E | DC | RW | A
 *   P   = 1 : segment présent
 *   DPL = 00 noyau, 11 utilisateur
 *   S   = 1 : segment de code ou de données (pas un segment système)
 *   E   = 1 code, 0 données
 *   DC  = 0 : code non "conforming" / données qui croissent vers le haut
 *   RW  = 1 : code lisible / données inscriptibles
 *   A   = 0 : mis à 1 par le processeur quand il utilise le segment
 */
#define ACCESS_KERNEL_CODE 0x9A  /* 1 00 1 1 0 1 0 */
#define ACCESS_KERNEL_DATA 0x92  /* 1 00 1 0 0 1 0 */
#define ACCESS_USER_CODE   0xFA  /* 1 11 1 1 0 1 0 */
#define ACCESS_USER_DATA   0xF2  /* 1 11 1 0 0 1 0 */

/* Flags (4 bits hauts de l'octet 6) : G | D/B | L | réservé
 *   G   = 1 : limite comptée en blocs de 4 Ko (0xFFFFF x 4 Ko = 4 Go)
 *   D/B = 1 : segment 32 bits
 *   L   = 0 : pas de 64 bits (i386)  =>  1100 = 0xC */
#define FLAGS_32BIT_4K 0xC

#define FLAT_BASE  0x00000000
#define FLAT_LIMIT 0xFFFFF       /* 20 bits maximum */

/* On prépare la table dans un tableau C ordinaire, puis on la copie à
 * l'adresse imposée 0x800. Écrire directement via un pointeur sur 0x800
 * déclenche un avertissement de GCC (>= 12), qui suppose qu'aucun objet
 * valide n'existe dans les 4 premiers Ko de la mémoire. */
static struct gdt_entry gdt[GDT_ENTRIES];

/* Découpe base et limite dans les morceaux imposés par le format. */
static void gdt_set_entry(int index, uint32_t base, uint32_t limit,
                          uint8_t access, uint8_t flags)
{
    gdt[index].limit_low   = limit & 0xFFFF;
    gdt[index].base_low    = base & 0xFFFF;
    gdt[index].base_middle = (base >> 16) & 0xFF;
    gdt[index].access      = access;
    gdt[index].granularity = (uint8_t)((flags << 4) | ((limit >> 16) & 0x0F));
    gdt[index].base_high   = (base >> 24) & 0xFF;
}

void gdt_init(void)
{
    struct gdt_ptr gdtr;

    /* 0 : descripteur nul, exigé par le processeur */
    gdt_set_entry(0, 0, 0, 0, 0);
    /* 1-3 : noyau (anneau 0) */
    gdt_set_entry(1, FLAT_BASE, FLAT_LIMIT, ACCESS_KERNEL_CODE, FLAGS_32BIT_4K);
    gdt_set_entry(2, FLAT_BASE, FLAT_LIMIT, ACCESS_KERNEL_DATA, FLAGS_32BIT_4K);
    gdt_set_entry(3, FLAT_BASE, FLAT_LIMIT, ACCESS_KERNEL_DATA, FLAGS_32BIT_4K);
    /* 4-6 : utilisateur (anneau 3) */
    gdt_set_entry(4, FLAT_BASE, FLAT_LIMIT, ACCESS_USER_CODE, FLAGS_32BIT_4K);
    gdt_set_entry(5, FLAT_BASE, FLAT_LIMIT, ACCESS_USER_DATA, FLAGS_32BIT_4K);
    gdt_set_entry(6, FLAT_BASE, FLAT_LIMIT, ACCESS_USER_DATA, FLAGS_32BIT_4K);

    /* Copie de la table à son adresse définitive */
    ft_memcpy((void *)GDT_ADDRESS, gdt, sizeof(gdt));

    /* GDTR : limite = taille - 1 = 7 x 8 - 1 = 55 = 0x37 */
    gdtr.limit = sizeof(gdt) - 1;
    gdtr.base  = GDT_ADDRESS;

    gdt_flush(&gdtr);
}
