/*
 * ZYOS Memory Manager
 * Advanced Physical and Virtual Memory Management
 */

#include "core/types.h"
#include "memory/allocator.h"

#define PHYSICAL_MEMORY_START  0x00100000
#define KERNEL_HEAP_START      0xC0000000
#define USER_SPACE_START       0x08048000
#define MAX_MEMORY_REGIONS     1024

typedef struct {
    u32 start;
    u32 end;
    bool free;
} memory_region_t;

static memory_region_t regions[MAX_MEMORY_REGIONS];
static u32 total_regions = 0;
static u32 total_memory = 0;
static u32 used_memory = 0;

void memory_manager_init(void) {
    log_info("Initializing memory manager...");
    
    // Detect available memory from BIOS/UEFI
    detect_memory_map();
    
    // Initialize physical memory allocator
    pmm_initialize();
    
    // Initialize virtual memory manager
    vmm_initialize();
    
    // Setup kernel heap
    setup_kernel_heap();
    
    log_info("Memory manager initialized: %d MB total", total_memory / (1024 * 1024));
}

void detect_memory_map(void) {
    // Memory detection implementation
    // Uses INT 0x15 or UEFI GetMemoryMap
}

void* kmalloc(size_t size) {
    if (size == 0) return NULL;
    
    // Find suitable free region
    for (u32 i = 0; i < total_regions; i++) {
        if (regions[i].free && (regions[i].end - regions[i].start >= size)) {
            u32 addr = regions[i].start;
            regions[i].start += size;
            used_memory += size;
            
            if (regions[i].start >= regions[i].end) {
                regions[i].free = true;
            }
            
            return (void*)addr;
        }
    }
    
    return NULL; // Out of memory
}

void kfree(void* ptr) {
    if (ptr == NULL) return;
    
    // Return memory to pool
    u32 addr = (u32)ptr;
    for (u32 i = 0; i < total_regions; i++) {
        if (regions[i].end == addr) {
            regions[i].end += get_block_size(ptr);
            regions[i].free = true;
            used_memory -= get_block_size(ptr);
            return;
        }
    }
}

void* page_alloc(void) {
    return kmalloc(PAGE_SIZE);
}

void page_free(void* page) {
    kfree(page);
}

u32 get_total_memory(void) {
    return total_memory;
}

u32 get_used_memory(void) {
    return used_memory;
}

u32 get_free_memory(void) {
    return total_memory - used_memory;
}
