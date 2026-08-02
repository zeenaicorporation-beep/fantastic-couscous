; ============================================================================
; ComOS Entry Point Assembly
; boot/entry.asm
; 
; Ponto de entrada em assembly para o kernel
; Configura pilha e chama kernel_main em C
; ============================================================================

[BITS 64]

extern kernel_main
extern gdt_ptr

global _start
global gdt_load
global idt_load
global cli
global sti
global hlt
global inb
global outb
global inw
global outw
global cpuid
global rdmsr
global wrmsr
global invlpg
global lgdt_asm
global lidt_asm
global disable_interrupts
global enable_interrupts
global get_rflags
global swapgs
global xchg

; ============================================================================
; Entry Point - Called from bootloader
; ============================================================================
section .text.boot
align 16

_start:
    ; Disable interrupts
    cli
    
    ; Setup stack (temporary, will be reconfigured by kernel)
    mov rsp, 0x90000
    mov rbp, rsp
    
    ; Clear BSS section
    xor rax, rax
    mov rdi, __bss_start
    mov rcx, __bss_end
    sub rcx, rdi
    shr rcx, 3          ; Divide by 8 for qwords
    rep stosq
    
    ; Call kernel main function
    call kernel_main
    
    ; Should never return
.halt:
    hlt
    jmp .halt

; ============================================================================
; Interrupt Control Functions
; ============================================================================

disable_interrupts:
    cli
    ret

enable_interrupts:
    sti
    ret

; ============================================================================
; I/O Port Functions
; ============================================================================

; uint8_t inb(uint16_t port)
inb:
    xor rax, rax
    mov dx, di
    in al, dx
    ret

; void outb(uint16_t port, uint8_t value)
outb:
    mov dx, di
    mov eax, esi
    out dx, al
    ret

; uint16_t inw(uint16_t port)
inw:
    xor rax, rax
    mov dx, di
    in ax, dx
    ret

; void outw(uint16_t port, uint16_t value)
outw:
    mov dx, di
    mov eax, esi
    out dx, ax
    ret

; ============================================================================
; CPU Instructions Wrappers
; ============================================================================

; void cpuid(uint32_t leaf, uint32_t* eax, uint32_t* ebx, uint32_t* ecx, uint32_t* edx)
cpuid:
    push rbx
    mov eax, edi        ; leaf
    cpuid
    mov [rsi], eax      ; store eax
    mov [rdx], ebx      ; store ebx
    mov [rcx], ecx      ; store ecx
    mov [r8], edx       ; store edx
    pop rbx
    ret

; uint64_t rdmsr(uint32_t msr)
rdmsr:
    mov ecx, edi
    rdmsr
    shl rdx, 32
    or rax, rdx
    ret

; void wrmsr(uint32_t msr, uint64_t value)
wrmsr:
    mov ecx, edi
    mov rax, rsi
    mov rdx, rax
    shr rdx, 32
    wrmsr
    ret

; void invlpg(void* addr)
invlpg:
    invlpg [rdi]
    ret

; void lgdt_asm(void* gdt_ptr)
lgdt_asm:
    lgdt [rdi]
    ret

; void lidt_asm(void* idt_ptr)
idt_asm:
    lidt [rdi]
    ret

; ============================================================================
; Atomic Operations
; ============================================================================

; int atomic_add(int* ptr, int value)
atomic_add:
    lock xadd [rdi], esi
    ret

; int atomic_sub(int* ptr, int value)
atomic_sub:
    neg esi
    lock xadd [rdi], esi
    ret

; int atomic_inc(int* ptr)
atomic_inc:
    lock inc dword [rdi]
    ret

; int atomic_dec(int* ptr)
atomic_dec:
    lock dec dword [rdi]
    ret

; int atomic_swap(int* ptr, int value)
atomic_swap:
    mov eax, esi
    xchg [rdi], eax
    ret

; int atomic_compare_exchange(int* ptr, int expected, int desired)
atomic_compare_exchange:
    lock cmpxchg [rdi], edx
    sete cl
    movzx eax, cl
    ret

; ============================================================================
; Memory Barriers
; ============================================================================

memory_barrier:
    mfence
    ret

read_barrier:
    lfence
    ret

write_barrier:
    sfence
    ret

compiler_barrier:
    ret

; ============================================================================
; Context Switch Support
; ============================================================================

; void save_context(cpu_state_t* state)
save_context:
    ; Save general purpose registers
    mov [rdi + 0x00], rax
    mov [rdi + 0x08], rbx
    mov [rdi + 0x10], rcx
    mov [rdi + 0x18], rdx
    mov [rdi + 0x20], rsi
    mov [rdi + 0x28], rdi
    mov [rdi + 0x30], rbp
    mov [rdi + 0x38], r8
    mov [rdi + 0x40], r9
    mov [rdi + 0x48], r10
    mov [rdi + 0x50], r11
    mov [rdi + 0x58], r12
    mov [rdi + 0x60], r13
    mov [rdi + 0x68], r14
    mov [rdi + 0x70], r15
    
    ; Save flags and RIP
    pushfq
    pop rax
    mov [rdi + 0x78], rax
    
    lea rax, [rel .return_addr]
    mov [rdi + 0x80], rax
    
    ; Save RSP
    mov [rdi + 0x88], rsp
    
    ret
.return_addr:

; void load_context(cpu_state_t* state)
load_context:
    ; Restore general purpose registers
    mov rax, [rdi + 0x00]
    mov rbx, [rdi + 0x08]
    mov rcx, [rdi + 0x10]
    mov rdx, [rdi + 0x18]
    mov rsi, [rdi + 0x20]
    mov rdi, [rdi + 0x28]
    mov rbp, [rdi + 0x30]
    mov r8,  [rdi + 0x38]
    mov r9,  [rdi + 0x40]
    mov r10, [rdi + 0x48]
    mov r11, [rdi + 0x50]
    mov r12, [rdi + 0x58]
    mov r13, [rdi + 0x60]
    mov r14, [rdi + 0x68]
    mov r15, [rdi + 0x70]
    
    ; Restore flags
    push qword [rsp + 0x78]
    popfq
    
    ; Restore RSP
    mov rsp, [rsp + 0x88]
    
    ; Jump to saved RIP
    jmp [rsp + 0x80 - 0x88]

; ============================================================================
; Syscall Entry Point (for SYSCALL instruction)
; ============================================================================

syscall_handler:
    ; Save user state
    swapgs
    push rcx            ; Save user RIP
    push r11            ; Save RFLAGS
    
    ; Call syscall dispatcher (in C)
    ; Arguments: rax = syscall number, rdi-r9 = arguments
    push rdi
    push rsi
    push rdx
    push rcx            ; Align stack
    push r8
    push r9
    push r10
    
    ; Call syscall_dispatch(rax, rdi, rsi, rdx, r10, r8, r9)
    mov rdi, rax
    mov rsi, [rsp + 56] ; rdi
    mov rdx, [rsp + 48] ; rsi
    mov rcx, [rsp + 40] ; rdx
    mov r8,  [rsp + 32] ; r10
    mov r9,  [rsp + 24] ; r8
    ; r9 is already in r9
    
    ; Note: Full implementation would call C dispatcher here
    
    ; Restore and return
    pop r10
    pop r9
    pop r8
    pop rcx
    pop rdx
    pop rsi
    pop rdi
    
    pop r11             ; Restore RFLAGS
    pop rcx             ; Restore RIP
    
    swapgs
    sysretq

; ============================================================================
; Get/Set Stack Pointer
; ============================================================================

get_rsp:
    mov rax, rsp
    ret

set_rsp:
    mov rsp, rdi
    ret

get_rbp:
    mov rax, rbp
    ret

; ============================================================================
; Get RFLAGS
; ============================================================================

get_rflags:
    pushfq
    pop rax
    ret

; ============================================================================
; Pause Instruction (for spinlocks)
; ============================================================================

cpu_pause:
    pause
    ret

; ============================================================================
; Data Section
; ============================================================================

section .data
align 16

gdt_ptr:
    dw 0
    dq 0

idt_ptr:
    dw 0
    dq 0

; ============================================================================
; BSS Section
; ============================================================================

section .bss
align 16

__bss_start:
    ; Kernel stack (temporary)
    resq 4096           ; 32 KB stack
kernel_stack_top:

__bss_end:
