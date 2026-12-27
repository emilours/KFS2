#include "../../includes/kfs1.h"

/*
 * Kernel stack display.
 *
 * The stack is reserved in boot.asm (.bss section, 8 KB):
 *   stack_bottom = lowest address, stack_top = highest address.
 * On x86 the stack grows down: "push" subtracts 4 from ESP, then writes.
 * The data currently in use is therefore between ESP and stack_top.
 *
 * EBP chain: compiled with -fno-omit-frame-pointer, each function starts
 * with "push ebp ; mov ebp, esp". For the current function:
 *   [ebp]     = EBP of the calling function (the next link)
 *   [ebp + 4] = the return address (where the caller will resume)
 * Following [ebp] step by step walks back through the calls until
 * EBP = 0, the value set by boot.asm before "call main".
 */

/* Symbols defined in boot.asm: only their address matters. */
extern uint32_t stack_bottom[];
extern uint32_t stack_top[];

/* Direct register read: impossible in pure C. */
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

/* Number of 32-bit words printed per line (4 x 9 + 10 = 46 columns). */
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
        /* Safety checks: an EBP outside the stack or misaligned means the
         * chain is broken (function without frame pointer, corruption). */
        if (ebp < esp || ebp + 8 > top || (ebp & 3) != 0) {
            ft_printf("  #%d ebp %08x : outside the stack, stop\n", depth, ebp);
            return;
        }
        uint32_t *frame = (uint32_t *)ebp;
        ft_printf("  #%d ebp %08x  return %08x\n", depth, ebp, frame[1]);

        /* The next link must be higher in the stack, otherwise we would
         * loop forever. */
        if (frame[0] != 0 && frame[0] <= ebp) {
            ft_printf("  next ebp %08x is not above, stop\n", frame[0]);
            return;
        }
        ebp = frame[0];
        depth++;
    }
    ft_printf("  end of chain (ebp = 0)\n");
}

/* noinline: the function must keep its own stack frame, otherwise -O2
 * could merge it into its caller and the first link would change. */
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
