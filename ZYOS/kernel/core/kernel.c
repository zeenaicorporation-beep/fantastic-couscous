/*
 * ZYOS Kernel Main Entry Point
 * Advanced Operating System Kernel v1.0
 * 
 * Copyright (c) 2024 ZYOS Project
 * Licensed under MIT License
 */

#include "core/types.h"
#include "core/memory.h"
#include "core/process.h"
#include "core/interrupts.h"
#include "drivers/hardware.h"
#include "fs/filesystem.h"
#include "memory/allocator.h"
#include "process/scheduler.h"

// Kernel version information
#define ZYOS_VERSION_MAJOR 1
#define ZYOS_VERSION_MINOR 0
#define ZYOS_VERSION_PATCH 0
#define ZYOS_CODENAME "Quantum Dawn"

// Kernel state
static kernel_state_t kernel_state;

// Main kernel entry point
void kernel_main(void) {
    // Initialize kernel state
    kernel_state.status = KERNEL_INITIALIZING;
    kernel_state.uptime = 0;
    
    // Stage 1: Basic Hardware Initialization
    log_info("ZYOS Kernel " ZYOS_VERSION_MAJOR "." ZYOS_VERSION_MINOR "." ZYOS_VERSION_PATCH);
    log_info("Codename: " ZYOS_CODENAME);
    log_info("Initializing hardware...");
    
    hw_initialize();
    interrupts_initialize();
    memory_manager_init();
    
    // Stage 2: Memory Management
    log_info("Setting up memory management...");
    allocator_init();
    virtual_memory_init();
    
    // Stage 3: Filesystem Initialization
    log_info("Mounting filesystems...");
    fs_initialize();
    vfs_mount_root();
    
    // Stage 4: Process Scheduler
    log_info("Starting process scheduler...");
    scheduler_init();
    
    // Stage 5: Device Drivers
    log_info("Loading device drivers...");
    drivers_load_all();
    
    // Stage 6: System Services
    log_info("Starting system services...");
    system_services_init();
    
    // Stage 7: User Interface
    log_info("Initializing user interface...");
    ui_initialize();
    
    // Kernel ready
    kernel_state.status = KERNEL_RUNNING;
    log_info("ZYOS is now running!");
    
    // Main kernel loop
    while (kernel_state.status == KERNEL_RUNNING) {
        scheduler_run();
        handle_pending_interrupts();
        update_system_stats();
    }
}

// Kernel panic handler
void kernel_panic(const char* message) {
    kernel_state.status = KERNEL_PANIC;
    log_critical("KERNEL PANIC: %s", message);
    disable_interrupts();
    halt_cpu();
}

// System call handler
void syscall_handler(uint32_t call_id, void* args) {
    switch (call_id) {
        case SYS_EXIT:
            process_exit(args);
            break;
        case SYS_READ:
            fs_read(args);
            break;
        case SYS_WRITE:
            fs_write(args);
            break;
        case SYS_OPEN:
            fs_open(args);
            break;
        case SYS_CLOSE:
            fs_close(args);
            break;
        case SYS_FORK:
            process_fork(args);
            break;
        case SYS_EXEC:
            process_exec(args);
            break;
        case SYS_WAIT:
            process_wait(args);
            break;
        default:
            log_warning("Unknown syscall: %d", call_id);
    }
}

// Interrupt handler
void interrupt_handler(uint32_t irq, registers_t* regs) {
    switch (irq) {
        case IRQ_TIMER:
            scheduler_tick();
            break;
        case IRQ_KEYBOARD:
            handle_keyboard_input();
            break;
        case IRQ_DISK:
            disk_interrupt_handler();
            break;
        case IRQ_NETWORK:
            network_interrupt_handler();
            break;
        default:
            log_debug("Unhandled interrupt: %d", irq);
    }
}
