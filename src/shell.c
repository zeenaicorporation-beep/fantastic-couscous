/* ============================================================================
 * Kerkil OS - Shell (shell.c)
 * ============================================================================
 * Interpretador de comandos básico
 * ============================================================================
 */

#include "kernel.h"
#include "vesa.h"
#include "keyboard.h"
#include "scheduler.h"

#define MAX_CMD_LEN 256
#define SHELL_X 50
#define SHELL_Y 200

static char input_buffer[MAX_CMD_LEN];
static u32 input_pos = 0;

static void print_prompt(void) {
    vesa_puts(SHELL_X, SHELL_Y + (input_pos > 0 ? 20 : 0), "kerkil> ", COLOR_YELLOW);
}

static void clear_line(void) {
    vesa_fillrect(SHELL_X + 80, SHELL_Y, 800, 20, COLOR_DARK_GRAY);
}

static void process_command(const char* cmd) {
    if (strcmp(cmd, "help") == 0) {
        vesa_puts(SHELL_X, SHELL_Y + 40, "Comandos: help, clear, ls, reboot", COLOR_WHITE);
    } else if (strcmp(cmd, "clear") == 0) {
        vesa_fillrect(0, 0, vesa_get_width(), vesa_get_height(), COLOR_DARK_GRAY);
        vesa_puts(50, 50, "Kerkil OS Shell", COLOR_WHITE);
        print_prompt();
    } else if (strcmp(cmd, "ls") == 0) {
        vesa_puts(SHELL_X, SHELL_Y + 40, "Files: (initramfs não implementado)", COLOR_WHITE);
    } else if (strcmp(cmd, "reboot") == 0) {
        vesa_puts(SHELL_X, SHELL_Y + 40, "Rebooting...", COLOR_RED);
        asm volatile("cli; hlt");
    } else if (cmd[0] != '\0') {
        vesa_puts(SHELL_X, SHELL_Y + 40, "Comando desconhecido: ", COLOR_RED);
        vesa_puts(SHELL_X + 200, SHELL_Y + 40, cmd, COLOR_RED);
    }
}

void shell_task(void* arg) {
    (void)arg;
    
    vesa_puts(50, 50, "Kerkil OS Shell", COLOR_WHITE);
    vesa_puts(50, 80, "Digite 'help' para lista de comandos", COLOR_GRAY);
    print_prompt();
    
    while (1) {
        if (keyboard_available()) {
            char c = keyboard_read_char();
            
            if (c == '\n' || c == '\r') {
                input_buffer[input_pos] = '\0';
                process_command(input_buffer);
                input_pos = 0;
                print_prompt();
            } else if (c == '\b' && input_pos > 0) {
                input_pos--;
                input_buffer[input_pos] = '\0';
            } else if (c >= 32 && c < 127 && input_pos < MAX_CMD_LEN - 1) {
                input_buffer[input_pos++] = c;
            }
        }
        
        yield();
    }
}
