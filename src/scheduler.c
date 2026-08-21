/* ============================================================================
 * Kerkil OS - Scheduler Implementation (scheduler.c)
 * ============================================================================
 * Scheduler de multitarefa preemptiva com round-robin
 * ============================================================================
 */

#include "scheduler.h"
#include "kernel.h"

/* ============================================================================
 * Variáveis globais do scheduler
 * ============================================================================
 */

static tcb_t g_tasks[MAX_TASKS];        /* Tabela de tarefas */
static u32 g_current_task_id = 0;       /* ID da tarefa atual */
static u32 g_next_pid = 1;              /* Próximo PID disponível */
static u32 g_tick_count = 0;            /* Contador de ticks */
static bool g_scheduler_ready = false;  /* Scheduler inicializado? */

/* Tarefa idle (executa quando não há nada para fazer) */
static void idle_task_entry(void* arg)
{
    (void)arg;
    while (1) {
        asm volatile("hlt");
    }
}

/* ============================================================================
 * scheduler_init - Inicializar o scheduler
 * ============================================================================
 */
void scheduler_init(void)
{
    serial_puts("[Scheduler] Inicializando...\n");
    
    /* Limpar tabela de tarefas */
    for (u32 i = 0; i < MAX_TASKS; i++) {
        g_tasks[i].state = TASK_FREE;
    }
    
    /* Criar tarefa idle (PID 0) */
    s32 idle_pid = create_task("idle", idle_task_entry, NULL, 255);
    if (idle_pid < 0) {
        serial_puts("[ERRO] Falha ao criar tarefa idle!\n");
        return;
    }
    
    g_scheduler_ready = true;
    serial_puts("[OK] Scheduler inicializado\n");
}

/* ============================================================================
 * get_free_tcb - Obter slot livre na tabela de tarefas
 * ============================================================================
 */
static tcb_t* get_free_tcb(void)
{
    for (u32 i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i].state == TASK_FREE) {
            return &g_tasks[i];
        }
    }
    return NULL;
}

/* ============================================================================
 * create_task - Criar nova tarefa
 * ============================================================================
 */
s32 create_task(const char* name, void (*entry)(void*), void* arg, u32 priority)
{
    if (!entry) {
        return -1;
    }
    
    /* Obter TCB livre */
    tcb_t* task = get_free_tcb();
    if (!task) {
        serial_puts("[ERRO] Sem slots de tarefa livres!\n");
        return -1;
    }
    
    /* Alocar stack para a tarefa */
    /* Nota: Em implementação real, usar kmalloc */
    /* Por enquanto, usamos memória estática ou alocamos manualmente */
    static u8 task_stacks[MAX_TASKS][TASK_STACK_SIZE] __attribute__((aligned(16)));
    static u32 stack_index = 0;
    
    if (stack_index >= MAX_TASKS) {
        serial_puts("[ERRO] Sem stacks disponíveis!\n");
        return -1;
    }
    
    u32 idx = stack_index++;
    task->stack_bottom = task_stacks[idx];
    task->stack_top = (u8*)task_stacks[idx] + TASK_STACK_SIZE;
    
    /* Inicializar TCB */
    task->id = g_next_pid++;
    task->state = TASK_READY;
    task->priority = priority;
    task->time_remaining = TIME_SLICE;
    task->sleep_until = 0;
    task->parent_pid = g_current_task_id;
    task->cr3 = 0;  /* Kernel space - mesma page table */
    
    /* Copiar nome */
    if (name) {
        size_t len = strlen(name);
        if (len > 31) len = 31;
        for (size_t i = 0; i < len; i++) {
            task->name[i] = name[i];
        }
        task->name[len] = '\0';
    } else {
        task->name[0] = '?';
        task->name[1] = '\0';
    }
    
    /* Configurar contexto inicial */
    /* A stack cresce para baixo em x86-64 */
    u64* stack = (u64*)task->stack_top;
    
    /* Empilhar argumentos e estado inicial */
    /* O switch_context espera este layout na stack */
    
    /* Argumento para a função entry */
    stack--;          // rdi (primeiro argumento)
    *stack = (u64)arg;
    
    /* Return address falso (nunca retorna) */
    stack--;
    *stack = 0;
    
    /* Salvamento inicial dos registradores (tudo zero exceto flags) */
    task->rip = (u64)entry;
    task->rsp = (u64)stack;
    task->rbp = 0;
    task->rax = 0;
    task->rbx = 0;
    task->rcx = 0;
    task->rdx = 0;
    task->rsi = 0;
    task->rdi = (u64)arg;
    task->r8 = 0;
    task->r9 = 0;
    task->r10 = 0;
    task->r11 = 0;
    task->r12 = 0;
    task->r13 = 0;
    task->r14 = 0;
    task->r15 = 0;
    task->rflags = 0x202;  /* IF flag set */
    
    serial_puts("[Scheduler] Tarefa criada: ");
    serial_puts(task->name);
    serial_puts(" (PID: ");
    /* Imprimir PID seria útil aqui */
    serial_puts(")\n");
    
    return task->id;
}

/* ============================================================================
 * kill_task - Matar tarefa
 * ============================================================================
 */
void kill_task(u32 pid)
{
    if (pid == 0 || pid >= g_next_pid) {
        return;
    }
    
    /* Encontrar tarefa */
    for (u32 i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i].id == pid && g_tasks[i].state != TASK_FREE) {
            g_tasks[i].state = TASK_ZOMBIE;
            /* Liberação de recursos seria feita aqui */
            return;
        }
    }
}

/* ============================================================================
 * get_current_task - Obter TCB da tarefa atual
 * ============================================================================
 */
tcb_t* get_current_task(void)
{
    if (!g_scheduler_ready) {
        return NULL;
    }
    
    for (u32 i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i].state == TASK_RUNNING) {
            return &g_tasks[i];
        }
    }
    
    return NULL;
}

/* ============================================================================
 * getpid - Obter PID da tarefa atual
 * ============================================================================
 */
u32 getpid(void)
{
    tcb_t* current = get_current_task();
    if (current) {
        return current->id;
    }
    return 0;
}

/* ============================================================================
 * find_next_task - Encontrar próxima tarefa pronta (round-robin)
 * ============================================================================
 */
static tcb_t* find_next_task(tcb_t* current)
{
    u32 start = current ? (current - g_tasks) : 0;
    
    /* Procurar próxima tarefa READY */
    for (u32 i = 1; i < MAX_TASKS; i++) {
        u32 idx = (start + i) % MAX_TASKS;
        if (g_tasks[idx].state == TASK_READY) {
            return &g_tasks[idx];
        }
    }
    
    /* Se não encontrou, retornar idle */
    for (u32 i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i].id == 0 && g_tasks[i].state == TASK_READY) {
            return &g_tasks[i];
        }
    }
    
    return current;
}

/* ============================================================================
 * scheduler_tick - Chamado a cada tick do timer (PIT)
 * ============================================================================
 */
void scheduler_tick(void)
{
    if (!g_scheduler_ready) {
        return;
    }
    
    g_tick_count++;
    
    tcb_t* current = get_current_task();
    if (!current) {
        return;
    }
    
    /* Decrementar time slice */
    if (current->time_remaining > 0) {
        current->time_remaining--;
    }
    
    /* Verificar tarefas bloqueadas por sleep */
    for (u32 i = 0; i < MAX_TASKS; i++) {
        if (g_tasks[i].state == TASK_BLOCKED) {
            if (g_tick_count >= g_tasks[i].sleep_until) {
                g_tasks[i].state = TASK_READY;
                g_tasks[i].time_remaining = TIME_SLICE;
            }
        }
    }
    
    /* Verificar se deve fazer preempt */
    if (current->time_remaining == 0) {
        /* Encontrar próxima tarefa */
        tcb_t* next = find_next_task(current);
        
        if (next && next != current) {
            /* Mudar estados */
            current->state = TASK_READY;
            current->time_remaining = TIME_SLICE;
            next->state = TASK_RUNNING;
            
            /* Fazer switch de contexto */
            switch_context(current, next);
        }
    }
}

/* ============================================================================
 * yield - Ceder CPU voluntariamente
 * ============================================================================
 */
void yield(void)
{
    if (!g_scheduler_ready) {
        return;
    }
    
    tcb_t* current = get_current_task();
    if (!current) {
        return;
    }
    
    /* Encontrar próxima tarefa */
    tcb_t* next = find_next_task(current);
    
    if (next && next != current) {
        current->state = TASK_READY;
        current->time_remaining = TIME_SLICE;
        next->state = TASK_RUNNING;
        
        switch_context(current, next);
    }
}

/* ============================================================================
 * sleep - Bloquear tarefa por um período
 * ============================================================================
 */
void sleep(u32 ms)
{
    if (!g_scheduler_ready) {
        /* Busy wait se scheduler não estiver pronto */
        /* Implementação simplificada - assume 1ms por tick */
        volatile u32 delay = ms * 100000;
        while (delay--) {
            asm volatile("nop");
        }
        return;
    }
    
    tcb_t* current = get_current_task();
    if (!current) {
        return;
    }
    
    /* Calcular tick de despertar (assume 1ms por tick do PIT a 1000Hz) */
    current->sleep_until = g_tick_count + ms;
    current->state = TASK_BLOCKED;
    
    /* Encontrar próxima tarefa */
    tcb_t* next = find_next_task(current);
    
    if (next && next != current) {
        next->state = TASK_RUNNING;
        switch_context(current, next);
    }
}
