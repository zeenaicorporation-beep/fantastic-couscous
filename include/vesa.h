/* ============================================================================
 * Kerkil OS - VESA Driver Header (vesa.h)
 * ============================================================================
 * Interface para driver gráfico VESA/VBE
 * ============================================================================
 */

#ifndef _VESA_H
#define _VESA_H

#include "kernel.h"

/* ============================================================================
 * Inicialização e configuração
 * ============================================================================
 */

/* Inicializar o driver VESA com parâmetros do framebuffer */
void vesa_init(void* base, u32 width, u32 height, u32 pitch, u32 bpp);

/* Obter largura da tela */
u32 vesa_get_width(void);

/* Obter altura da tela */
u32 vesa_get_height(void);

/* Obter pitch (bytes por linha) */
u32 vesa_get_pitch(void);

/* Obter bits por pixel */
u32 vesa_get_bpp(void);

/* Obter base do framebuffer */
void* vesa_get_base(void);

/* ============================================================================
 * Funções de desenho básicas
 * ============================================================================
 */

/* Desenhar um pixel na posição (x, y) com a cor especificada */
void vesa_putpixel(u32 x, u32 y, u32 color);

/* Preencher um retângulo com a cor especificada */
void vesa_fillrect(u32 x, u32 y, u32 width, u32 height, u32 color);

/* Desenhar uma linha horizontal */
void vesa_hline(u32 x, u32 y, u32 length, u32 color);

/* Desenhar uma linha vertical */
void vesa_vline(u32 x, u32 y, u32 length, u32 color);

/* Desenhar um retângulo (apenas borda) */
void vesa_drawrect(u32 x, u32 y, u32 width, u32 height, u32 color);

/* Desenhar um círculo */
void vesa_drawcircle(u32 center_x, u32 center_y, u32 radius, u32 color);

/* Preencher um círculo */
void vesa_fillcircle(u32 center_x, u32 center_y, u32 radius, u32 color);

/* ============================================================================
 * Funções de texto
 * ============================================================================
 */

/* Desenhar um caractere na posição (x, y) */
void vesa_draw_char(u32 x, u32 y, char c, u32 color);

/* Desenhar uma string na posição (x, y) */
void vesa_puts(u32 x, u32 y, const char* str, u32 color);

/* Limpar tela inteira com a cor preta */
void vesa_clear(void);

/* ============================================================================
 * Cores utilitárias
 * ============================================================================
 */

/* Criar cor RGB (0-255 para cada componente) */
u32 vesa_rgb(u8 r, u8 g, u8 b);

/* Criar cor RGBA (com alpha) */
u32 vesa_rgba(u8 r, u8 g, u8 b, u8 a);

#endif /* _VESA_H */
