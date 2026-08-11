/*
 * ZYOS Process Scheduler
 * Multi-threaded Process Management System
 */

#include "core/types.h"
#include "process/scheduler.h"

#define MAX_PROCESSES       4096
#define MAX_THREADS         16384
#define TIME_SLICE_MS       10

typedef struct process {
    u32 pid;
    u32 ppid;
    process_state_t state;
    char name[256];
    u32 priority;
    u64 start_time;
    u64 cpu_time;
    memory_region_t* memory;
    struct process* next;
} process_t;

typedef struct thread {
    u32 tid;
    u32 pid;
    process_state_t state;
    u32 priority;
    registers_t regs;
    u32 stack_ptr;
    struct thread* next;
} thread_t;

static process_t* process_table[MAX_PROCESSES];
static thread_t* thread_queue = NULL;
static u32 current_pid = 0;
static u32 current_tid = 0;
static process_t* current_process = NULL;

void scheduler_init(void) {
    log_info("Initializing process scheduler...");
    
    // Initialize process table
    for (u32 i = 0; i < MAX_PROCESSES; i++) {
        process_table[i] = NULL;
    }
    
    // Create idle process
    create_idle_process();
    
    log_info("Scheduler initialized");
}

u32 process_create(const char* name, u32 priority) {
    if (current_pid >= MAX_PROCESSES) {
        return ERROR_NO_MEMORY;
    }
    
    process_t* proc = kmalloc(sizeof(process_t));
    if (!proc) {
        return ERROR_NO_MEMORY;
    }
    
    proc->pid = ++current_pid;
    proc->ppid = current_process ? current_process->pid : 0;
    proc->state = PROCESS_READY;
    strncpy(proc->name, name, 255);
    proc->priority = priority;
    proc->start_time = get_system_time();
    proc->cpu_time = 0;
    proc->next = NULL;
    
    process_table[proc->pid] = proc;
    
    log_debug("Created process %s (PID: %d)", name, proc->pid);
    
    return proc->pid;
}

void process_destroy(u32 pid) {
    if (pid == 0 || pid >= MAX_PROCESSES) return;
    if (!process_table[pid]) return;
    
    process_t* proc = process_table[pid];
    proc->state = PROCESS_DEAD;
    
    // Free resources
    free_process_memory(proc);
    kfree(proc);
    process_table[pid] = NULL;
    
    log_debug("Destroyed process PID: %d", pid);
}

void scheduler_tick(void) {
    static u32 tick_count = 0;
    tick_count++;
    
    // Update current process CPU time
    if (current_process) {
        current_process->cpu_time += TIME_SLICE_MS;
    }
    
    // Schedule next process
    schedule_next();
}

void schedule_next(void) {
    thread_t* next_thread = get_next_thread();
    
    if (next_thread) {
        switch_context(&current_process->regs, &next_thread->regs);
    }
}

thread_t* get_next_thread(void) {
    // Round-robin scheduling
    if (!thread_queue) return NULL;
    
    thread_t* current = thread_queue;
    thread_t* next = current->next;
    
    while (next && next->state != PROCESS_READY) {
        next = next->next;
        if (next == current) return NULL;
    }
    
    return next;
}

void process_block(u32 pid) {
    if (process_table[pid]) {
        process_table[pid]->state = PROCESS_BLOCKED;
    }
}

void process_unblock(u32 pid) {
    if (process_table[pid]) {
        process_table[pid]->state = PROCESS_READY;
    }
}

u32 process_get_current_pid(void) {
    return current_process ? current_process->pid : 0;
}

process_t* process_get_by_pid(u32 pid) {
    if (pid == 0 || pid >= MAX_PROCESSES) return NULL;
    return process_table[pid];
}
