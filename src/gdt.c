/* ============================================================================
 * Kerkil OS - GDT Implementation (gdt.c)
 * ============================================================================
 */

#include "kernel.h"

/* Estrutura de entrada da GDT (16 bytes) */
typedef struct {
    u16 limit_low;
    u16 base_low;
    u8  base_middle;
    u8  access;
    u8  granularity;
    u8  base_high;
} __attribute__((packed)) gdt_entry_t;

/* Estrutura do ponteiro da GDT */
typedef struct {
    u16 limit;
    u64 base;
} __attribute__((packed)) gdt_ptr_t;

/* GDT com entradas para kernel code/data e user code/data */
static gdt_entry_t g_gdt[5];
static gdt_ptr_t g_gdt_ptr;

/* Declaração externa para a GDT do bootloader */
extern void gdt64(void);

/* ============================================================================
 * gdt_init - Inicializar GDT para modo longo
 * ============================================================================
 */
void gdt_init(void)
{
    serial_puts("[GDT] Configurando...\n");
    
    /* Usar a GDT já definida no bootloader */
    /* Esta função é apenas placeholder para compatibilidade */
    
    serial_puts("[OK] GDT configurado\n");
}
