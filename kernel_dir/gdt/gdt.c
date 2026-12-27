#include "../../includes/kfs1.h"
#include "../../includes/gdt.h"

/*
 * Creates and fills the GDT at address 0x800.
 *
 * "Flat" model: every segment has base = 0 and limit = 4 GB.
 * Segmentation therefore does not split memory; it only separates
 * kernel (ring 0) and user (ring 3) privileges.
 *
 * Access byte, from bit 7 to bit 0: P | DPL (2 bits) | S | E | DC | RW | A
 *   P   = 1 : segment is present
 *   DPL = 00 kernel, 11 user
 *   S   = 1 : code or data segment (not a system segment)
 *   E   = 1 code, 0 data
 *   DC  = 0 : non-conforming code / data growing upwards
 *   RW  = 1 : readable code / writable data
 *   A   = 0 : set to 1 by the CPU when it uses the segment
 */
#define ACCESS_KERNEL_CODE 0x9A  /* 1 00 1 1 0 1 0 */
#define ACCESS_KERNEL_DATA 0x92  /* 1 00 1 0 0 1 0 */
#define ACCESS_USER_CODE   0xFA  /* 1 11 1 1 0 1 0 */
#define ACCESS_USER_DATA   0xF2  /* 1 11 1 0 0 1 0 */

/* Flags (high 4 bits of byte 6): G | D/B | L | reserved
 *   G   = 1 : limit counted in 4 KB blocks (0xFFFFF x 4 KB = 4 GB)
 *   D/B = 1 : 32-bit segment
 *   L   = 0 : no 64-bit mode (i386)  =>  1100 = 0xC */
#define FLAGS_32BIT_4K 0xC

#define FLAT_BASE  0x00000000
#define FLAT_LIMIT 0xFFFFF       /* 20 bits maximum */

/* The table is built in a regular C array, then copied to the required
 * address 0x800. Writing directly through a pointer to 0x800 triggers a
 * GCC warning (>= 12), which assumes that no valid object exists in the
 * first 4 KB of memory. */
static struct gdt_entry gdt[GDT_ENTRIES];

/* Splits base and limit into the pieces required by the format. */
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

    /* 0: null descriptor, required by the CPU */
    gdt_set_entry(0, 0, 0, 0, 0);
    /* 1-3: kernel (ring 0) */
    gdt_set_entry(1, FLAT_BASE, FLAT_LIMIT, ACCESS_KERNEL_CODE, FLAGS_32BIT_4K);
    gdt_set_entry(2, FLAT_BASE, FLAT_LIMIT, ACCESS_KERNEL_DATA, FLAGS_32BIT_4K);
    gdt_set_entry(3, FLAT_BASE, FLAT_LIMIT, ACCESS_KERNEL_DATA, FLAGS_32BIT_4K);
    /* 4-6: user (ring 3) */
    gdt_set_entry(4, FLAT_BASE, FLAT_LIMIT, ACCESS_USER_CODE, FLAGS_32BIT_4K);
    gdt_set_entry(5, FLAT_BASE, FLAT_LIMIT, ACCESS_USER_DATA, FLAGS_32BIT_4K);
    gdt_set_entry(6, FLAT_BASE, FLAT_LIMIT, ACCESS_USER_DATA, FLAGS_32BIT_4K);

    /* Copy the table to its final address */
    ft_memcpy((void *)GDT_ADDRESS, gdt, sizeof(gdt));

    /* GDTR: limit = size - 1 = 7 x 8 - 1 = 55 = 0x37 */
    gdtr.limit = sizeof(gdt) - 1;
    gdtr.base  = GDT_ADDRESS;

    gdt_flush(&gdtr);
}
