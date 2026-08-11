/*
 * ZYOS Type Definitions
 * Core system types and structures
 */

#ifndef _ZYOS_TYPES_H
#define _ZYOS_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Basic type definitions
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef int64_t  s64;

typedef float    f32;
typedef double   f64;

// Kernel status codes
typedef enum {
    KERNEL_INITIALIZING = 0,
    KERNEL_RUNNING = 1,
    KERNEL_PANIC = 2,
    KERNEL_SHUTDOWN = 3
} kernel_status_t;

// Kernel state structure
typedef struct {
    kernel_status_t status;
    u64 uptime;
    u64 total_memory;
    u64 used_memory;
    u32 process_count;
    u32 thread_count;
} kernel_state_t;

// Process states
typedef enum {
    PROCESS_RUNNING = 0,
    PROCESS_READY = 1,
    PROCESS_BLOCKED = 2,
    PROCESS_ZOMBIE = 3,
    PROCESS_DEAD = 4
} process_state_t;

// Memory regions
typedef enum {
    MEMORY_KERNEL = 0,
    MEMORY_USER = 1,
    MEMORY_SHARED = 2,
    MEMORY_MAPPED = 3
} memory_region_t;

// File types
typedef enum {
    FILE_REGULAR = 0,
    FILE_DIRECTORY = 1,
    FILE_SYMLINK = 2,
    FILE_DEVICE = 3,
    FILE_SOCKET = 4,
    FILE_PIPE = 5
} file_type_t;

// Device types
typedef enum {
    DEVICE_BLOCK = 0,
    DEVICE_CHAR = 1,
    DEVICE_NETWORK = 2
} device_type_t;

// Error codes
#define SUCCESS             0
#define ERROR_GENERAL       -1
#define ERROR_NOT_FOUND     -2
#define ERROR_PERMISSION    -3
#define ERROR_NO_MEMORY     -4
#define ERROR_INVALID_ARG   -5
#define ERROR_TIMEOUT       -6
#define ERROR_BUSY          -7
#define ERROR_EXISTS        -8

// System call numbers
#define SYS_EXIT            0
#define SYS_READ            1
#define SYS_WRITE           2
#define SYS_OPEN            3
#define SYS_CLOSE           4
#define SYS_FORK            5
#define SYS_EXEC            6
#define SYS_WAIT            7
#define SYS_CREATE          8
#define SYS_DELETE          9
#define SYS_SEEK            10
#define SYS_GETPID          11
#define SYS_KILL            12
#define SYS_SIGNAL          13

// Register structure for interrupts
typedef struct {
    u32 ds;
    u32 edi, esi, ebp, esp, ebx, edx, ecx, eax;
    u32 int_no, err_code;
    u32 eip, cs, eflags, useresp, ss;
} registers_t;

// Interrupt request numbers
#define IRQ_TIMER           0
#define IRQ_KEYBOARD        1
#define IRQ_CASCADE         2
#define IRQ_SERIAL2         3
#define IRQ_SERIAL1         4
#define IRQ_PARALLEL2       5
#define IRQ_FLOPPY          6
#define IRQ_PARALLEL1       7
#define IRQ_RTC             8
#define IRQ_FREE1           9
#define IRQ_FREE2           10
#define IRQ_FREE3           11
#define IRQ_MOUSE           12
#define IRQ_FPU             13
#define IRQ_PRIMARY_ATA     14
#define IRQ_SECONDARY_ATA   15

// Size constants
#define PAGE_SIZE           4096
#define SECTOR_SIZE         512
#define MAX_PATH            4096
#define MAX_FILENAME        255

#endif /* _ZYOS_TYPES_H */
