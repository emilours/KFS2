#include "../../includes/kfs1.h"

// show a character on screen
int ft_putchar(int c) {
    screen_putc((char)c);
    return c;
}

// show a string on screen
int ft_puts(const char *s) {
    screen_puts(s);
    return 1;
}

// Affiche un nombre déjà converti en chaîne, complété à gauche jusqu'à
// "width" caractères avec "pad" (' ' ou '0').
// Ex. : "2a", width 8, pad '0' -> "0000002a".
// Avec des zéros, le signe '-' passe devant : "-42", 5, '0' -> "-0042".
static int put_padded(const char *s, int width, char pad) {
    int len = (int)ft_strlen(s);
    int count = 0;

    if (pad == '0' && *s == '-') {
        ft_putchar('-');
        s++;
        count++;
    }
    while (len < width) {
        ft_putchar(pad);
        len++;
        count++;
    }
    ft_puts(s);
    return count + (int)ft_strlen(s);
}

int ft_printf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    
    int i = 0;
    int count = 0;
    char buffer[32];  // Buffer for numeric conversions
    
    while (format[i] != '\0') {
        if (format[i] == '%' && format[i + 1] != '\0') {
            i++;

            // Options facultatives entre '%' et la lettre : "%08x"
            //  - '0'      : remplir avec des zéros au lieu d'espaces
            //  - chiffres : largeur minimale du champ
            char pad = ' ';
            int width = 0;
            if (format[i] == '0') {
                pad = '0';
                i++;
            }
            while (format[i] >= '0' && format[i] <= '9') {
                width = width * 10 + (format[i] - '0');
                i++;
            }
            if (format[i] == '\0')
                break;

            switch (format[i]) {
                case 'd': // Decimal signed
                case 'i':
                {
                    int value = va_arg(args, int);
                    ft_itoa(value, buffer, 10);
                    count += put_padded(buffer, width, pad);
                    break;
                }
                
                case 'u':  // Decimal unsigned
                {
                    unsigned int value = va_arg(args, unsigned int);
                    ft_uitoa(value, buffer, 10);
                    count += put_padded(buffer, width, pad);
                    break;
                }
                
                case 'x':  // Hexadecimal
                case 'X':
                {
                    unsigned int value = va_arg(args, unsigned int);
                    ft_uitoa(value, buffer, 16);
                    count += put_padded(buffer, width, pad);
                    break;
                }
                
                case 's':  // String
                {
                    char *str = va_arg(args, char*);
                    if (str == NULL)
                        str = "(null)";
                    ft_puts(str);
                    count += ft_strlen(str);
                    break;
                }
                
                case 'c':  // Character
                {
                    char c = (char)va_arg(args, int);
                    ft_putchar(c);
                    count++;
                    break;
                }
                
                case 'p':  // Pointer
                {
                    void *ptr = va_arg(args, void*);
                    ft_puts("0x");
                    ft_uitoa((unsigned int)ptr, buffer, 16);
                    ft_puts(buffer);
                    count += ft_strlen(buffer) + 2;
                    break;
                }
                
                case '%':  // Literal %
                {
                    ft_putchar('%');
                    count++;
                    break;
                }
                
                default:  // Unknown format
                {
                    ft_putchar('%');
                    ft_putchar(format[i]);
                    count += 2;
                    break;
                }
            }
            
        } else {
            // Normal character
            ft_putchar(format[i]);
            count++;
        }
        i++;
    }
    
    va_end(args);
    return count;
}