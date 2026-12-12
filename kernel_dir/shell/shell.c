#include "../../includes/kfs1.h"
#include "../../includes/io.h"

/*
 * Mini-shell.
 *
 * Le driver clavier (polling) appelle keyboard_press_key(c) pour chaque
 * touche reconnue. Sa version par défaut (qui affiche juste la touche) est
 * "weak" : celle définie ici la remplace à l'édition de liens.
 *
 * Fonctionnement :
 *  - chaque caractère imprimable est affiché et ajouté à "line" ;
 *  - '\b' efface le dernier caractère (jamais le prompt) ;
 *  - '\n' termine la ligne : on cherche la commande dans "commands" et on
 *    appelle sa fonction, puis on réaffiche le prompt.
 */

#define SHELL_PROMPT   "kfs> "
#define SHELL_LINE_MAX 64

static char line[SHELL_LINE_MAX + 1];
static int  line_len = 0;

/* ---------- commandes ---------- */

static void cmd_help(void);

static void cmd_stack(void)
{
    print_kernel_stack();
}

static void cmd_gdt(void)
{
    print_gdt();
}

/* Redémarrage par le contrôleur clavier 8042 : la commande 0xFE envoyée au
 * port 0x64 active brièvement la broche RESET du processeur. On attend
 * d'abord que son tampon d'entrée soit vide (bit 1 du port 0x64 à 0). */
static void cmd_reboot(void)
{
    ft_printf("Rebooting...\n");
    while (io_inb(0x64) & 0x02)
        ;
    io_outb(0x64, 0xFE);

    /* Si le reset n'a pas eu lieu, on s'arrête proprement. */
    ft_printf("Reboot failed, halting.\n");
    for (;;)
        __asm__ volatile ("cli; hlt");
}

/* cli : plus d'interruptions ; hlt : le processeur dort jusqu'à la
 * prochaine interruption. Comme elles sont masquées, il ne repart plus.
 * La boucle couvre le cas d'une NMI (interruption non masquable). */
static void cmd_halt(void)
{
    ft_printf("System halted.\n");
    for (;;)
        __asm__ volatile ("cli; hlt");
}

struct shell_command {
    const char *name;
    const char *help;
    void (*run)(void);
};

static const struct shell_command commands[] = {
    { "help",   "list the commands",                  cmd_help   },
    { "stack",  "print the kernel stack",             cmd_stack  },
    { "gdt",    "print the active GDT (read with sgdt)", cmd_gdt  },
    { "reboot", "restart the machine",                cmd_reboot },
    { "halt",   "stop the CPU",                       cmd_halt   },
};

#define NB_COMMANDS (sizeof(commands) / sizeof(commands[0]))

static void cmd_help(void)
{
    ft_printf("Commands:\n");
    for (unsigned int i = 0; i < NB_COMMANDS; i++) {
        /* nom aligné sur 8 colonnes (ft_printf ne gère pas "%-8s") */
        ft_printf("  %s", commands[i].name);
        for (int pad = (int)ft_strlen(commands[i].name); pad < 8; pad++)
            ft_printf(" ");
        ft_printf("%s\n", commands[i].help);
    }
}

/* ---------- lecture de la ligne ---------- */

/* Enlève les espaces au début et à la fin (modifie la ligne en place). */
static char *trim(char *s)
{
    int end;

    while (*s == ' ')
        s++;
    end = (int)ft_strlen(s);
    while (end > 0 && s[end - 1] == ' ')
        s[--end] = '\0';
    return s;
}

static void shell_execute(char *input)
{
    char *name = trim(input);

    if (*name == '\0')
        return;
    for (unsigned int i = 0; i < NB_COMMANDS; i++) {
        if (ft_strcmp(name, commands[i].name) == 0) {
            commands[i].run();
            return;
        }
    }
    printk_err("unknown command: ");
    ft_printf("%s (try 'help')\n", name);
}

static void shell_prompt(void)
{
    ft_printf(SHELL_PROMPT);
}

void shell_init(void)
{
    line_len = 0;
    ft_printf("\nMini-shell ready, type 'help'.\n");
    shell_prompt();
}

void keyboard_press_key(char key)
{
    if (key == '\n') {
        ft_printf("\n");
        line[line_len] = '\0';
        shell_execute(line);
        line_len = 0;
        shell_prompt();
    } else if (key == '\b') {
        if (line_len > 0) {
            line_len--;
            ft_printf("\b");
        }
    } else if (key >= ' ' && key <= '~') {
        if (line_len < SHELL_LINE_MAX) {
            line[line_len++] = key;
            ft_printf("%c", key);
        }
    }
    /* autres touches (Échap, tabulation...) : ignorées */
}
