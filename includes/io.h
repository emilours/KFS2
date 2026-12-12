#ifndef IO_H
#define IO_H

#include <stdint.h>

/* Accès aux ports d'entrée/sortie du x86 (instructions in / out).
 * "static inline" : chaque fichier qui inclut io.h a sa copie, pas de
 * symbole partagé à l'édition de liens. */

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
