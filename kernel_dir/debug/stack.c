#include "../../includes/kfs1.h"

/*
 * Affichage de la pile noyau.
 *
 * La pile est réservée dans boot.asm (section .bss, 8 Ko) :
 *   stack_bottom = adresse la plus basse, stack_top = adresse la plus haute.
 * Sur x86 la pile descend : "push" retire 4 à ESP puis écrit. Les données
 * en cours d'utilisation sont donc entre ESP et stack_top.
 *
 * Chaîne des EBP : compilé avec -fno-omit-frame-pointer, chaque fonction
 * commence par "push ebp ; mov ebp, esp". Pour la fonction en cours :
 *   [ebp]     = l'EBP de la fonction appelante (le maillon suivant)
 *   [ebp + 4] = l'adresse de retour (où l'appelante reprendra)
 * En suivant [ebp] de proche en proche, on remonte les appels jusqu'à
 * EBP = 0, valeur mise par boot.asm avant "call main".
 */

/* Symboles définis dans boot.asm : seule leur adresse compte. */
extern uint32_t stack_bottom[];
extern uint32_t stack_top[];

/* Lecture directe des registres : impossible en C pur. */
static inline uint32_t read_esp(void)
{
    uint32_t value;
    __asm__ volatile ("mov %%esp, %0" : "=r"(value));
    return value;
}

static inline uint32_t read_ebp(void)
{
    uint32_t value;
    __asm__ volatile ("mov %%ebp, %0" : "=r"(value));
    return value;
}

/* Nombre de mots de 32 bits affichés par ligne (4 x 9 + 10 = 46 colonnes). */
#define WORDS_PER_LINE 4

static void dump_stack(uint32_t esp, uint32_t top)
{
    uint32_t *word = (uint32_t *)esp;
    int col = 0;

    while ((uint32_t)word < top) {
        if (col == 0)
            ft_printf("%08x:", (uint32_t)word);
        ft_printf(" %08x", *word);
        word++;
        col++;
        if (col == WORDS_PER_LINE) {
            ft_printf("\n");
            col = 0;
        }
    }
    if (col != 0)
        ft_printf("\n");
}

static void print_ebp_chain(uint32_t ebp, uint32_t esp, uint32_t top)
{
    int depth = 0;

    ft_printf("EBP chain (most recent call first):\n");
    while (ebp != 0) {
        /* Garde-fous : un EBP hors de la pile ou mal aligné veut dire que
         * la chaîne est cassée (fonction sans frame pointer, corruption). */
        if (ebp < esp || ebp + 8 > top || (ebp & 3) != 0) {
            ft_printf("  #%d ebp %08x : outside the stack, stop\n", depth, ebp);
            return;
        }
        uint32_t *frame = (uint32_t *)ebp;
        ft_printf("  #%d ebp %08x  return %08x\n", depth, ebp, frame[1]);

        /* Le maillon suivant doit être plus haut dans la pile, sinon on
         * tournerait en rond. */
        if (frame[0] != 0 && frame[0] <= ebp) {
            ft_printf("  next ebp %08x is not above, stop\n", frame[0]);
            return;
        }
        ebp = frame[0];
        depth++;
    }
    ft_printf("  end of chain (ebp = 0)\n");
}

/* noinline : la fonction doit garder son propre cadre de pile, sinon -O2
 * pourrait l'intégrer dans l'appelante et le premier maillon changerait. */
__attribute__((noinline)) void print_kernel_stack(void)
{
    uint32_t esp = read_esp();
    uint32_t ebp = read_ebp();
    uint32_t bottom = (uint32_t)stack_bottom;
    uint32_t top = (uint32_t)stack_top;

    ft_printf("Kernel stack: bottom %08x  top %08x\n", bottom, top);
    if (esp < bottom || esp > top) {
        ft_printf("esp %08x is outside the kernel stack\n", esp);
        return;
    }
    ft_printf("esp %08x  ebp %08x  used %u / %u bytes\n",
              esp, ebp, top - esp, top - bottom);
    dump_stack(esp, top);
    print_ebp_chain(ebp, esp, top);
}
