/* ============================================================================
 * Kerkil OS - Mandelbrot Fractal (mandelbrot.c)
 * ============================================================================
 * Visualizador do conjunto de Mandelbrot em tempo real
 * ============================================================================
 */

typedef unsigned int u32;
typedef double dbl;

#define WIDTH 1024
#define HEIGHT 768
#define MAX_ITER 64

extern void vesa_putpixel(u32 x, u32 y, u32 color);
extern void vesa_fillrect(u32 x, u32 y, u32 w, u32 h, u32 color);

static u32 make_color(u8 r, u8 g, u8 b) {
    return (0xFFu << 24) | ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}

void _start(void) {
    /* Parâmetros do fractal */
    dbl re_min = -2.5, re_max = 1.0;
    dbl im_min = -1.0, im_max = 1.0;
    
    dbl re_scale = (re_max - re_min) / WIDTH;
    dbl im_scale = (im_max - im_min) / HEIGHT;
    
    /* Renderizar Mandelbrot */
    for (u32 py = 0; py < HEIGHT; py++) {
        for (u32 px = 0; px < WIDTH; px++) {
            dbl c_re = re_min + px * re_scale;
            dbl c_im = im_min + py * im_scale;
            
            dbl z_re = 0, z_im = 0;
            dbl z_re2 = 0, z_im2 = 0;
            u32 iter = 0;
            
            while (z_re2 + z_im2 <= 4.0 && iter < MAX_ITER) {
                z_im = 2.0 * z_re * z_im + c_im;
                z_re = z_re2 - z_im2 + c_re;
                z_re2 = z_re * z_re;
                z_im2 = z_im * z_im;
                iter++;
            }
            
            /* Colorir baseado no número de iterações */
            if (iter == MAX_ITER) {
                vesa_putpixel(px, py, make_color(0, 0, 0));
            } else {
                u8 r = (iter * 4) % 256;
                u8 g = (iter * 8) % 256;
                u8 b = (iter * 16) % 256;
                vesa_putpixel(px, py, make_color(r, g, b));
            }
        }
    }
    
    /* Loop infinito - fractal estático */
    while (1) {
        asm volatile("hlt");
    }
}
