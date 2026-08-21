/* ============================================================================
 * Kerkil OS - Image Viewer (imgview.c)
 * ============================================================================
 * Visualizador simples de imagens PPM (formato P6)
 * ============================================================================
 */

typedef unsigned char u8;
typedef unsigned int u32;

#define WIDTH 1024
#define HEIGHT 768

extern void vesa_putpixel(u32 x, u32 y, u32 color);
extern void vesa_fillrect(u32 x, u32 y, u32 w, u32 h, u32 color);
extern void vesa_puts(u32 x, u32 y, const char* str, u32 color);

/* Imagem de exemplo gerada proceduralmente (gradiente) */
static u32 make_color(u8 r, u8 g, u8 b) {
    return (0xFFu << 24) | ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}

void _start(void) {
    /* Fundo preto */
    vesa_fillrect(0, 0, WIDTH, HEIGHT, 0xFF000000);
    
    /* Desenhar gradiente como demonstração */
    for (u32 y = 0; y < HEIGHT; y++) {
        for (u32 x = 0; x < WIDTH; x++) {
            u8 r = (x * 255) / WIDTH;
            u8 g = (y * 255) / HEIGHT;
            u8 b = 128;
            vesa_putpixel(x, y, make_color(r, g, b));
        }
    }
    
    /* Desenhar círculo central */
    u32 cx = WIDTH / 2;
    u32 cy = HEIGHT / 2;
    u32 radius = 100;
    
    for (s32 dy = -radius; dy <= (s32)radius; dy++) {
        for (s32 dx = -radius; dx <= (s32)radius; dx++) {
            if (dx*dx + dy*dy <= radius*radius) {
                vesa_putpixel(cx + dx, cy + dy, make_color(255, 255, 255));
            }
        }
    }
    
    vesa_puts(10, 10, "Image Viewer Demo", 0xFFFFFFFF);
    vesa_puts(10, 30, "Gradiente + Circulo", 0xFFFF00FF);
    
    while (1) {
        asm volatile("hlt");
    }
}
