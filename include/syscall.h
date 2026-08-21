/* ============================================================================
 * Kerkil OS - Syscall Header (syscall.h)
 * ============================================================================
 */

#ifndef _SYSCALL_H
#define _SYSCALL_H

#include "kernel.h"

/* Números das syscalls */
#define SYS_WRITE       0
#define SYS_READ        1
#define SYS_SLEEP       2
#define SYS_GETPID      3
#define SYS_YIELD       4
#define SYS_EXIT        5

/* Inicializar sistema de syscalls */
void syscall_init(void);

/* Handler de syscall (chamado da IDT) */
void syscall_handler(void);

#endif /* _SYSCALL_H */
