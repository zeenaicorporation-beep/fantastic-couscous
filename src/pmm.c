/* ============================================================================
 * Kerkil OS - Physical Memory Manager (pmm.c)
 * ============================================================================
 */

#include "kernel.h"

#define PMM_BITMAP_SIZE 8192  /* Gerencia até 8192 * 4096 = 32MB */
#define BLOCK_SIZE 4096

static u8 g_pmm_bitmap[PMM_BITMAP_SIZE];
static u32 g_total_blocks = 0;
static u32 g_used_blocks = 0;

/* ============================================================================
 * pmm_init - Inicializar gerenciador de memória física
 * ============================================================================
 */
void pmm_init(void)
{
    serial_puts("[PMM] Inicializando...\n");
    
    /* Limpar bitmap */
    for (u32 i = 0; i < PMM_BITMAP_SIZE; i++) {
        g_pmm_bitmap[i] = 0;
    }
    
    /* Assumir 64MB de RAM para começar */
    g_total_blocks = (64 * 1024 * 1024) / BLOCK_SIZE;
    g_used_blocks = 0;
    
    serial_puts("[OK] PMM inicializado\n");
}

/* ============================================================================
 * pmm_alloc_block - Alocar bloco físico
 * ============================================================================
 */
void* pmm_alloc_block(void)
{
    if (g_used_blocks >= g_total_blocks) {
        return NULL;
    }
    
    for (u32 i = 0; i < PMM_BITMAP_SIZE * 8; i++) {
        if (!(g_pmm_bitmap[i / 8] & (1 << (i % 8)))) {
            g_pmm_bitmap[i / 8] |= (1 << (i % 8));
            g_used_blocks++;
            return (void*)(i * BLOCK_SIZE);
        }
    }
    
    return NULL;
}

/* ============================================================================
 * pmm_free_block - Liberar bloco físico
 * ============================================================================
 */
void pmm_free_block(void* block)
{
    u32 addr = (u32)block;
    u32 index = addr / BLOCK_SIZE;
    
    if (index < PMM_BITMAP_SIZE * 8) {
        g_pmm_bitmap[index / 8] &= ~(1 << (index % 8));
        g_used_blocks--;
    }
}
