#include "../includes/kfs1.h"

void init_screens(void) {
    /* SCREEN 0 - Main / Information */
    screen_switch(0);
    screen_set_color(0x0F); /* Bright white */
    ft_printf("=== KFS-2 Kernel - Main Screen ===\n\n");
    printk_info("Kernel initialized successfully.\n");
    printk_warn("This is a warning message.\n");
    printk_err("This is an error message.\n");
    ft_printf("\nTest: %d\n", 42);
    ft_printf("String test: %s\n", "Hello from screen 1");
    
    /* SCREEN 1 - System logs */
    screen_switch(1);
    screen_set_color(0x0A); /* Light green */
    ft_printf("=== System Logs ===\n\n");
    ft_printf("[INFO] GDT loaded at 0x%08x (%d entries)\n", GDT_ADDRESS, GDT_ENTRIES);
    ft_printf("[INFO] Keyboard driver initialized\n");
    ft_printf("[INFO] Screen manager initialized\n");
    ft_printf("[INFO] 4 virtual screens available\n");
    
    /* SCREEN 2 - Monitor / Stats */
    screen_switch(2);
    screen_set_color(0x0E); /* Yellow */
    ft_printf("=== System Monitor ===\n\n");
    ft_printf("CPU: Unknown\n");
    ft_printf("Memory: VGA Text Mode\n");
    ft_printf("Resolution: 80x25\n");
    ft_printf("Screens: %d\n", NUM_SCREENS);
    
    /* SCREEN 3 - Debug / Free console */
    screen_switch(3);
    screen_set_color(0x0C); /* Light red */
    ft_printf("=== Debug Console ===\n\n");
    ft_printf("Free console for testing\n");
    ft_printf("Type here...\n\n");
    print_kernel_stack();
    
    /* Back to screen 0 by default */
    screen_switch(0);
}

void main(void) {
    /* First: our GDT at 0x800 replaces GRUB's temporary one */
    gdt_init();

    /* Initialization */
    screen_clear();
    keyboard_init();
    
    /* Prepare all the screens */
    init_screens();

    /* From now on, the shell receives the keyboard keys */
    shell_init();
    
    /* Main loop */
    while (1) {
        keyboard_poll_once();
    }
}