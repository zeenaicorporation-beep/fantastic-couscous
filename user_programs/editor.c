/* ============================================================================
 * Kerkil OS - Simple Text Editor (editor.c)
 * ============================================================================
 * Editor de texto básico
 * ============================================================================
 */

typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;

#define WIDTH 1024
#define HEIGHT 768
#define FONT_W 8
#define FONT_H 16
#define COLS (WIDTH / FONT_W)
#define ROWS (HEIGHT / FONT_H)
#define MAX_LINES 100
#define MAX_LINE_LEN 128

#define COLOR_BLACK     0xFF000000
#define COLOR_WHITE     0xFFFFFFFF
#define COLOR_GRAY      0xFF404040
#define COLOR_GREEN     0xFF00FF00

extern void vesa_fillrect(u32 x, u32 y, u32 w, u32 h, u32 color);
extern void vesa_puts(u32 x, u32 y, const char* str, u32 color);

static char lines[MAX_LINES][MAX_LINE_LEN];
static u32 num_lines = 1;
static u32 cursor_x = 0, cursor_y = 0;
static u32 scroll = 0;

static void clear_screen(void) {
    vesa_fillrect(0, 0, WIDTH, HEIGHT, COLOR_BLACK);
}

static void draw_status(void) {
    vesa_fillrect(0, HEIGHT - FONT_H, WIDTH, FONT_H, COLOR_GRAY);
    vesa_puts(10, HEIGHT - FONT_H, "Editor - WASD: move, Enter: newline, Backspace: delete", COLOR_WHITE);
}

static void draw_text(void) {
    clear_screen();
    
    for (u32 i = 0; i < num_lines && i < ROWS - 1; i++) {
        vesa_puts(0, i * FONT_H, lines[i], COLOR_WHITE);
    }
    
    /* Cursor */
    if (cursor_y < ROWS - 1) {
        vesa_fillrect(cursor_x * FONT_W, cursor_y * FONT_H, FONT_W, 2, COLOR_GREEN);
    }
    
    draw_status();
}

void _start(void) {
    /* Inicializar */
    for (u32 i = 0; i < MAX_LINES; i++) {
        lines[i][0] = '\0';
    }
    lines[0][0] = '>';
    lines[0][1] = ' ';
    lines[0][2] = '\0';
    
    draw_text();
    
    while (1) {
        /* Simplesmente mostra o editor - input real requer driver de teclado */
        asm volatile("hlt");
    }
}
