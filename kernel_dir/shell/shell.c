#include "../../includes/kfs1.h"
#include "../../includes/io.h"

/*
 * Mini-shell.
 *
 * The keyboard driver (polling) calls keyboard_press_key(c) for each
 * recognized key. Its default version (which only prints the key) is
 * "weak": the one defined here replaces it at link time.
 *
 * How it works:
 *  - each printable character is displayed and added to "line";
 *  - '\b' erases the last character (never the prompt);
 *  - '\n' ends the line: the command is looked up in "commands", its
 *    function is called, then the prompt is displayed again.
 */

#define SHELL_PROMPT   "kfs> "
#define SHELL_LINE_MAX 64

static char line[SHELL_LINE_MAX + 1];
static int  line_len = 0;

/* ---------- commands ---------- */

static void cmd_help(void);

static void cmd_stack(void)
{
    print_kernel_stack();
}

static void cmd_gdt(void)
{
    print_gdt();
}

/* Reboot through the 8042 keyboard controller: command 0xFE sent to port
 * 0x64 briefly pulses the CPU RESET line. We first wait until its input
 * buffer is empty (bit 1 of port 0x64 at 0). */
static void cmd_reboot(void)
{
    ft_printf("Rebooting...\n");
    while (io_inb(0x64) & 0x02)
        ;
    io_outb(0x64, 0xFE);

    /* If the reset did not happen, stop cleanly. */
    ft_printf("Reboot failed, halting.\n");
    for (;;)
        __asm__ volatile ("cli; hlt");
}

/* cli: no more interrupts; hlt: the CPU sleeps until the next interrupt.
 * Since they are masked, it does not wake up.
 * The loop covers the case of an NMI (non-maskable interrupt). */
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
        /* name padded to 8 columns (ft_printf does not support "%-8s") */
        ft_printf("  %s", commands[i].name);
        for (int pad = (int)ft_strlen(commands[i].name); pad < 8; pad++)
            ft_printf(" ");
        ft_printf("%s\n", commands[i].help);
    }
}

/* ---------- line input ---------- */

/* Removes leading and trailing spaces (modifies the line in place). */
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
    /* other keys (Escape, tab...): ignored */
}
