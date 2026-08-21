/* ============================================================================
 * Kerkil OS - Syscall Implementation (syscall.c)
 * ============================================================================
 */

#include "syscall.h"
#include "scheduler.h"
#include "vesa.h"
#include "keyboard.h"

/* ============================================================================
 * syscall_handler - Handler principal de syscalls
 * Called via int 0x80, syscall number in RAX
 * ============================================================================
 */
void syscall_handler(u64 rax, u64 rdi, u64 rsi, u64 rdx)
{
    switch (rax) {
        case SYS_WRITE: {
            /* write(fd, buf, len) - para agora apenas imprime no framebuffer */
            const char* str = (const char*)rdi;
            u32 x = (u32)rsi;
            u32 y = (u32)rdx;
            if (str) {
                vesa_puts(x, y, str, COLOR_WHITE);
            }
            break;
        }
        
        case SYS_READ: {
            /* read(fd, buf, len) - lê do teclado */
            /* Implementação simplificada */
            break;
        }
        
        case SYS_SLEEP: {
            /* sleep(ms) */
            sleep((u32)rdi);
            break;
        }
        
        case SYS_GETPID: {
            /* getpid() - retorna no RAX */
            /* O caller já sabe o valor */
            break;
        }
        
        case SYS_YIELD: {
            /* yield() */
            yield();
            break;
        }
        
        case SYS_EXIT: {
            /* exit(status) */
            kill_task(getpid());
            break;
        }
        
        default:
            serial_puts("[Syscall] Numero invalido: ");
            break;
    }
}

/* ============================================================================
 * syscall_init - Inicializar sistema de syscalls
 * ============================================================================
 */
void syscall_init(void)
{
    serial_puts("[OK] Syscalls inicializadas\n");
}
