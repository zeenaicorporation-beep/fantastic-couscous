/**
 * ============================================================================
 * ComOS Kernel - Main Entry Point and Initialization
 * kernel/main.c
 * 
 * Núcleo do sistema operacional ComOS
 * Gerenciamento de inicialização, hardware e subsistemas básicos
 * 
 * Autor: ComOS Development Team
 * Licença: Proprietary
 * ============================================================================
 */

#include <stdint.h>
#include <stddef.h>
#include "kernel/memory.h"
#include "kernel/interrupt.h"
#include "kernel/scheduler.h"
#include "kernel/syscall.h"
#include "drivers/keyboard.h"
#include "drivers/video.h"
#include "drivers/disk.h"

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

typedef uint8_t     u8;
typedef uint16_t    u16;
typedef uint32_t    u32;
typedef uint64_t    u64;
typedef int8_t      s8;
typedef int16_t     s16;
typedef int32_t     s32;
typedef int64_t     s64;

/* ============================================================================
 * External Symbols (from assembly)
 * ============================================================================ */

extern void* gdt_ptr;
extern void* idt_load;

/* ============================================================================
 * VGA Framebuffer Constants
 * ============================================================================ */

#define VGA_WIDTH       80
#define VGA_HEIGHT      25
#define VGA_MEMORY      0xB8000
#define VGA_COLOR       0x0F  /* White on black */

/* ============================================================================
 * Global Variables
 * ============================================================================ */

static size_t terminal_row = 0;
static size_t terminal_col = 0;
static uint16_t* terminal_buffer = (uint16_t*)VGA_MEMORY;

/* ============================================================================
 * Terminal Functions - Basic VGA Text Mode Output
 * ============================================================================ */

/**
 * @brief Set cursor position on screen
 * @param x Column (0-79)
 * @param y Row (0-24)
 */
void terminal_setcursor(size_t x, size_t y) {
    if (x >= VGA_WIDTH) x = VGA_WIDTH - 1;
    if (y >= VGA_HEIGHT) y = VGA_HEIGHT - 1;
    
    terminal_row = y;
    terminal_col = x;
    
    /* Update hardware cursor via VGA port */
    u16 pos = y * VGA_WIDTH + x;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (u8)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (u8)((pos >> 8) & 0xFF));
}

/**
 * @brief Put a single character at current cursor position
 * @param c Character to print
 */
void terminal_putchar(char c) {
    if (c == '\n') {
        terminal_col = 0;
        terminal_row++;
    } else if (c == '\r') {
        terminal_col = 0;
    } else if (c == '\t') {
        terminal_col = (terminal_col + 8) & ~7;
    } else if (c == '\b') {
        if (terminal_col > 0) {
            terminal_col--;
            terminal_buffer[terminal_row * VGA_WIDTH + terminal_col] = 
                (VGA_COLOR << 8) | ' ';
        }
    } else {
        terminal_buffer[terminal_row * VGA_WIDTH + terminal_col] = 
            (VGA_COLOR << 8) | c;
        terminal_col++;
    }
    
    /* Scroll if needed */
    if (terminal_col >= VGA_WIDTH) {
        terminal_col = 0;
        terminal_row++;
    }
    
    if (terminal_row >= VGA_HEIGHT) {
        /* Scroll entire screen */
        for (size_t i = 0; i < (VGA_HEIGHT - 1) * VGA_WIDTH; i++) {
            terminal_buffer[i] = terminal_buffer[i + VGA_WIDTH];
        }
        /* Clear last line */
        for (size_t i = (VGA_HEIGHT - 1) * VGA_WIDTH; i < VGA_WIDTH * VGA_HEIGHT; i++) {
            terminal_buffer[i] = (VGA_COLOR << 8) | ' ';
        }
        terminal_row = VGA_HEIGHT - 1;
    }
    
    terminal_setcursor(terminal_col, terminal_row);
}

/**
 * @brief Print a null-terminated string
 * @param str String to print
 */
void terminal_print(const char* str) {
    while (*str) {
        terminal_putchar(*str++);
    }
}

/**
 * @brief Print a null-terminated string with newline
 * @param str String to print
 */
void terminal_println(const char* str) {
    terminal_print(str);
    terminal_print("\r\n");
}

/**
 * @brief Print integer in hexadecimal format
 * @param value Value to print
 */
void terminal_print_hex(uint64_t value) {
    char hex_chars[] = "0123456789ABCDEF";
    char buffer[18];
    buffer[0] = '0';
    buffer[1] = 'x';
    
    for (int i = 0; i < 16; i++) {
        buffer[2 + i] = hex_chars[(value >> (60 - i * 4)) & 0xF];
    }
    buffer[18] = '\0';
    
    /* Skip leading zeros */
    int start = 2;
    while (start < 17 && buffer[start] == '0') start++;
    if (start == 18) start = 17;  /* Print at least one zero */
    
    buffer[17] = '\0';
    terminal_print(&buffer[start - 1]);
}

/**
 * @brief Clear the screen
 */
void terminal_clear(void) {
    for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        terminal_buffer[i] = (VGA_COLOR << 8) | ' ';
    }
    terminal_setcursor(0, 0);
}

/**
 * @brief Initialize terminal
 */
void terminal_init(void) {
    terminal_row = 0;
    terminal_col = 0;
    terminal_clear();
}

/* ============================================================================
 * Port I/O Functions
 * ============================================================================ */

/**
 * @brief Write byte to I/O port
 * @param port Port number
 * @param value Value to write
 */
void outb(u16 port, u8 value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

/**
 * @brief Read byte from I/O port
 * @param port Port number
 * @return Value read
 */
u8 inb(u16 port) {
    u8 ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/**
 * @brief Write word to I/O port
 * @param port Port number
 * @param value Value to write
 */
void outw(u16 port, u16 value) {
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}

/**
 * @brief Read word from I/O port
 * @param port Port number
 * @return Value read
 */
u16 inw(u16 port) {
    u16 ret;
    __asm__ volatile ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

/**
 * @brief Wait for I/O operation to complete
 */
void io_wait(void) {
    outb(0x80, 0);  /* POST port */
}

/* ============================================================================
 * CPUID Function
 * ============================================================================ */

/**
 * @brief Execute CPUID instruction
 * @param leaf CPUID leaf/function number
 * @param eax Pointer to store EAX result
 * @param ebx Pointer to store EBX result
 * @param ecx Pointer to store ECX result
 * @param edx Pointer to store EDX result
 */
void cpuid(u32 leaf, u32* eax, u32* ebx, u32* ecx, u32* edx) {
    __asm__ volatile ("cpuid" 
                      : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
                      : "a"(leaf));
}

/**
 * @brief Get CPU vendor string
 * @return Pointer to static buffer containing vendor string
 */
const char* get_cpu_vendor(void) {
    static char vendor[13];
    u32 eax, ebx, ecx, edx;
    
    cpuid(0, &eax, &ebx, &ecx, &edx);
    
    ((u32*)vendor)[0] = ebx;
    ((u32*)vendor)[1] = edx;
    ((u32*)vendor)[2] = ecx;
    vendor[12] = '\0';
    
    return vendor;
}

/* ============================================================================
 * Spinlock Implementation
 * ============================================================================ */

typedef struct {
    volatile int locked;
} spinlock_t;

#define SPINLOCK_INIT { 0 }

/**
 * @brief Acquire spinlock
 * @param lock Pointer to spinlock
 */
void spinlock_acquire(spinlock_t* lock) {
    while (__sync_lock_test_and_set(&lock->locked, 1)) {
        __asm__ volatile ("pause");
    }
}

/**
 * @brief Release spinlock
 * @param lock Pointer to spinlock
 */
void spinlock_release(spinlock_t* lock) {
    __sync_lock_release(&lock->locked);
}

/* ============================================================================
 * Kernel Main Entry Point
 * Called from bootloader assembly after switching to long mode
 * ============================================================================ */

void kernel_main(void) {
    /* Initialize terminal */
    terminal_init();
    
    /* Print welcome message */
    terminal_println("============================================================");
    terminal_println("                    ComOS v1.0                              ");
    terminal_println("         Sistema Operacional de Propósito Geral             ");
    terminal_println("============================================================");
    terminal_println("");
    
    /* Display CPU information */
    terminal_print("CPU Vendor: ");
    terminal_println(get_cpu_vendor());
    
    /* Display memory information */
    terminal_print("Kernel loaded at: 0x");
    terminal_print_hex((uint64_t)kernel_main);
    terminal_println("");
    
    /* Initialize subsystems */
    terminal_println("[INIT] Initializing memory manager...");
    memory_manager_init();
    
    terminal_println("[INIT] Initializing interrupt controller...");
    interrupt_init();
    
    terminal_println("[INIT] Initializing keyboard driver...");
    keyboard_init();
    
    terminal_println("[INIT] Initializing video driver...");
    video_init();
    
    terminal_println("[INIT] Initializing disk driver...");
    disk_init();
    
    terminal_println("[INIT] Initializing process scheduler...");
    scheduler_init();
    
    terminal_println("[INIT] Initializing syscall interface...");
    syscall_init();
    
    terminal_println("");
    terminal_println("============================================================");
    terminal_println("                    System Ready                            ");
    terminal_println("============================================================");
    terminal_println("");
    
    /* Start the shell */
    terminal_println("[SHELL] Starting ComOS Shell...");
    terminal_println("");
    
    /* Enable interrupts */
    __asm__ volatile ("sti");
    
    /* Run shell main loop */
    shell_main();
    
    /* Should never reach here */
    terminal_println("[ERROR] Shell returned unexpectedly!");
    
    /* Halt CPU */
    while (1) {
        __asm__ volatile ("hlt");
    }
}

/**
 * @brief Kernel panic handler
 * @param message Error message
 */
void kernel_panic(const char* message) {
    __asm__ volatile ("cli");  /* Disable interrupts */
    
    terminal_clear();
    terminal_println("============================================================");
    terminal_println("                    KERNEL PANIC                            ");
    terminal_println("============================================================");
    terminal_println("");
    terminal_print("Error: ");
    terminal_println(message);
    terminal_println("");
    terminal_println("System halted. Please restart your computer.");
    
    while (1) {
        __asm__ volatile ("hlt");
    }
}

/**
 * @brief Delay function (busy wait)
 * @param ms Milliseconds to delay
 */
void delay_ms(u32 ms) {
    /* Rough calibration - adjust based on CPU speed */
    volatile u32 count = ms * 100000;
    while (count--) {
        __asm__ volatile ("nop");
    }
}
