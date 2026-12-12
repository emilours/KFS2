#ifndef GDT_H
#define GDT_H

#include <stdint.h>

/* Adresse imposée par le sujet. Mémoire basse libre : après la table des
 * vecteurs d'interruption (0x000-0x3FF) et les données du BIOS (0x400-0x4FF). */
#define GDT_ADDRESS 0x00000800

/* Entrée 0 nulle (obligatoire) + les 6 segments demandés par le sujet. */
#define GDT_ENTRIES 7

/* Sélecteur = index de la ligne x 8, + RPL (bits 1-0) = anneau demandé. */
#define GDT_KERNEL_CODE 0x08   /* ligne 1, RPL 0 */
#define GDT_KERNEL_DATA 0x10   /* ligne 2, RPL 0 */
#define GDT_KERNEL_STACK 0x18  /* ligne 3, RPL 0 */
#define GDT_USER_CODE  (0x20 | 3)  /* ligne 4, RPL 3 */
#define GDT_USER_DATA  (0x28 | 3)  /* ligne 5, RPL 3 */
#define GDT_USER_STACK (0x30 | 3)  /* ligne 6, RPL 3 */

/* Un descripteur : 8 octets, dans l'ordre imposé par Intel.
 * "packed" : aucun octet de remplissage entre les champs. */
struct gdt_entry {
    uint16_t limit_low;    /* octets 0-1 : limite bits 0-15 */
    uint16_t base_low;     /* octets 2-3 : base bits 0-15 */
    uint8_t  base_middle;  /* octet 4    : base bits 16-23 */
    uint8_t  access;       /* octet 5    : access byte */
    uint8_t  granularity;  /* octet 6    : flags (4 bits hauts) + limite bits 16-19 */
    uint8_t  base_high;    /* octet 7    : base bits 24-31 */
} __attribute__((packed));

/* Ce que lit l'instruction lgdt (registre GDTR) : 6 octets. */
struct gdt_ptr {
    uint16_t limit;        /* taille de la table - 1 */
    uint32_t base;         /* adresse de la table */
} __attribute__((packed));

void gdt_init(void);

/* gdt_flush.asm : lgdt + rechargement des registres de segment */
void gdt_flush(const struct gdt_ptr *gdtr);

#endif
