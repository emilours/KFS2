#ifndef GDT_H
#define GDT_H

#include <stdint.h>

/* Address required by the subject. Free low memory: after the interrupt
 * vector table (0x000-0x3FF) and the BIOS data area (0x400-0x4FF). */
#define GDT_ADDRESS 0x00000800

/* Null entry 0 (mandatory) + the 6 segments required by the subject. */
#define GDT_ENTRIES 7

/* Selector = entry index x 8, + RPL (bits 1-0) = requested ring. */
#define GDT_KERNEL_CODE 0x08   /* entry 1, RPL 0 */
#define GDT_KERNEL_DATA 0x10   /* entry 2, RPL 0 */
#define GDT_KERNEL_STACK 0x18  /* entry 3, RPL 0 */
#define GDT_USER_CODE  (0x20 | 3)  /* entry 4, RPL 3 */
#define GDT_USER_DATA  (0x28 | 3)  /* entry 5, RPL 3 */
#define GDT_USER_STACK (0x30 | 3)  /* entry 6, RPL 3 */

/* One descriptor: 8 bytes, in the order defined by Intel.
 * "packed": no padding bytes between the fields. */
struct gdt_entry {
    uint16_t limit_low;    /* bytes 0-1: limit bits 0-15 */
    uint16_t base_low;     /* bytes 2-3: base bits 0-15 */
    uint8_t  base_middle;  /* byte 4   : base bits 16-23 */
    uint8_t  access;       /* byte 5   : access byte */
    uint8_t  granularity;  /* byte 6   : flags (high 4 bits) + limit bits 16-19 */
    uint8_t  base_high;    /* byte 7   : base bits 24-31 */
} __attribute__((packed));

/* What the lgdt instruction reads (GDTR register): 6 bytes. */
struct gdt_ptr {
    uint16_t limit;        /* size of the table - 1 */
    uint32_t base;         /* address of the table */
} __attribute__((packed));

void gdt_init(void);

/* gdt_flush.asm: lgdt + reload of the segment registers */
void gdt_flush(const struct gdt_ptr *gdtr);

#endif
