; ============================================================================
; Kerkil OS - Context Switch Assembly (switch_context.asm)
; ============================================================================
; Implementação do switch de contexto em assembly x86-64
; ============================================================================

global switch_context
extern scheduler_tick

section .text bits=64

; ============================================================================
; switch_context(tcb_t* from, tcb_t* to)
; 
; Salva o contexto da tarefa 'from' e restaura o contexto da tarefa 'to'
; ============================================================================
switch_context:
    ; rdi = from (tarefa atual)
    ; rsi = to (próxima tarefa)
    
    push rbp
    
    ; Salvar todos os registradores na stack da tarefa atual
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    pushfq                  ; Salvar RFLAGS
    
    ; Salvar RSP atual no TCB 'from'
    mov rax, [rdi]          ; rdi aponta para tcb_t
    mov [rax + 16], rsp     ; offset 16 = rsp no TCB
    
    ; Salvar RIP (endereço de retorno)
    mov rax, [rsp + 16*8]   ; Endereço de retorno está após os 16 pushes
    mov rbx, rdi
    mov [rbx + 8], rax      ; offset 8 = rip no TCB
    
    ; Carregar RSP da nova tarefa
    mov rax, [rsi]          ; rsi aponta para novo tcb_t
    mov rsp, [rax + 16]     ; Carregar rsp do novo TCB
    
    ; Restaurar registradores da nova tarefa
    popfq                   ; Restaurar RFLAGS
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    
    pop rbp
    
    ; Retornar para o código da nova tarefa
    ret

; ============================================================================
; timer_handler - Handler do timer PIT (IRQ0)
; Chama scheduler_tick() em C
; ============================================================================
section .text bits=64

global timer_handler
timer_handler:
    push rax
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    
    ; Chamar scheduler_tick()
    call scheduler_tick
    
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    pop rax
    
    iretq
