/* ============================================================================
 * Kerkil OS - Scheduler Header (scheduler.h)
 * ============================================================================
 * Interface para o scheduler de multitarefa preemptiva
 * ============================================================================
 */

#ifndef _SCHEDULER_H
#define _SCHEDULER_H

#include "kernel.h"

/* ============================================================================
 * Constantes do scheduler
 * ============================================================================
 */

#define MAX_TASKS       64              /* Número máximo de tarefas */
#define TASK_STACK_SIZE 16384           /* 16KB por stack */
#define TIME_SLICE      10              /* Time slice em ms (10ms = 100Hz efetivo) */

/* ============================================================================
 * Estados da tarefa
 * ============================================================================
 */

typedef enum {
    TASK_FREE = 0,      /* Slot livre */
    TASK_READY,         /* Pronta para executar */
    TASK_RUNNING,       /* Executando atualmente */
    TASK_BLOCKED,       /* Bloqueada (esperando I/O, sleep, etc) */
    TASK_ZOMBIE         /* Terminou, aguardando cleanup */
} task_state_t;

/* ============================================================================
 * Task Control Block (TCB)
 * ============================================================================
 */

typedef struct {
    u32     id;                 /* ID único da tarefa */
    task_state_t state;         /* Estado atual */
    
    /* Contexto da CPU salvo */
    u64     rip;                /* Instruction pointer */
    u64     rsp;                /* Stack pointer */
    u64     rbp;                /* Base pointer */
    u64     rax, rbx, rcx, rdx; /* Registradores gerais */
    u64     rsi, rdi;
    u64     r8, r9, r10, r11;
    u64     r12, r13, r14, r15;
    u64     rflags;             /* Flags */
    u64     cr3;                /* Page table base */
    
    /* Stack da tarefa */
    void*   stack_bottom;       /* Base da stack (alocada) */
    void*   stack_top;          /* Topo da stack (cresce para baixo) */
    
    /* Informações adicionais */
    u32     priority;           /* Prioridade (0 = mais alta) */
    u32     time_remaining;     /* Tempo restante no time slice */
    u32     sleep_until;        /* Tick até despertar (se bloqueada) */
    
    /* PID do pai */
    u32     parent_pid;
    
    /* Nome da tarefa (debug) */
    char    name[32];
    
} tcb_t;

/* ============================================================================
 * Declarações de funções
 * ============================================================================
 */

/* Inicializar o scheduler */
void scheduler_init(void);

/* Criar nova tarefa */
s32 create_task(const char* name, void (*entry)(void*), void* arg, u32 priority);

/* Matar tarefa */
void kill_task(u32 pid);

/* Yield - voluntariamente ceder CPU */
void yield(void);

/* Sleep - bloquear tarefa por ticks milissegundos */
void sleep(u32 ticks);

/* Obter PID da tarefa atual */
u32 getpid(void);

/* Obter ponteiro para TCB da tarefa atual */
tcb_t* get_current_task(void);

/* Função de timer tick (chamada pelo handler do PIT) */
void scheduler_tick(void);

/* Switch de contexto (implementado em assembly) */
void switch_context(tcb_t* from, tcb_t* to);

#endif /* _SCHEDULER_H */
