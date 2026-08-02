/**
 * ============================================================================
 * ComOS Video Driver
 * drivers/video.h
 * 
 * Driver de vídeo com suporte a VESA Framebuffer e VGA text mode
 * Interface gráfica básica para windowing system
 * 
 * Autor: ComOS Development Team
 * Licença: Proprietary
 * ============================================================================
 */

#ifndef _COMOS_DRIVERS_VIDEO_H
#define _COMOS_DRIVERS_VIDEO_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================================
 * Constants
 * ============================================================================ */

/* VGA Text Mode */
#define VGA_WIDTH           80
#define VGA_HEIGHT          25
#define VGA_MEMORY          0xB8000
#define VGA_COLORS          16

/* VESA Constants */
#define VESA_MODE_FLAG      0x4000
#define VESA_LINEAR_MODEL   0x40

/* Color definitions */
#define COLOR_BLACK         0x000000
#define COLOR_BLUE          0x0000AA
#define COLOR_GREEN         0x00AA00
#define COLOR_CYAN          0x00AAAA
#define COLOR_RED           0xAA0000
#define COLOR_MAGENTA       0xAA00AA
#define COLOR_BROWN         0xAA5500
#define COLOR_LIGHT_GRAY    0xAAAAAA
#define COLOR_DARK_GRAY     0x555555
#define COLOR_LIGHT_BLUE    0x5555FF
#define COLOR_LIGHT_GREEN   0x55FF55
#define COLOR_LIGHT_CYAN    0x55FFFF
#define COLOR_LIGHT_RED     0xFF5555
#define COLOR_LIGHT_MAGENTA 0xFF55FF
#define COLOR_YELLOW        0xFFFF55
#define COLOR_WHITE         0xFFFFFF

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief RGB Color structure
 */
typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} color_t;

/**
 * @brief Rectangle structure
 */
typedef struct {
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
} rect_t;

/**
 * @brief Point structure
 */
typedef struct {
    int32_t x;
    int32_t y;
} point_t;

/**
 * @brief VESA Info Block
 */
typedef struct __attribute__((packed)) {
    char signature[4];          /* "VESA" */
    uint16_t version;           /* VESA version */
    uint16_t oem_string_off;    /* OEM string offset */
    uint32_t capabilities;      /* Capabilities */
    uint16_t video_mode_off;    /* Video mode list offset */
    uint16_t total_memory;      /* Total memory (64KB blocks) */
    uint16_t oem_software_rev;  /* OEM software revision */
    uint16_t oem_vendor_off;    /* OEM vendor name offset */
    uint16_t oem_product_off;   /* OEM product name offset */
    uint16_t oem_revision_off;  /* OEM revision offset */
    uint8_t reserved[222];
    uint8_t oem_data[256];
} vesa_info_t;

/**
 * @brief VESA Mode Info Block
 */
typedef struct __attribute__((packed)) {
    uint16_t attributes;        /* Mode attributes */
    uint8_t win_a;              /* Window A attributes */
    uint8_t win_b;              /* Window B attributes */
    uint16_t granularity;       /* Granularity (KB) */
    uint16_t win_size;          /* Window size (KB) */
    uint16_t segment_a;         /* Window A start segment */
    uint16_t segment_b;         /* Window B start segment */
    uint32_t func_ptr;          /* Function pointer */
    uint16_t pitch;             /* Bytes per scanline */
    uint16_t width;             /* Width in pixels */
    uint16_t height;            /* Height in pixels */
    uint8_t char_width;         /* Character cell width */
    uint8_t char_height;        /* Character cell height */
    uint8_t planes;             /* Number of planes */
    uint8_t bpp;                /* Bits per pixel */
    uint8_t banks;              /* Number of banks */
    uint8_t memory_model;       /* Memory model */
    uint8_t bank_size;          /* Bank size (KB) */
    uint8_t image_pages;        /* Number of image pages */
    uint8_t reserved;           /* Reserved */
    uint8_t red_mask;           /* Red mask info */
    uint8_t red_pos;            /* Red position */
    uint8_t green_mask;         /* Green mask info */
    uint8_t green_pos;          /* Green position */
    uint8_t blue_mask;          /* Blue mask info */
    uint8_t blue_pos;           /* Blue position */
    uint8_t rsvd_mask;          /* Reserved mask info */
    uint8_t rsvd_pos;           /* Reserved position */
    uint8_t direct_color;       /* Direct color attributes */
    uint32_t framebuffer;       /* Physical framebuffer address */
    uint32_t offscreen_offset;  /* Offscreen memory offset */
    uint16_t offscreen_size;    /* Offscreen memory size */
    uint8_t reserved2[206];
} vesa_mode_info_t;

/**
 * @brief Framebuffer descriptor
 */
typedef struct {
    void* base;                 /* Base address */
    uint32_t width;             /* Width in pixels */
    uint32_t height;            /* Height in pixels */
    uint32_t pitch;             /* Bytes per scanline */
    uint8_t bpp;                /* Bits per pixel */
    uint8_t bytes_per_pixel;    /* Bytes per pixel */
    uint8_t red_mask;           /* Red mask */
    uint8_t green_mask;         /* Green mask */
    uint8_t blue_mask;          /* Blue mask */
    uint8_t red_shift;          /* Red shift */
    uint8_t green_shift;        /* Green shift */
    uint8_t blue_shift;         /* Blue shift */
} framebuffer_t;

/**
 * @brief Graphics context
 */
typedef struct {
    framebuffer_t* fb;          /* Framebuffer */
    color_t foreground;         /* Foreground color */
    color_t background;         /* Background color */
    int cursor_x;               /* Cursor X position */
    int cursor_y;               /* Cursor Y position */
    int cursor_visible;         /* Cursor visibility */
    uint32_t clip_x;            /* Clipping region */
    uint32_t clip_y;
    uint32_t clip_width;
    uint32_t clip_height;
} graphics_context_t;

/**
 * @brief Font glyph
 */
typedef struct {
    uint8_t width;
    uint8_t height;
    uint8_t data[];             /* Glyph bitmap data */
} font_glyph_t;

/**
 * @brief Video driver state
 */
typedef struct {
    int initialized;
    int graphics_mode;          /* 0 = text, 1 = graphics */
    
    /* Text mode */
    uint16_t* text_buffer;
    size_t text_cols;
    size_t text_rows;
    size_t cursor_x;
    size_t cursor_y;
    
    /* Graphics mode */
    framebuffer_t framebuffer;
    graphics_context_t gc;
    
    /* VESA info */
    vesa_info_t vesa_info;
    vesa_mode_info_t mode_info;
    uint16_t current_mode;
} video_state_t;

/* ============================================================================
 * Function Prototypes - Initialization
 * ============================================================================ */

/**
 * @brief Initialize video driver
 * @return 0 on success, -1 on error
 */
int video_init(void);

/**
 * @brief Detect VESA BIOS extensions
 * @param info Output: VESA info block
 * @return 0 if VESA available, -1 if not
 */
int video_detect_vesa(vesa_info_t* info);

/**
 * @brief Set VESA video mode
 * @param mode VESA mode number
 * @return 0 on success, -1 on error
 */
int video_set_mode(uint16_t mode);

/**
 * @brief Get current video mode info
 * @param mode Mode number
 * @param info Output: mode info
 * @return 0 on success, -1 on error
 */
int video_get_mode_info(uint16_t mode, vesa_mode_info_t* info);

/* ============================================================================
 * Function Prototypes - Text Mode
 * ============================================================================ */

/**
 * @brief Clear text screen
 */
void video_text_clear(void);

/**
 * @brief Put character at current cursor position
 * @param c Character to print
 */
void video_text_putchar(char c);

/**
 * @brief Print string at current cursor position
 * @param str String to print
 */
void video_text_print(const char* str);

/**
 * @brief Print string with newline
 * @param str String to print
 */
void video_text_println(const char* str);

/**
 * @brief Set cursor position
 * @param x Column
 * @param y Row
 */
void video_text_set_cursor(size_t x, size_t y);

/**
 * @brief Set text color
 * @param fg Foreground color (0-15)
 * @param bg Background color (0-15)
 */
void video_text_set_color(uint8_t fg, uint8_t bg);

/**
 * @brief Scroll text screen up by n lines
 * @param lines Number of lines to scroll
 */
void video_text_scroll(size_t lines);

/* ============================================================================
 * Function Prototypes - Graphics Mode
 * ============================================================================ */

/**
 * @brief Clear framebuffer
 * @param color Color to fill with
 */
void video_graphics_clear(color_t color);

/**
 * @brief Draw a pixel
 * @param x X coordinate
 * @param y Y coordinate
 * @param color Pixel color
 */
void video_graphics_put_pixel(int32_t x, int32_t y, color_t color);

/**
 * @brief Get pixel color
 * @param x X coordinate
 * @param y Y coordinate
 * @return Pixel color
 */
color_t video_graphics_get_pixel(int32_t x, int32_t y);

/**
 * @brief Draw a horizontal line
 * @param x0 Start X
 * @param y Y coordinate
 * @param x1 End X
 * @param color Line color
 */
void video_graphics_hline(int32_t x0, int32_t y, int32_t x1, color_t color);

/**
 * @brief Draw a vertical line
 * @param x X coordinate
 * @param y0 Start Y
 * @param y1 End Y
 * @param color Line color
 */
void video_graphics_vline(int32_t x, int32_t y0, int32_t y1, color_t color);

/**
 * @brief Draw a line (Bresenham's algorithm)
 * @param x0 Start X
 * @param y0 Start Y
 * @param x1 End X
 * @param y1 End Y
 * @param color Line color
 */
void video_graphics_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, color_t color);

/**
 * @brief Draw a rectangle outline
 * @param x X position
 * @param y Y position
 * @param width Rectangle width
 * @param height Rectangle height
 * @param color Rectangle color
 */
void video_graphics_rect(int32_t x, int32_t y, uint32_t width, uint32_t height, color_t color);

/**
 * @brief Draw a filled rectangle
 * @param x X position
 * @param y Y position
 * @param width Rectangle width
 * @param height Rectangle height
 * @param color Fill color
 */
void video_graphics_fill_rect(int32_t x, int32_t y, uint32_t width, uint32_t height, color_t color);

/**
 * @brief Draw a circle (Midpoint algorithm)
 * @param cx Center X
 * @param cy Center Y
 * @param radius Circle radius
 * @param color Circle color
 */
void video_graphics_circle(int32_t cx, int32_t cy, int32_t radius, color_t color);

/**
 * @brief Draw a filled circle
 * @param cx Center X
 * @param cy Center Y
 * @param radius Circle radius
 * @param color Fill color
 */
void video_graphics_fill_circle(int32_t cx, int32_t cy, int32_t radius, color_t color);

/**
 * @brief Draw a character
 * @param x X position
 * @param y Y position
 * @param c Character to draw
 * @param color Character color
 */
void video_graphics_char(int32_t x, int32_t y, char c, color_t color);

/**
 * @brief Draw a string
 * @param x X position
 * @param y Y position
 * @param str String to draw
 * @param color Text color
 */
void video_graphics_string(int32_t x, int32_t y, const char* str, color_t color);

/**
 * @brief Draw an image (bitmap)
 * @param x X position
 * @param y Y position
 * @param width Image width
 * @param height Image height
 * @param data Image data (RGBA)
 */
void video_graphics_image(int32_t x, int32_t y, uint32_t width, uint32_t height, const uint8_t* data);

/**
 * @brief Blit one rectangle to another
 * @param dest_x Destination X
 * @param dest_y Destination Y
 * @param src_x Source X
 * @param src_y Source Y
 * @param width Width to copy
 * @param height Height to copy
 */
void video_graphics_blit(int32_t dest_x, int32_t dest_y, int32_t src_x, int32_t src_y, uint32_t width, uint32_t height);

/**
 * @brief Update screen (for double buffering)
 */
void video_graphics_update(void);

/* ============================================================================
 * Function Prototypes - Utility
 * ============================================================================ */

/**
 * @brief Create color from RGB values
 * @param r Red (0-255)
 * @param g Green (0-255)
 * @param b Blue (0-255)
 * @param alpha Alpha (0-255), default 255
 * @return Color value
 */
color_t video_make_color(uint8_t r, uint8_t g, uint8_t b, uint8_t alpha);

/**
 * @brief Convert color to framebuffer format
 * @param color Color to convert
 * @return Packed color value
 */
uint32_t video_pack_color(color_t color);

/**
 * @brief Unpack color from framebuffer format
 * @param packed Packed color value
 * @return Color structure
 */
color_t video_unpack_color(uint32_t packed);

/**
 * @brief Get framebuffer info
 * @return Pointer to framebuffer descriptor
 */
framebuffer_t* video_get_framebuffer(void);

/**
 * @brief Set clipping region
 * @param x X position
 * @param y Y position
 * @param width Clip width
 * @param height Clip height
 */
void video_set_clip(int32_t x, int32_t y, uint32_t width, uint32_t height);

/**
 * @brief Reset clipping region (disable clipping)
 */
void video_reset_clip(void);

#endif /* _COMOS_DRIVERS_VIDEO_H */
