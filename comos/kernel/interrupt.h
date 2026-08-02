/**
 * ============================================================================
 * ComOS Interrupt Handler
 * kernel/interrupt.h
 * 
 * Sistema de interrupções e exceções (IDT, ISR, IRQ)
 * 
 * Autor: ComOS Development Team
 * Licença: Proprietary
 * ============================================================================
 */

#ifndef _COMOS_KERNEL_INTERRUPT_H
#define _COMOS_KERNEL_INTERRUPT_H

#include <stdint.h>

/* ============================================================================
 * Constants
 * ============================================================================ */

#define IDT_ENTRIES     256
#define IRQ_BASE        0x20

/* CPU Exceptions (0-31) */
#define EXCEPTION_DE    0   /* Divide Error */
#define EXCEPTION_DB    1   /* Debug */
#define EXCEPTION_NMI   2   /* Non-Maskable Interrupt */
#define EXCEPTION_BP    3   /* Breakpoint */
#define EXCEPTION_OF    4   /* Overflow */
#define EXCEPTION_BR    5   /* Bound Range Exceeded */
#define EXCEPTION_UD    6   /* Invalid Opcode */
#define EXCEPTION_NM    7   /* Device Not Available */
#define EXCEPTION_DF    8   /* Double Fault */
#define EXCEPTION_CSO   9   /* Coprocessor Segment Overrun */
#define EXCEPTION_TS    10  /* Invalid TSS */
#define EXCEPTION_NP    11  /* Segment Not Present */
#define EXCEPTION_SS    12  /* Stack-Segment Fault */
#define EXCEPTION_GP    13  /* General Protection Fault */
#define EXCEPTION_PF    14  /* Page Fault */
#define EXCEPTION_MF    16  /* x87 FPU Error */
#define EXCEPTION_AC    17  /* Alignment Check */
#define EXCEPTION_MC    18  /* Machine Check */
#define EXCEPTION_XM    19  /* SIMD Floating-Point Exception */
#define EXCEPTION_VE    20  /* Virtualization Exception */

/* Hardware IRQs */
#define IRQ_TIMER       0   /* IRQ 0 - Timer */
#define IRQ_KEYBOARD    1   /* IRQ 1 - Keyboard */
#define IRQ_PIT         IRQ_TIMER
#define IRQ_SLAVE       2   /* IRQ 2 - PIC Slave Cascade */
#define IRQ_COM2        3   /* IRQ 3 - Serial Port 2 */
#define IRQ_COM1        4   /* IRQ 4 - Serial Port 1 */
#define IRQ_LPT2        5   /* IRQ 5 - Parallel Port 2 */
#define IRQ_FLOPPY      6   /* IRQ 6 - Floppy Disk */
#define IRQ_LPT1        7   /* IRQ 7 - Parallel Port 1 */
#define IRQ_RTC         8   /* IRQ 8 - Real-Time Clock */
#define IRQ_MOUSE       12  /* IRQ 12 - PS/2 Mouse */
#define IRQ_ATA_PRIMARY 14  /* IRQ 14 - ATA Primary */
#define IRQ_ATA_SECOND  15  /* IRQ 15 - ATA Secondary */

/* Software Interrupts */
#define SYSCALL_VECTOR  0x80    /* Legacy syscall interrupt */
#define SYSCALL_VECTOR_64 0x80  /* Can use INT 0x80 or SYSCALL instruction */

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief Interrupt Stack Frame (pushed by CPU on interrupt)
 */
typedef struct {
    /* Pushed by CPU automatically */
    uint64_t r15;
    uint64_t r14;
    uint64_t r13;
    uint64_t r12;
    uint64_t r11;
    uint64_t r10;
    uint64_t r9;
    uint64_t r8;
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rbp;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t rbx;
    uint64_t rax;
    
    /* Interrupt info */
    uint64_t vector;      /* Interrupt vector number */
    uint64_t error_code;  /* Error code (if applicable) */
    
    /* Pushed by CPU on privilege level change */
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
} interrupt_frame_t;

/**
 * @brief Interrupt Service Routine handler type
 */
typedef void (*isr_handler_t)(interrupt_frame_t* frame);

/**
 * @brief IDT Entry (Gate Descriptor)
 */
typedef struct __attribute__((packed)) {
    uint16_t offset_low;    /* Offset bits 0-15 */
    uint16_t selector;      /* Code segment selector */
    uint8_t  ist;           /* Interrupt Stack Table (bits 0-2) */
    uint8_t  type_attr;     /* Type and attributes */
    uint16_t offset_mid;    /* Offset bits 16-31 */
    uint32_t offset_high;   /* Offset bits 32-63 */
    uint32_t zero;          /* Reserved */
} idt_entry_t;

/**
 * @brief IDT Pointer (for LGDT instruction)
 */
typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} idt_ptr_t;

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/**
 * @brief Initialize interrupt system
 */
void interrupt_init(void);

/**
 * @brief Register an ISR handler
 * @param vector Interrupt vector number
 * @param handler Handler function
 */
void isr_register(uint8_t vector, isr_handler_t handler);

/**
 * @brief Unregister an ISR handler
 * @param vector Interrupt vector number
 */
void isr_unregister(uint8_t vector);

/**
 * @brief Enable hardware interrupts
 */
static inline void interrupts_enable(void) {
    __asm__ volatile ("sti");
}

/**
 * @brief Disable hardware interrupts
 */
static inline void interrupts_disable(void) {
    __asm__ volatile ("cli");
}

/**
 * @brief Check if interrupts are enabled
 * @return 1 if enabled, 0 if disabled
 */
static inline int interrupts_enabled(void) {
    uint64_t flags;
    __asm__ volatile ("pushfq; pop %0" : "=r"(flags));
    return (flags & 0x200) != 0;
}

/**
 * @brief Send End of Interrupt to PIC
 * @param irq IRQ number
 */
void pic_send_eoi(uint8_t irq);

/**
 * @brief Remap PIC IRQs
 */
void pic_remap(void);

/**
 * @brief Mask a specific IRQ
 * @param irq IRQ number to mask
 */
void irq_mask(uint8_t irq);

/**
 * @brief Unmask a specific IRQ
 * @param irq IRQ number to unmask
 */
void irq_unmask(uint8_t irq);

#endif /* _COMOS_KERNEL_INTERRUPT_H */
