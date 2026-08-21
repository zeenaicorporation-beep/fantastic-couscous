; ============================================================================
; Kerkil OS - Bootloader (boot.asm)
; ============================================================================
; Bootloader usando Multiboot2 para carregar o kernel em Long Mode (x86-64)
; Compatível com GRUB2
; ============================================================================

; Constantes do Multiboot2
MB_MAGIC equ 0xE85250D6
MB_ARCH_I386 equ 0
MB_HEADER_LEN equ header_end - header_start

; Tags do Multiboot2
MB_TAG_TYPE_END equ 0
MB_TAG_TYPE_FRAMEBUFFER equ 5
MB_TAG_TYPE_ENTRY_ADDRESS equ 3
MB_TAG_TYPE_INFO_REQUEST equ 9

; Flags de framebuffer
MB_FRAMEBUFFER_PREFERRED_WIDTH equ 1024
MB_FRAMEBUFFER_PREFERRED_HEIGHT equ 768
MB_FRAMEBUFFER_PREFERRED_BPP equ 32

section .multiboot align=4

header_start:
    ; Cabeçalho Multiboot2 padrão
    dd MB_MAGIC                     ; Magic number
    dd MB_ARCH_I386                 ; Arquitetura (0 = i386, mas suporta x86-64)
    dd MB_HEADER_LEN                ; Comprimento do cabeçalho
    dd -(MB_MAGIC + MB_ARCH_I386 + MB_HEADER_LEN) ; Checksum

    ; Tag de entrada (endereço de entrada no long mode)
    dw MB_TAG_TYPE_ENTRY_ADDRESS    ; Tipo
    dw 0                            ; Flags
    dd 8                            ; Tamanho
    dd start                        ; Endereço de entrada

    ; Tag de framebuffer solicitado
    dw MB_TAG_TYPE_FRAMEBUFFER      ; Tipo
    dw 0                            ; Flags
    dd 20                           ; Tamanho
    dd MB_FRAMEBUFFER_PREFERRED_WIDTH   ; Largura preferida
    dd MB_FRAMEBUFFER_PREFERRED_HEIGHT  ; Altura preferida
    dd MB_FRAMEBUFFER_PREFERRED_BPP     ; Bits por pixel preferidos

    ; Tag de fim
    dw MB_TAG_TYPE_END              ; Tipo
    dw 0                            ; Flags
    dd 8                            ; Tamanho

header_end:

; Seção de dados para variáveis do bootloader
section .bss align=16
align 16

; Stack temporária para transição ao long mode
stack_low:
    resb 4096
stack_low_end:

; Variáveis para armazenar informações do Multiboot
g_multiboot_magic: resq 1
g_multiboot_info:  resq 1

; Ponteiros para framebuffer
g_fb_addr:   resq 1
g_fb_width:  resq 1
g_fb_height: resq 1
g_fb_pitch:  resq 1
g_fb_bpp:    resq 1

; Seção de código
section .text bits=32

; Ponto de entrada principal (modo protegido 32-bit)
global start
extern kernel_main
extern gdt_init
extern idt_init
extern vmm_init
extern pmm_init
extern scheduler_init
extern load_idt
extern switch_to_user_mode

start:
    ; Salvar magic number e ponteiro para estrutura multiboot
    mov [g_multiboot_magic], eax
    mov [g_multiboot_info], ebx

    ; Desabilitar interrupções durante configuração
    cli

    ; Verificar se foi carregado pelo GRUB (magic number)
    cmp eax, MB_MAGIC
    jne .hang

    ; Configurar stack temporária
    mov esp, stack_low_end

    ; ========================================
    ; Habilitar PAE (Physical Address Extension)
    ; ========================================
    mov eax, cr4
    or eax, 1 << 5        ; Bit 5 = PAE Enable
    mov cr4, eax

    ; ========================================
    ; Criar PML4 (Page Map Level 4)
    ; ========================================
    ; Vamos criar um mapeamento identity para os primeiros 2MB
    ; PML4 em 0x10000 (64KB)
    
    ; Limpar PML4
    mov edi, 0x10000
    xor eax, eax
    mov ecx, 512
.clear_pml4:
    mov [edi], eax
    add edi, 8
    loop .clear_pml4

    ; Criar PDP (Page Directory Pointer Table) em 0x11000
    mov edi, 0x11000
    xor eax, eax
    mov ecx, 512
.clear_pdp:
    mov [edi], eax
    add edi, 8
    loop .clear_pdp

    ; Criar PD (Page Directory) em 0x12000
    mov edi, 0x12000
    xor eax, eax
    mov ecx, 512
.clear_pd:
    mov [edi], eax
    add edi, 8
    loop .clear_pd

    ; Configurar entrada PML4[0] apontando para PDP
    ; Entry = (physical_addr_of_pdp) | PRESENT | WRITABLE
    mov dword [0x10000], 0x11001    ; PDP em 0x11000, flags = 0x1 (PRESENT)
    mov dword [0x10004], 0

    ; Configurar entrada PDP[0] apontando para PD
    mov dword [0x11000], 0x12001    ; PD em 0x12000
    mov dword [0x11004], 0

    ; Configurar entradas PD para mapear 0-2MB identity
    ; Cada entrada mapeia 2MB (página grande)
    mov ecx, 512
    mov edi, 0x12000
    mov eax, 0x83                   ; PRESENT | WRITABLE | PS (2MB page)
.map_pd:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000               ; Próximo endereço físico (2MB)
    loop .map_pd

    ; Carregar CR3 com endereço físico do PML4
    mov eax, 0x10000
    mov cr3, eax

    ; ========================================
    ; Habilitar Long Mode
    ; ========================================
    ; MSR_EFER = 0xC0000080
    ; Bit 8 = LME (Long Mode Enable)
    mov ecx, 0xC0000080
    rdmsr
    or eax, 1 << 8
    wrmsr

    ; ========================================
    ; Habilitar Paging
    ; ========================================
    mov eax, cr0
    or eax, 1 << 31     ; Bit 31 = PG (Paging)
    mov cr0, eax

    ; ========================================
    ; Saltar para Long Mode
    ; ========================================
    lgdt [gdt_pointer64]
    
    ; Far jump para CS de 64-bit (selector 0x08)
    jmp 0x08:.long_mode

section .text bits=64

.long_mode:
    ; Agora estamos em modo longo de 64 bits!
    
    ; Configurar segment registers
    mov ax, 0x10        ; Data segment selector
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax

    ; Configurar stack
    mov rsp, stack_low_end

    ; Passar informações do Multiboot para o kernel
    mov rdi, [g_multiboot_magic]
    mov rsi, [g_multiboot_info]

    ; Extrair informações do framebuffer da estrutura multiboot
    call parse_multiboot_info

    ; Inicializar subsistemas do kernel
    call pmm_init           ; Gerenciador de memória física
    call vmm_init           ; Gerenciador de memória virtual
    call gdt_init           ; Inicializar GDT
    call idt_init           ; Inicializar IDT
    call load_idt           ; Carregar IDT
    call scheduler_init     ; Inicializar scheduler

    ; Habilitar interrupções
    sti

    ; Chamar main do kernel
    call kernel_main

    ; Se kernel_main retornar (não deveria), ficar em loop
.hang:
    cli
    hlt
    jmp .hang

; ============================================================================
; Função para parsear a estrutura Multiboot2 e extrair framebuffer info
; ============================================================================
parse_multiboot_info:
    push rbx
    push rcx
    push rdx
    push rsi
    push rdi

    mov ebx, [g_multiboot_info]  ;ebx = pointer to multiboot info
    mov edi, [g_multiboot_magic] ;edi = magic number (já verificado)

    ; Estrutura Multiboot2:
    ; DWORD 0: total_size
    ; DWORD 4: reserved
    ; Depois vêm as tags...

    mov esi, ebx          ; esi = current tag position
    add esi, 8            ; pular header (size + reserved)
    mov ecx, [ebx]        ; ecx = total_size
    add ecx, ebx          ; ecx = end address

.scan_tags:
    cmp esi, ecx
    jge .done

    movzx eax, word [esi]     ; type
    movzx edx, word [esi+2]   ; flags
    mov edi, [esi+4]          ; size

    cmp eax, MB_TAG_TYPE_FRAMEBUFFER
    jne .next_tag

    ; Encontramos a tag de framebuffer
    ; Offset 8: fb_addr (QWORD)
    ; Offset 16: fb_pitch (DWORD)
    ; Offset 20: fb_width (DWORD)
    ; Offset 24: fb_height (DWORD)
    ; Offset 28: fb_bpp (BYTE)

    mov rax, [esi+8]
    mov [g_fb_addr], rax

    mov eax, [esi+16]
    mov [g_fb_pitch], eax

    mov eax, [esi+20]
    mov [g_fb_width], eax

    mov eax, [esi+24]
    mov [g_fb_height], eax

    movzx eax, byte [esi+28]
    mov [g_fb_bpp], eax

.next_tag:
    ; Alinhar para 8 bytes
    add esi, edi
    ; Arredondar para múltiplo de 8
    test edi, 7
    jz .scan_tags
    and edi, ~7
    add edi, 8
    add esi, edi
    sub esi, 8
    jmp .scan_tags

.done:
    pop rdi
    pop rsi
    pop rdx
    pop rcx
    pop rbx
    ret

; ============================================================================
; GDT para modo longo (64-bit)
; ============================================================================
section .rodata align=16

align 16
gdt64:
    ; Null descriptor
    dq 0x0000000000000000
    ; Code segment: base=0, limit=0, L=1, D=0, DPL=0, P=1, S=1, type=10 (execute/read)
    dq 0x00CF9A000000FFFF
    ; Data segment: base=0, limit=0, L=0, D=1, DPL=0, P=1, S=1, type=2 (read/write)
    dq 0x00CF92000000FFFF

gdt64_end:

gdt_pointer64:
    dw gdt64_end - gdt64 - 1
    dq gdt64
