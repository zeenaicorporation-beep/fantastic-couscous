/* ============================================================================
 * Kerkil OS - Kernel Main (kernel.c)
 * ============================================================================
 * Ponto de entrada principal do kernel em C
 * ============================================================================
 */

#include "kernel.h"
#include "vesa.h"
#include "serial.h"
#include "keyboard.h"
#include "scheduler.h"
#include "syscall.h"

/* Framebuffer global */
struct framebuffer g_fb = {0};

/* Variáveis do Multiboot */
static u32 g_multiboot_magic = 0;
static void* g_multiboot_info = NULL;

/* ============================================================================
 * panic - Imprime mensagem de erro fatal e para o sistema
 * ============================================================================
 */
void panic(const char* msg)
{
    /* Desabilitar interrupções */
    asm volatile("cli");
    
    /* Limpar tela com vermelho */
    vesa_fillrect(0, 0, g_fb.width, g_fb.height, COLOR_RED);
    
    /* Imprimir mensagem de erro */
    if (msg) {
        vesa_puts(100, 300, "PANIC: ", COLOR_WHITE);
        vesa_puts(180, 300, msg, COLOR_WHITE);
    } else {
        vesa_puts(100, 300, "PANIC: Unknown error", COLOR_WHITE);
    }
    
    /* Imprimir via serial para debug */
    serial_puts("\n*** KERNEL PANIC ***\n");
    if (msg) {
        serial_puts(msg);
        serial_puts("\n");
    }
    
    /* Loop infinito */
    while (1) {
        asm volatile("hlt");
    }
}

/* ============================================================================
 * kprintf - Print simples para serial (debug)
 * ============================================================================
 */
void kprintf(const char* fmt, ...)
{
    /* Implementação simplificada - apenas imprime string */
    serial_puts(fmt);
}

/* ============================================================================
 * parse_multiboot - Extrai informações da estrutura Multiboot2
 * ============================================================================
 */
static void parse_multiboot(void)
{
    u8* info = (u8*)g_multiboot_info;
    u32 total_size = *(u32*)(info);
    u8* tag = info + 8;  /* Pular header */
    
    while (tag < info + total_size) {
        u32 type = *(u32*)tag;
        u32 size = *(u32*)(tag + 4);
        
        /* Tag tipo 5 =Framebuffer */
        if (type == 5 && size >= 32) {
            g_fb.base   = (void*)(*(u64*)(tag + 8));
            g_fb.pitch  = *(u32*)(tag + 16);
            g_fb.width  = *(u32*)(tag + 20);
            g_fb.height = *(u32*)(tag + 24);
            g_fb.bpp    = *(u8*)(tag + 28);
            
            serial_puts("[OK] Framebuffer encontrado: ");
            break;
        }
        
        /* Próxima tag (alinhada a 8 bytes) */
        tag += ((size + 7) / 8) * 8;
    }
}

/* ============================================================================
 * kernel_main - Função principal do kernel
 * ============================================================================
 */
void kernel_main(u32 magic, void* mboot_info)
{
    /* Salvar informações do Multiboot */
    g_multiboot_magic = magic;
    g_multiboot_info = mboot_info;
    
    /* Inicializar serial para debug */
    serial_init();
    serial_puts("\n========================================\n");
    serial_puts("   Kerkil OS - Booting...\n");
    serial_puts("========================================\n");
    
    /* Verificar magic number do Multiboot */
    if (magic != 0xE85250D6) {
        serial_puts("[ERRO] Magic number invalido!\n");
        panic("Multiboot magic number invalid");
    }
    serial_puts("[OK] Multiboot magic number valido\n");
    
    /* Parsear estrutura Multiboot para obter framebuffer */
    parse_multiboot();
    
    if (!g_fb.base) {
        serial_puts("[ERRO] Framebuffer nao encontrado!\n");
        panic("No framebuffer found");
    }
    
    serial_puts("[OK] Framebuffer configurado\n");
    serial_puts("     Resolucao: ");
    /* Nota: kprintf completo será implementado depois */
    
    /* Inicializar VESA */
    vesa_init(g_fb.base, g_fb.width, g_fb.height, g_fb.pitch, g_fb.bpp);
    serial_puts("[OK] VESA inicializado\n");
    
    /* Limpar tela com cor de fundo */
    vesa_fillrect(0, 0, g_fb.width, g_fb.height, COLOR_DARK_GRAY);
    
    /* Mensagem de boas-vindas */
    vesa_puts(50, 50, "Bem-vindo ao Kerkil OS!", COLOR_WHITE);
    vesa_puts(50, 80, "Sistema operacional 64-bit", COLOR_LIGHT_BLUE);
    vesa_puts(50, 110, "Pressione uma tecla...", COLOR_YELLOW);
    
    /* Inicializar teclado */
    keyboard_init();
    serial_puts("[OK] Teclado inicializado\n");
    
    /* Inicializar syscalls */
    syscall_init();
    serial_puts("[OK] Syscalls inicializadas\n");
    
    /* Criar task inicial (shell) */
    serial_puts("[OK] Scheduler pronto\n");
    
    serial_puts("\n*** Kerkil OS inicializado com sucesso! ***\n");
    
    /* Loop principal do kernel */
    while (1) {
        /* O scheduler assume daqui */
        asm volatile("hlt");
    }
}
