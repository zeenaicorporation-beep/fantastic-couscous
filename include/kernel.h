/* ============================================================================
 * Kerkil OS - Kernel Header (kernel.h)
 * ============================================================================
 * Definições e declarações globais do kernel
 * ============================================================================
 */

#ifndef _KERNEL_H
#define _KERNEL_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* ============================================================================
 * Tipos básicos
 * ============================================================================
 */

typedef uint8_t     u8;
typedef uint16_t    u16;
typedef uint32_t    u32;
typedef uint64_t    u64;
typedef int8_t      s8;
typedef int16_t     s16;
typedef int32_t     s32;
typedef int64_t     s64;

/* ============================================================================
 * Macros úteis
 * ============================================================================
 */

#define NULL            ((void*)0)
#define UNUSED(x)       (void)(x)
#define ARRAY_SIZE(a)   (sizeof(a) / sizeof((a)[0]))
#define MIN(a, b)       ((a) < (b) ? (a) : (b))
#define MAX(a, b)       ((a) > (b) ? (a) : (b))

/* ============================================================================
 * Cores (RGB 32-bit: 0xAARRGGBB)
 * ============================================================================
 */

#define COLOR_BLACK         0xFF000000
#define COLOR_WHITE         0xFFFFFFFF
#define COLOR_RED           0xFFFF0000
#define COLOR_GREEN         0xFF00FF00
#define COLOR_BLUE          0xFF0000FF
#define COLOR_YELLOW        0xFFFFFF00
#define COLOR_CYAN          0xFF00FFFF
#define COLOR_MAGENTA       0xFFFF00FF
#define COLOR_GRAY          0xFF808080
#define COLOR_DARK_GRAY     0xFF404040
#define COLOR_LIGHT_BLUE    0xFFADD8E6
#define COLOR_LIME          0xFF32CD32
#define COLOR_ORANGE        0xFFFFA500

/* ============================================================================
 * Estrutura de framebuffer VESA
 * ============================================================================
 */

struct framebuffer {
    void* base;
    u32 width;
    u32 height;
    u32 pitch;
    u32 bpp;
};

extern struct framebuffer g_fb;

/* ============================================================================
 * Declarações de funções do kernel
 * ============================================================================
 */

/* kernel.c */
void kernel_main(u32 magic, void* mboot_info);
void panic(const char* msg);
void kprintf(const char* fmt, ...);

/* serial.c */
void serial_init(void);
void serial_write(char c);
void serial_puts(const char* str);

/* ============================================================================
 * Funções de string (string.c)
 * ============================================================================
 */

void* memset(void* dest, int val, size_t n);
void* memcpy(void* dest, const void* src, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);
size_t strlen(const char* str);
char* strcpy(char* dest, const char* src);
int strcmp(const char* s1, const char* s2);

#endif /* _KERNEL_H */
