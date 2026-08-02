/**
 * ============================================================================
 * ComOS Memory Manager
 * kernel/memory.h / kernel/memory.c
 * 
 * Gerenciador de memória próprio com paginação e alocação dinâmica
 * Implementa: Physical Memory Manager, Heap Allocator, Virtual Memory
 * 
 * Autor: ComOS Development Team
 * Licença: Proprietary
 * ============================================================================
 */

#ifndef _COMOS_KERNEL_MEMORY_H
#define _COMOS_KERNEL_MEMORY_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================================
 * Constants and Definitions
 * ============================================================================ */

#define PAGE_SIZE           4096
#define PAGE_MASK           (~(PAGE_SIZE - 1))
#define HEAP_SIZE           (16 * 1024 * 1024)  /* 16 MB kernel heap */
#define KERNEL_HEAP_START   0xFFFF800000000000  /* Higher half kernel space */

#define MEMORY_BITMAP_SIZE  8192                /* Track up to 64MB * 8 = 512MB */
#define MAX_ALLOCATIONS     4096

/* Memory flags */
#define MEM_FREE            0x00
#define MEM_USED            0x01
#define MEM_RESERVED        0x02
#define MEM_KERNEL          0x04
#define MEM_USER            0x08

/* Page flags for page tables */
#define PAGE_PRESENT        (1 << 0)
#define PAGE_WRITABLE       (1 << 1)
#define PAGE_USER           (1 << 2)
#define PAGE_WRITETHROUGH   (1 << 3)
#define PAGE_NOCACHE        (1 << 4)
#define PAGE_ACCESSED       (1 << 5)
#define PAGE_DIRTY          (1 << 6)
#define PAGE_LARGE          (1 << 7)

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief Memory region descriptor
 */
typedef struct {
    uint64_t base;          /* Base address */
    uint64_t size;          /* Size in bytes */
    uint32_t type;          /* Memory type */
    uint32_t flags;         /* Flags */
} memory_region_t;

/**
 * @brief Physical memory bitmap entry
 */
typedef struct {
    uint8_t* bitmap;        /* Bitmap array */
    size_t total_pages;     /* Total pages tracked */
    size_t used_pages;      /* Currently used pages */
    size_t free_pages;      /* Currently free pages */
} physical_memory_t;

/**
 * @brief Heap allocation block header
 */
typedef struct heap_block {
    size_t size;                    /* Size of this block (including header) */
    struct heap_block* next;        /* Next block in list */
    struct heap_block* prev;        /* Previous block in list */
    uint32_t magic;                 /* Magic number for validation */
    uint32_t flags;                 /* Allocation flags */
} heap_block_t;

#define HEAP_BLOCK_MAGIC    0xDEADBEEF

/**
 * @brief Kernel heap descriptor
 */
typedef struct {
    uint8_t* start;                 /* Start of heap */
    uint8_t* end;                   /* End of heap */
    uint8_t* current;               /* Current allocation pointer */
    heap_block_t* first_block;      /* First block in linked list */
    size_t total_size;              /* Total heap size */
    size_t used_size;               /* Currently used size */
    spinlock_t lock;                /* Spinlock for thread safety */
} kernel_heap_t;

/**
 * @brief Page table entry (64-bit)
 */
typedef uint64_t page_table_entry_t;

/**
 * @brief Page directory structure
 */
typedef struct {
    page_table_entry_t* pml4;       /* PML4 table (Level 4) */
    page_table_entry_t* pdpt;       /* PDPT (Level 3) */
    page_table_entry_t* pd;         /* Page Directory (Level 2) */
    page_table_entry_t* pt;         /* Page Table (Level 1) */
} page_tables_t;

/**
 * @brief Address space descriptor
 */
typedef struct {
    page_tables_t* tables;          /* Page tables */
    uint64_t cr3_value;             /* CR3 register value */
    size_t total_pages;             /* Total mapped pages */
    size_t used_pages;              /* Used pages */
} address_space_t;

/* ============================================================================
 * Global Variables
 * ============================================================================ */

extern physical_memory_t g_phys_mem;
extern kernel_heap_t g_kernel_heap;
extern address_space_t g_kernel_as;

/* ============================================================================
 * Function Prototypes - Physical Memory Manager
 * ============================================================================ */

/**
 * @brief Initialize physical memory manager
 * Detects available memory and sets up bitmap
 */
void memory_manager_init(void);

/**
 * @brief Allocate a single physical page
 * @return Physical address of allocated page, or 0 on failure
 */
uint64_t phys_alloc_page(void);

/**
 * @brief Allocate multiple contiguous physical pages
 * @param count Number of pages to allocate
 * @return Physical address of first page, or 0 on failure
 */
uint64_t phys_alloc_pages(size_t count);

/**
 * @brief Free a physical page
 * @param addr Physical address of page to free
 */
void phys_free_page(uint64_t addr);

/**
 * @brief Free multiple physical pages
 * @param addr Physical address of first page
 * @param count Number of pages to free
 */
void phys_free_pages(uint64_t addr, size_t count);

/**
 * @brief Get number of free physical pages
 * @return Number of free pages
 */
size_t phys_get_free_pages(void);

/**
 * @brief Get total number of physical pages
 * @return Total pages
 */
size_t phys_get_total_pages(void);

/* ============================================================================
 * Function Prototypes - Kernel Heap
 * ============================================================================ */

/**
 * @brief Initialize kernel heap
 */
void kernel_heap_init(void);

/**
 * @brief Allocate memory from kernel heap
 * @param size Number of bytes to allocate
 * @return Pointer to allocated memory, or NULL on failure
 */
void* kmalloc(size_t size);

/**
 * @brief Allocate zero-initialized memory
 * @param nmemb Number of elements
 * @param size Size of each element
 * @return Pointer to allocated memory, or NULL on failure
 */
void* kcalloc(size_t nmemb, size_t size);

/**
 * @brief Reallocate memory block
 * @param ptr Pointer to existing block
 * @param size New size
 * @return Pointer to reallocated memory, or NULL on failure
 */
void* krealloc(void* ptr, size_t size);

/**
 * @brief Free memory block
 * @param ptr Pointer to block to free
 */
void kfree(void* ptr);

/**
 * @brief Get heap statistics
 * @param used Output: bytes used
 * @param free Output: bytes free
 */
void kheap_stats(size_t* used, size_t* free);

/* ============================================================================
 * Function Prototypes - Virtual Memory
 * ============================================================================ */

/**
 * @brief Initialize virtual memory system
 */
void virtual_memory_init(void);

/**
 * @brief Map a virtual address to physical address
 * @param virt Virtual address
 * @param phys Physical address
 * @param flags Page flags
 * @return 0 on success, -1 on failure
 */
int vm_map(uint64_t virt, uint64_t phys, uint32_t flags);

/**
 * @brief Unmap a virtual address
 * @param virt Virtual address to unmap
 * @return 0 on success, -1 on failure
 */
int vm_unmap(uint64_t virt);

/**
 * @brief Create a new address space
 * @return Pointer to new address space, or NULL on failure
 */
address_space_t* vm_create_address_space(void);

/**
 * @brief Destroy an address space
 * @param as Address space to destroy
 */
void vm_destroy_address_space(address_space_t* as);

/**
 * @brief Switch to a different address space
 * @param as Address space to switch to
 */
void vm_switch_address_space(address_space_t* as);

/**
 * @brief Get current address space
 * @return Pointer to current address space
 */
address_space_t* vm_get_current_address_space(void);

/**
 * @brief Flush TLB for a specific address
 * @param addr Virtual address to flush
 */
void vm_flush_tlb(uint64_t addr);

/**
 * @brief Flush entire TLB
 */
void vm_flush_tlb_all(void);

/* ============================================================================
 * Function Prototypes - Utility
 * ============================================================================ */

/**
 * @brief Align address up to page boundary
 * @param addr Address to align
 * @return Aligned address
 */
static inline uint64_t page_align_up(uint64_t addr) {
    return (addr + PAGE_SIZE - 1) & PAGE_MASK;
}

/**
 * @brief Align address down to page boundary
 * @param addr Address to align
 * @return Aligned address
 */
static inline uint64_t page_align_down(uint64_t addr) {
    return addr & PAGE_MASK;
}

/**
 * @brief Get page number from address
 * @param addr Address
 * @return Page number
 */
static inline uint64_t addr_to_page(uint64_t addr) {
    return addr >> 12;
}

/**
 * @brief Get address from page number
 * @param page Page number
 * @return Address
 */
static inline uint64_t page_to_addr(uint64_t page) {
    return page << 12;
}

#endif /* _COMOS_KERNEL_MEMORY_H */

/* ============================================================================
 * Implementation follows below (normally in memory.c)
 * ============================================================================ */

#ifdef _COMOS_MEMORY_IMPLEMENTATION

#include "kernel/memory.h"
#include "kernel/main.h"

/* Global variables */
physical_memory_t g_phys_mem;
kernel_heap_t g_kernel_heap;
address_space_t g_kernel_as;

static uint8_t g_memory_bitmap[MEMORY_BITMAP_SIZE];
static uint8_t g_heap_buffer[HEAP_SIZE] __attribute__((aligned(PAGE_SIZE)));

/**
 * @brief Find first free bit in bitmap
 * @return Bit index, or -1 if none found
 */
static int bitmap_find_free(uint8_t* bitmap, size_t bits) {
    for (size_t i = 0; i < bits; i++) {
        if (!(bitmap[i / 8] & (1 << (i % 8)))) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Set bit in bitmap
 */
static void bitmap_set(uint8_t* bitmap, size_t bit) {
    bitmap[bit / 8] |= (1 << (bit % 8));
}

/**
 * @brief Clear bit in bitmap
 */
static void bitmap_clear(uint8_t* bitmap, size_t bit) {
    bitmap[bit / 8] &= ~(1 << (bit % 8));
}

/**
 * @brief Test bit in bitmap
 */
static int bitmap_test(uint8_t* bitmap, size_t bit) {
    return (bitmap[bit / 8] >> (bit % 8)) & 1;
}

/**
 * @brief Initialize physical memory manager
 */
void memory_manager_init(void) {
    /* For now, assume 64MB of RAM starting at 1MB */
    /* In real implementation, parse E820 memory map */
    
    g_phys_mem.bitmap = g_memory_bitmap;
    g_phys_mem.total_pages = (64 * 1024 * 1024) / PAGE_SIZE;  /* 16384 pages */
    g_phys_mem.used_pages = 0;
    g_phys_mem.free_pages = g_phys_mem.total_pages;
    
    /* Clear bitmap */
    for (size_t i = 0; i < MEMORY_BITMAP_SIZE; i++) {
        g_memory_bitmap[i] = 0;
    }
    
    /* Reserve first 1MB (BIOS area, etc.) */
    size_t reserved_pages = (1 * 1024 * 1024) / PAGE_SIZE;
    for (size_t i = 0; i < reserved_pages && i < g_phys_mem.total_pages; i++) {
        bitmap_set(g_phys_mem.bitmap, i);
        g_phys_mem.used_pages++;
        g_phys_mem.free_pages--;
    }
    
    terminal_println("[MEMORY] Physical memory manager initialized");
    terminal_print("  Total pages: ");
    terminal_print_hex(g_phys_mem.total_pages);
    terminal_print("  Free pages: ");
    terminal_print_hex(g_phys_mem.free_pages);
    terminal_println("");
}

/**
 * @brief Allocate a single physical page
 */
uint64_t phys_alloc_page(void) {
    spinlock_acquire(&g_kernel_heap.lock);
    
    int page_idx = bitmap_find_free(g_phys_mem.bitmap, g_phys_mem.total_pages);
    if (page_idx < 0) {
        spinlock_release(&g_kernel_heap.lock);
        return 0;  /* Out of memory */
    }
    
    bitmap_set(g_phys_mem.bitmap, page_idx);
    g_phys_mem.used_pages++;
    g_phys_mem.free_pages--;
    
    spinlock_release(&g_kernel_heap.lock);
    
    return (uint64_t)page_idx * PAGE_SIZE;
}

/**
 * @brief Allocate multiple contiguous physical pages
 */
uint64_t phys_alloc_pages(size_t count) {
    spinlock_acquire(&g_kernel_heap.lock);
    
    /* Find 'count' consecutive free pages */
    size_t consecutive = 0;
    size_t start_idx = 0;
    
    for (size_t i = 0; i < g_phys_mem.total_pages && consecutive < count; i++) {
        if (!bitmap_test(g_phys_mem.bitmap, i)) {
            if (consecutive == 0) {
                start_idx = i;
            }
            consecutive++;
        } else {
            consecutive = 0;
        }
    }
    
    if (consecutive < count) {
        spinlock_release(&g_kernel_heap.lock);
        return 0;  /* Not enough contiguous pages */
    }
    
    /* Mark pages as used */
    for (size_t i = 0; i < count; i++) {
        bitmap_set(g_phys_mem.bitmap, start_idx + i);
    }
    
    g_phys_mem.used_pages += count;
    g_phys_mem.free_pages -= count;
    
    spinlock_release(&g_kernel_heap.lock);
    
    return (uint64_t)start_idx * PAGE_SIZE;
}

/**
 * @brief Free a physical page
 */
void phys_free_page(uint64_t addr) {
    if (addr == 0) return;
    
    spinlock_acquire(&g_kernel_heap.lock);
    
    size_t page_idx = addr / PAGE_SIZE;
    if (page_idx < g_phys_mem.total_pages && bitmap_test(g_phys_mem.bitmap, page_idx)) {
        bitmap_clear(g_phys_mem.bitmap, page_idx);
        g_phys_mem.used_pages--;
        g_phys_mem.free_pages++;
    }
    
    spinlock_release(&g_kernel_heap.lock);
}

/**
 * @brief Free multiple physical pages
 */
void phys_free_pages(uint64_t addr, size_t count) {
    if (addr == 0) return;
    
    spinlock_acquire(&g_kernel_heap.lock);
    
    size_t page_idx = addr / PAGE_SIZE;
    for (size_t i = 0; i < count; i++) {
        if (page_idx + i < g_phys_mem.total_pages && 
            bitmap_test(g_phys_mem.bitmap, page_idx + i)) {
            bitmap_clear(g_phys_mem.bitmap, page_idx + i);
            g_phys_mem.used_pages--;
            g_phys_mem.free_pages++;
        }
    }
    
    spinlock_release(&g_kernel_heap.lock);
}

/**
 * @brief Get number of free physical pages
 */
size_t phys_get_free_pages(void) {
    return g_phys_mem.free_pages;
}

/**
 * @brief Get total number of physical pages
 */
size_t phys_get_total_pages(void) {
    return g_phys_mem.total_pages;
}

/**
 * @brief Initialize kernel heap
 */
void kernel_heap_init(void) {
    g_kernel_heap.start = g_heap_buffer;
    g_kernel_heap.end = g_heap_buffer + HEAP_SIZE;
    g_kernel_heap.current = g_heap_buffer;
    g_kernel_heap.first_block = NULL;
    g_kernel_heap.total_size = HEAP_SIZE;
    g_kernel_heap.used_size = 0;
    g_kernel_heap.lock.locked = 0;
    
    terminal_println("[MEMORY] Kernel heap initialized");
    terminal_print("  Heap start: 0x");
    terminal_print_hex((uint64_t)g_kernel_heap.start);
    terminal_print("  Heap size: ");
    terminal_print_hex(HEAP_SIZE);
    terminal_println(" bytes");
}

/**
 * @brief Allocate memory from kernel heap
 */
void* kmalloc(size_t size) {
    if (size == 0) return NULL;
    
    spinlock_acquire(&g_kernel_heap.lock);
    
    /* Align size to 8 bytes */
    size = (size + 7) & ~7;
    
    /* Look for existing free block */
    heap_block_t* block = g_kernel_heap.first_block;
    while (block) {
        if (!(block->flags & MEM_USED) && block->size >= size + sizeof(heap_block_t)) {
            /* Found suitable free block */
            block->flags |= MEM_USED;
            block->magic = HEAP_BLOCK_MAGIC;
            g_kernel_heap.used_size += block->size;
            
            spinlock_release(&g_kernel_heap.lock);
            return (void*)((uint8_t*)block + sizeof(heap_block_t));
        }
        block = block->next;
    }
    
    /* Allocate new block at end of heap */
    if (g_kernel_heap.current + size + sizeof(heap_block_t) > g_kernel_heap.end) {
        spinlock_release(&g_kernel_heap.lock);
        return NULL;  /* Out of memory */
    }
    
    block = (heap_block_t*)g_kernel_heap.current;
    block->size = size + sizeof(heap_block_t);
    block->next = g_kernel_heap.first_block;
    block->prev = NULL;
    block->magic = HEAP_BLOCK_MAGIC;
    block->flags = MEM_USED | MEM_KERNEL;
    
    if (g_kernel_heap.first_block) {
        g_kernel_heap.first_block->prev = block;
    }
    g_kernel_heap.first_block = block;
    
    g_kernel_heap.current += block->size;
    g_kernel_heap.used_size += block->size;
    
    spinlock_release(&g_kernel_heap.lock);
    
    return (void*)((uint8_t*)block + sizeof(heap_block_t));
}

/**
 * @brief Allocate zero-initialized memory
 */
void* kcalloc(size_t nmemb, size_t size) {
    size_t total = nmemb * size;
    void* ptr = kmalloc(total);
    if (ptr) {
        for (size_t i = 0; i < total; i++) {
            ((uint8_t*)ptr)[i] = 0;
        }
    }
    return ptr;
}

/**
 * @brief Free memory block
 */
void kfree(void* ptr) {
    if (!ptr) return;
    
    spinlock_acquire(&g_kernel_heap.lock);
    
    heap_block_t* block = (heap_block_t*)((uint8_t*)ptr - sizeof(heap_block_t));
    
    if (block->magic == HEAP_BLOCK_MAGIC && (block->flags & MEM_USED)) {
        block->flags &= ~MEM_USED;
        g_kernel_heap.used_size -= block->size;
    }
    
    spinlock_release(&g_kernel_heap.lock);
}

/**
 * @brief Get heap statistics
 */
void kheap_stats(size_t* used, size_t* free) {
    spinlock_acquire(&g_kernel_heap.lock);
    *used = g_kernel_heap.used_size;
    *free = g_kernel_heap.total_size - g_kernel_heap.used_size;
    spinlock_release(&g_kernel_heap.lock);
}

#endif /* _COMOS_MEMORY_IMPLEMENTATION */
