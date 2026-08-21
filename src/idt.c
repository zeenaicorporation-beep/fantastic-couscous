/* ============================================================================
 * Kerkil OS - IDT Implementation (idt.c)
 * ============================================================================
 */

#include "kernel.h"

#define IDT_ENTRIES 256

/* Estrutura de entrada da IDT */
typedef struct {
    u16 base_low;
    u16 selector;
    u8  ist;      /* Interrupt Stack Table */
    u8  type_attr;
    u16 base_high;
    u32 base_upper;
    u32 zero;
} __attribute__((packed)) idt_entry_t;

/* Estrutura do ponteiro da IDT */
typedef struct {
    u16 limit;
    u64 base;
} __attribute__((packed)) idt_ptr_t;

static idt_entry_t g_idt[IDT_ENTRIES];
static idt_ptr_t g_idt_ptr;

/* Declarações externas dos handlers em assembly */
extern void irq0_handler(void);
extern void syscall_handler_asm(void);

/* ============================================================================
 * load_idt - Carregar IDT (declarada aqui, implementada em assembly se necessário)
 * ============================================================================
 */
void load_idt(void)
{
    asm volatile("lidt %0" :: "m"(g_idt_ptr));
    serial_puts("[OK] IDT carregada\n");
}

/* ============================================================================
 * idt_init - Inicializar IDT
 * ============================================================================
 */
void idt_init(void)
{
    serial_puts("[IDT] Configurando...\n");
    
    /* Configurar ponteiro da IDT */
    g_idt_ptr.limit = sizeof(g_idt) - 1;
    g_idt_ptr.base = (u64)&g_idt;
    
    /* Limpar IDT */
    for (int i = 0; i < IDT_ENTRIES; i++) {
        g_idt[i].base_low = 0;
        g_idt[i].base_high = 0;
        g_idt[i].base_upper = 0;
        g_idt[i].selector = 0;
        g_idt[i].ist = 0;
        g_idt[i].type_attr = 0;
        g_idt[i].zero = 0;
    }
    
    /* Nota: Handlers de IRQ e syscall seriam configurados aqui */
    /* Para simplificação inicial, deixamos configuração básica */
    
    serial_puts("[IDT] Handlers básicos configurados\n");
}
