/* ============================================================================
 * Kerkil OS - Keyboard Driver (keyboard.c)
 * ============================================================================
 * Driver para teclado PS/2 usando scan code set 1
 * ============================================================================
 */

#include "keyboard.h"

/* Portas do teclado */
#define KBD_DATA_PORT   0x60
#define KBD_STATUS_PORT 0x64

/* Bits de status */
#define KBD_STATUS_OUTPUT_FULL 0x01

/* Buffer circular de teclas */
static char g_keyboard_buffer[KEYBOARD_BUFFER_SIZE];
static u32 g_kb_head = 0;
static u32 g_kb_tail = 0;
static bool g_shift_pressed = false;
static bool g_caps_lock = false;

/* Mapa de scan codes para ASCII (scan code set 1) - teclas normais */
static const char scancode_normal[128] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',
    'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ', 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

/* Mapa com shift pressionado */
static const char scancode_shift[128] = {
    0, 0, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0, '|',
    'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' ', 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

/* Scan codes das teclas modificadoras */
#define SCAN_LSHIFT     0x2A
#define SCAN_RSHIFT     0x36
#define SCAN_CAPSLOCK   0x3A
#define SCAN_CTRL       0x1D
#define SCAN_ALT        0x38

/* ============================================================================
 * keyboard_init - Inicializar driver de teclado
 * ============================================================================
 */
void keyboard_init(void)
{
    /* Limpar buffer */
    for (u32 i = 0; i < KEYBOARD_BUFFER_SIZE; i++) {
        g_keyboard_buffer[i] = 0;
    }
    g_kb_head = 0;
    g_kb_tail = 0;
    g_shift_pressed = false;
    g_caps_lock = false;
    
    serial_puts("[Keyboard] Inicializado\n");
}

/* ============================================================================
 * keyboard_handler - Handler de interrupção do teclado (chamado pelo IDT)
 * ============================================================================
 */
void keyboard_handler(void)
{
    /* Ler scan code */
    u8 scan_code;
    asm volatile("inb %1, %0" : "=a"(scan_code) : "d"(KBD_DATA_PORT));
    
    /* Verificar se é make (pressionar) ou break (soltar) */
    bool is_break = (scan_code & 0x80) != 0;
    scan_code &= 0x7F;
    
    if (scan_code >= 128) return;
    
    /* Teclas modificadoras */
    if (scan_code == SCAN_LSHIFT || scan_code == SCAN_RSHIFT) {
        g_shift_pressed = !is_break;
        return;
    }
    
    if (scan_code == SCAN_CAPSLOCK && !is_break) {
        g_caps_lock = !g_caps_lock;
        return;
    }
    
    /* Ignorar break codes para outras teclas */
    if (is_break) return;
    
    /* Obter caractere */
    char c = 0;
    
    if (g_shift_pressed) {
        c = scancode_shift[scan_code];
    } else {
        c = scancode_normal[scan_code];
    }
    
    /* Aplicar caps lock para letras */
    if (g_caps_lock && c >= 'a' && c <= 'z') {
        c = c - 'a' + 'A';
    } else if (g_caps_lock && c >= 'A' && c <= 'Z') {
        c = c - 'A' + 'a';
    }
    
    if (c != 0) {
        /* Adicionar ao buffer circular */
        u32 next_head = (g_kb_head + 1) % KEYBOARD_BUFFER_SIZE;
        if (next_head != g_kb_tail) {
            g_keyboard_buffer[g_kb_head] = c;
            g_kb_head = next_head;
        }
    }
}

/* ============================================================================
 * keyboard_available - Verificar se há tecla no buffer
 * ============================================================================
 */
bool keyboard_available(void)
{
    return g_kb_head != g_kb_tail;
}

/* ============================================================================
 * keyboard_read_char - Ler caractere do buffer (bloqueante)
 * ============================================================================
 */
char keyboard_read_char(void)
{
    while (!keyboard_available()) {
        asm volatile("hlt");
    }
    
    char c = g_keyboard_buffer[g_kb_tail];
    g_kb_tail = (g_kb_tail + 1) % KEYBOARD_BUFFER_SIZE;
    return c;
}
