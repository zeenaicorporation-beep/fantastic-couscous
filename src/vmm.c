/* ============================================================================
 * Kerkil OS - Virtual Memory Manager (vmm.c)
 * ============================================================================
 */

#include "kernel.h"

/* ============================================================================
 * vmm_init - Inicializar gerenciador de memória virtual
 * ============================================================================
 */
void vmm_init(void)
{
    serial_puts("[VMM] Inicializando...\n");
    
    /* 
     * A paginação já foi configurada no bootloader.
     * Para uma implementação completa, aqui criaríamos:
     * - PML4 para cada processo
     * - Funções de map/unmap
     * - TLB flush
     */
    
    serial_puts("[OK] VMM inicializado\n");
}

/* ============================================================================
 * vmm_map_page - Mapear página virtual para física
 * ============================================================================
 */
void vmm_map_page(u64 virt, u64 phys, u64 flags)
{
    /* Implementação futura */
    (void)virt;
    (void)phys;
    (void)flags;
}

/* ============================================================================
 * vmm_unmap_page - Desmapear página virtual
 * ============================================================================
 */
void vmm_unmap_page(u64 virt)
{
    /* Implementação futura */
    (void)virt;
}

/* ============================================================================
 * vmm_switch_pml4 - Trocar espaço de endereçamento
 * ============================================================================
 */
void vmm_switch_pml4(u64 pml4_addr)
{
    asm volatile("mov %0, %%cr3" :: "r"(pml4_addr) : "memory");
}
