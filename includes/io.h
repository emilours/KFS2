#ifndef IO_H
#define IO_H

#include <stdint.h>

/* x86 input/output port access (in / out instructions).
 * "static inline": each file including io.h gets its own copy, so no
 * symbol is shared at link time. */

static inline uint8_t io_inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void io_outb(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

#endif
