/**
 * ============================================================================
 * ComOS Scheduler
 * kernel/scheduler.h
 * 
 * Escalonador de processos com suporte a prioridades e multitarefa preemptiva
 * 
 * Autor: ComOS Development Team
 * Licença: Proprietary
 * ============================================================================
 */

#ifndef _COMOS_KERNEL_SCHEDULER_H
#define _COMOS_KERNEL_SCHEDULER_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================================
 * Constants
 * ============================================================================ */

#define MAX_PROCESSES       256
#define MAX_THREADS         1024
#define KERNEL_STACK_SIZE   (16 * 1024)  /* 16 KB kernel stack */
#define USER_STACK_SIZE     (8 * 1024 * 1024)  /* 8 MB user stack */
#define PROCESS_NAME_LEN    64
#define MAX_OPEN_FILES      256

/* Process states */
#define PROC_UNUSED         0
#define PROC_READY          1
#define PROC_RUNNING        2
#define PROC_BLOCKED        3
#define PROC_ZOMBIE         4
#define PROC_DEAD           5

/* Thread states */
#define THREAD_UNUSED       0
#define THREAD_READY        1
#define THREAD_RUNNING      2
#define THREAD_BLOCKED      3
#define THREAD_SLEEPING     4

/* Priority levels (0 = highest, 9 = lowest) */
#define PRIORITY_REALTIME   0
#define PRIORITY_HIGH       1
#define PRIORITY_ABOVE_NORM 2
#define PRIORITY_NORMAL     3
#define PRIORITY_BELOW_NORM 4
#define PRIORITY_LOW        5
#define PRIORITY_IDLE       6

/* Process flags */
#define PROC_FLAG_KERNEL    0x01
#define PROC_FLAG_USER      0x02
#define PROC_FLAG_MULTI     0x04  /* Multi-threaded */

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief CPU Register State (saved during context switch)
 */
typedef struct {
    /* General purpose registers */
    uint64_t rax;
    uint64_t rbx;
    uint64_t rcx;
    uint64_t rdx;
    uint64_t rsi;
    uint64_t rdi;
    uint64_t rbp;
    uint64_t r8;
    uint64_t r9;
    uint64_t r10;
    uint64_t r11;
    uint64_t r12;
    uint64_t r13;
    uint64_t r14;
    uint64_t r15;
    
    /* Instruction pointer and flags */
    uint64_t rip;
    uint64_t rflags;
    
    /* Stack pointer */
    uint64_t rsp;
    
    /* Segment selectors */
    uint64_t cs;
    uint64_t ss;
    
    /* Floating point state (FPU/SSE) */
    uint8_t  fxsave[512] __attribute__((aligned(16)));
} cpu_state_t;

/**
 * @brief File descriptor
 */
typedef struct {
    int fd;                     /* File descriptor number */
    void* file;                 /* Pointer to file structure */
    int flags;                  /* Open flags */
} file_descriptor_t;

/**
 * @brief Process Control Block
 */
typedef struct process {
    int pid;                        /* Process ID */
    int ppid;                       /* Parent Process ID */
    char name[PROCESS_NAME_LEN];    /* Process name */
    
    int state;                      /* Process state */
    int priority;                   /* Priority level */
    int nice;                       /* Nice value (-20 to +20) */
    
    uint64_t flags;                 /* Process flags */
    
    /* Memory management */
    void* page_directory;           /* Page directory base */
    uint64_t cr3;                   /* CR3 register value */
    void* heap_start;               /* Heap start address */
    void* heap_end;                 /* Heap end address */
    
    /* Execution context */
    cpu_state_t context;            /* Saved CPU state */
    void* kernel_stack;             /* Kernel stack base */
    void* kernel_stack_top;         /* Kernel stack top */
    void* user_stack;               /* User stack base */
    void* user_stack_top;           /* User stack top */
    
    /* Timing */
    uint64_t start_time;            /* Start time (ticks) */
    uint64_t cpu_time;              /* CPU time used (ticks) */
    uint64_t sleep_until;           /* Wake up time (if sleeping) */
    
    /* Resource usage */
    int exit_code;                  /* Exit code */
    int ref_count;                  /* Reference count */
    
    /* Open files */
    file_descriptor_t files[MAX_OPEN_FILES];
    
    /* Working directory */
    char cwd[256];                  /* Current working directory */
    
    /* User/Group IDs */
    int uid;                        /* User ID */
    int gid;                        /* Group ID */
    int euid;                       /* Effective UID */
    int egid;                       /* Effective GID */
    
    /* Links */
    struct process* next;           /* Next in list */
    struct process* prev;           /* Previous in list */
    struct process* children;       /* Child processes */
    struct process* parent;         /* Parent process */
} process_t;

/**
 * @brief Thread Control Block
 */
typedef struct thread {
    int tid;                        /* Thread ID */
    int pid;                        /* Owner Process ID */
    char name[PROCESS_NAME_LEN];    /* Thread name */
    
    int state;                      /* Thread state */
    int priority;                   /* Priority */
    
    cpu_state_t context;            /* Saved CPU state */
    void* stack_base;               /* Stack base */
    void* stack_top;                /* Stack top */
    
    uint64_t sleep_until;           /* Wake up time */
    
    struct thread* next;            /* Next in list */
    struct thread* prev;            /* Previous in list */
} thread_t;

/**
 * @brief Runqueue for priority-based scheduling
 */
typedef struct {
    thread_t* head;                 /* Head of queue */
    thread_t* tail;                 /* Tail of queue */
    size_t count;                   /* Number of threads in queue */
} runqueue_t;

/**
 * @brief Scheduler statistics
 */
typedef struct {
    uint64_t total_processes;       /* Total processes created */
    uint64_t total_threads;         /* Total threads created */
    uint64_t context_switches;      /* Context switches */
    uint64_t interrupts;            /* Timer interrupts */
    uint64_t syscalls;              /* System calls */
} scheduler_stats_t;

/* ============================================================================
 * Global Variables
 * ============================================================================ */

extern process_t* g_current_process;
extern thread_t* g_current_thread;
extern scheduler_stats_t g_scheduler_stats;

/* ============================================================================
 * Function Prototypes - Process Management
 * ============================================================================ */

/**
 * @brief Initialize scheduler
 */
void scheduler_init(void);

/**
 * @brief Create a new process
 * @param name Process name
 * @param entry Entry point function
 * @param argc Argument count
 * @param argv Arguments
 * @return Process ID, or -1 on error
 */
int process_create(const char* name, void (*entry)(void), int argc, char** argv);

/**
 * @brief Create a kernel process
 * @param name Process name
 * @param entry Entry point
 * @return Process ID, or -1 on error
 */
int process_create_kernel(const char* name, void (*entry)(void));

/**
 * @brief Destroy a process
 * @param pid Process ID
 * @return 0 on success, -1 on error
 */
int process_destroy(int pid);

/**
 * @brief Get process by PID
 * @param pid Process ID
 * @return Pointer to process, or NULL if not found
 */
process_t* process_get(int pid);

/**
 * @brief Switch to another process
 * @param proc Process to switch to
 */
void process_switch(process_t* proc);

/**
 * @brief Yield CPU to another process
 */
void process_yield(void);

/**
 * @brief Block current process
 */
void process_block(void);

/**
 * @brief Unblock a process
 * @param pid Process ID
 */
void process_unblock(int pid);

/**
 * @brief Sleep for specified ticks
 * @param ticks Number of timer ticks
 */
void process_sleep(uint64_t ticks);

/**
 * @brief Wait for child process to exit
 * @param pid Process ID to wait for (-1 for any)
 * @param status Output: exit status
 * @return PID of exited process, or -1 on error
 */
int process_wait(int pid, int* status);

/**
 * @brief Exit current process
 * @param status Exit status
 */
void process_exit(int status);

/* ============================================================================
 * Function Prototypes - Thread Management
 * ============================================================================ */

/**
 * @brief Create a new thread
 * @param pid Owner process ID
 * @param entry Entry point
 * @param arg Argument to pass
 * @return Thread ID, or -1 on error
 */
int thread_create(int pid, void (*entry)(void*), void* arg);

/**
 * @brief Destroy a thread
 * @param tid Thread ID
 * @return 0 on success, -1 on error
 */
int thread_destroy(int tid);

/**
 * @brief Get thread by TID
 * @param tid Thread ID
 * @return Pointer to thread, or NULL if not found
 */
thread_t* thread_get(int tid);

/**
 * @brief Yield CPU to another thread
 */
void thread_yield(void);

/**
 * @brief Block current thread
 */
void thread_block(void);

/**
 * @brief Sleep for specified ticks
 * @param ticks Number of timer ticks
 */
void thread_sleep(uint64_t ticks);

/* ============================================================================
 * Function Prototypes - Scheduling
 * ============================================================================ */

/**
 * @brief Timer tick handler (called from interrupt)
 */
void scheduler_tick(void);

/**
 * @brief Perform context switch
 * @param old_state Old CPU state
 * @param new_state New CPU state
 */
void context_switch(cpu_state_t* old_state, cpu_state_t* new_state);

/**
 * @brief Add thread to runqueue
 * @param thread Thread to add
 */
void runqueue_add(thread_t* thread);

/**
 * @brief Remove thread from runqueue
 * @param thread Thread to remove
 */
void runqueue_remove(thread_t* thread);

/**
 * @brief Get next thread to run
 * @return Next thread, or NULL if none
 */
thread_t* runqueue_next(void);

/**
 * @brief Set process priority
 * @param pid Process ID
 * @param priority New priority
 * @return 0 on success, -1 on error
 */
int process_set_priority(int pid, int priority);

/**
 * @brief Get process priority
 * @param pid Process ID
 * @return Priority, or -1 on error
 */
int process_get_priority(int pid);

/**
 * @brief List all processes
 * @param buf Buffer to store list
 * @param size Buffer size
 * @return Number of processes listed
 */
int process_list(char* buf, size_t size);

/**
 * @brief Get scheduler statistics
 * @param stats Output: statistics
 */
void scheduler_get_stats(scheduler_stats_t* stats);

#endif /* _COMOS_KERNEL_SCHEDULER_H */
