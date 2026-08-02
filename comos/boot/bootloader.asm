; ============================================================================
; ComOS Bootloader - Stage 1 (BIOS)
; Bootloader proprietário para ComOS
; Suporte a BIOS Legacy e transição para modo protegido/longo
; ============================================================================
; Autor: ComOS Development Team
; Licença: Proprietary
; ============================================================================

[BITS 16]
[ORG 0x7C00]

; ============================================================================
; Constants and Definitions
; ============================================================================
BOOT_DRIVE equ 0x00
KERNEL_SECTORS equ 256          ; Load up to 256 sectors (128KB minimum)
KERNEL_OFFSET equ 0x1000        ; Memory offset where kernel will be loaded

; GDT Descriptors
GDT_NULL equ 0x0000
GDT_CODE32 equ 0x0008
GDT_DATA32 equ 0x0010
GDT_CODE64 equ 0x0018
GDT_DATA64 equ 0x0020

; CR0 flags
CR0_PROTECTED_MODE equ 0x00000001
CR0_PAGING equ 0x80000000

; EFER MSR
EFER_SCE equ (1 << 0)           ; Syscall Enable
EFER_LME equ (1 << 8)           ; Long Mode Enable
EFER_NXE equ (1 << 11)          ; No-Execute Enable
EFER_SVME equ (1 << 12)         ; Secure Virtual Machine Enable

; ============================================================================
; Entry Point
; ============================================================================
start:
    cli                         ; Disable interrupts during setup
    
    ; Setup segments
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov fs, ax
    mov gs, ax
    
    ; Setup stack
    mov sp, 0x7C00              ; Stack grows downward from bootloader
    
    sti                         ; Re-enable interrupts
    
    ; Save boot drive number
    mov [boot_drive], dl
    
    ; Print boot message
    mov si, boot_message
    call print_string_16
    
    ; Reset disk system
    mov ah, 0x00
    mov dl, [boot_drive]
    int 0x13
    jc disk_error
    
    ; Load kernel from disk
    call load_kernel
    
    ; Switch to protected mode
    call switch_to_protected_mode
    
    jmp $                       ; Should never reach here

; ============================================================================
; Disk Error Handler
; ============================================================================
disk_error:
    mov si, disk_error_message
    call print_string_16
    jmp $

; ============================================================================
; Load Kernel from Disk (CHS/LBA)
; ============================================================================
load_kernel:
    pusha
    
    ; Try LBA first, fallback to CHS
    mov si, loading_message
    call print_string_16
    
    ; Setup ES:BX for buffer (0x0000:0x1000 = 0x1000)
    mov ax, 0x0000
    mov es, ax
    mov bx, KERNEL_OFFSET
    
    ; Number of sectors to read
    mov ax, KERNEL_SECTORS
    
    ; Starting sector (sector 2, after bootloader)
    mov cx, 0x0002              ; Cylinder 0, Sector 2
    
    ; Head 0
    mov dh, 0x00
    
    ; Drive number
    mov dl, [boot_drive]
    
    ; Read sectors using INT 0x13 AH=0x02
    mov ah, 0x02
    int 0x13
    jc disk_read_error
    
    ; Check if read was successful
    cmp al, 0x00
    je disk_read_error
    
    popa
    ret

disk_read_error:
    mov si, disk_read_error_message
    call print_string_16
    jmp $

; ============================================================================
; Switch to Protected Mode
; ============================================================================
switch_to_protected_mode:
    cli                         ; Disable interrupts
    
    ; Load GDT
    lgdt [gdt_descriptor]
    
    ; Enable A20 gate (fast method)
    in al, 0x92
    or al, 0x02
    out 0x92, al
    
    ; Enable protected mode in CR0
    mov eax, cr0
    or eax, CR0_PROTECTED_MODE
    mov cr0, eax
    
    ; Far jump to flush CPU pipeline and enter protected mode
    jmp GDT_CODE32:init_protected_mode

; ============================================================================
; 32-bit Protected Mode Initialization
; ============================================================================
[BITS 32]
init_protected_mode:
    ; Setup segment registers
    mov ax, GDT_DATA32
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    
    ; Setup 32-bit stack
    mov esp, 0x90000
    
    ; Clear screen and print message
    mov edi, 0xB8000
    mov ecx, 80 * 25
    mov ax, 0x0720              ; White on black space
    rep stosw
    
    mov esi, protected_mode_message
    mov edi, 0xB8000
    call print_string_32
    
    ; Setup paging for long mode
    call setup_paging
    
    ; Enable long mode
    call enable_long_mode
    
    jmp $

; ============================================================================
; Setup Paging Structures for Long Mode
; ============================================================================
setup_paging:
    ; Create PML4 table at 0x10000
    ; Create PDPT at 0x11000
    ; Create PD at 0x12000
    
    ; Zero out tables
    mov edi, 0x10000
    mov ecx, 0x3000 / 4
    xor eax, eax
    rep stosd
    
    ; Setup PML4 entry 0 -> points to PDPT
    mov dword [0x10000], 0x11003    ; Present + Writeable
    mov dword [0x10004], 0x00000000
    
    ; Setup PDPT entries (first 4 entries for 4GB identity mapping)
    mov ecx, 4
    mov edi, 0x11000
    mov eax, 0x12003                ; Present + Writeable
.setup_pdpt_loop:
    mov [edi], eax
    add edi, 8
    add eax, 0x1000                 ; Next PD
    loop .setup_pdpt_loop
    
    ; Setup PD entries (identity map first 4MB with 2MB pages)
    mov edi, 0x12000
    mov eax, 0x83                   ; Present + Writeable + 2MB page
    mov ecx, 64                     ; 64 * 2MB = 128GB addressable
.setup_pd_loop:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000               ; Next 2MB
    loop .setup_pd_loop
    
    ret

; ============================================================================
; Enable Long Mode
; ============================================================================
enable_long_mode:
    ; Enable PAE (Physical Address Extension)
    mov eax, cr4
    or eax, 1 << 5                  ; CR4_PAE
    mov cr4, eax
    
    ; Load CR3 with PML4 base
    mov eax, 0x10000
    mov cr3, eax
    
    ; Enable Long Mode via EFER MSR
    mov ecx, 0xC0000080             ; EFER MSR
    rdmsr
    or eax, EFER_LME                ; Set LME bit
    wrmsr
    
    ; Enable paging
    mov eax, cr0
    or eax, CR0_PAGING
    mov cr0, eax
    
    ; Far jump to 64-bit code
    jmp GDT_CODE64:init_long_mode

; ============================================================================
; 64-bit Long Mode Initialization
; ============================================================================
[BITS 64]
init_long_mode:
    ; Setup segment registers (flat model in long mode)
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    
    ; Setup new stack
    mov rsp, 0x100000
    
    ; Clear screen
    mov rdi, 0xB8000
    mov rcx, 80 * 25
    mov ax, 0x0720
    rep stosw
    
    ; Print long mode message
    mov rsi, long_mode_message
    mov rdi, 0xB8000
    call print_string_64
    
    ; Jump to kernel entry point
    mov rax, KERNEL_OFFSET
    call rax
    
    jmp $                           ; Halt if kernel returns

; ============================================================================
; 16-bit Real Mode Print String
; ============================================================================
[BITS 16]
print_string_16:
    pusha
    mov ah, 0x0E
.print_loop_16:
    lodsb
    test al, al
    jz .done_16
    int 0x10
    jmp .print_loop_16
.done_16:
    popa
    ret

; ============================================================================
; 32-bit Protected Mode Print String
; ============================================================================
[BITS 32]
print_string_32:
    pusha
.print_loop_32:
    lodsb
    test al, al
    jz .done_32
    mov [edi], ax
    add edi, 2
    jmp .print_loop_32
.done_32:
    popa
    ret

; ============================================================================
; 64-bit Long Mode Print String
; ============================================================================
[BITS 64]
print_string_64:
    push rax
    push rdi
.print_loop_64:
    lodsb
    test al, al
    jz .done_64
    mov [rdi], ax
    add rdi, 2
    jmp .print_loop_64
.done_64:
    pop rdi
    pop rax
    ret

; ============================================================================
; Data Section
; ============================================================================
[BITS 16]
boot_drive: db 0

boot_message: db "ComOS Bootloader v1.0", 13, 10, "Loading kernel...", 13, 10, 0
loading_message: db ".", 0
disk_error_message: db "Disk error!", 13, 10, 0
disk_read_error_message: db "Failed to read kernel!", 13, 10, 0

protected_mode_message: db "ComOS - Protected Mode", 0
long_mode_message: db "ComOS - Long Mode (64-bit) Active", 0

; ============================================================================
; Global Descriptor Table (GDT)
; ============================================================================
align 16
gdt_start:
    ; Null descriptor
    dq 0x0000000000000000
    
    ; Code segment 32-bit (ring 0)
    dw 0xFFFF                   ; Limit (low)
    dw 0x0000                   ; Base (low)
    db 0x00                     ; Base (middle)
    db 10011010b                ; Access byte (present, ring 0, code, readable)
    db 11001111b                ; Flags + limit (high)
    db 0x00                     ; Base (high)
    
    ; Data segment 32-bit (ring 0)
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b                ; Access byte (present, ring 0, data, writable)
    db 11001111b
    db 0x00
    
    ; Code segment 64-bit (ring 0)
    dw 0x0000                   ; Limit (ignored in long mode)
    dw 0x0000                   ; Base (low)
    db 0x00                     ; Base (middle)
    db 10011010b                ; Access byte
    db 00101111b                ; 64-bit code segment flag
    db 0x00                     ; Base (high)
    
    ; Data segment 64-bit (ring 0)
    dw 0x0000
    dw 0x0000
    db 0x00
    db 10010010b
    db 00000000b
    db 0x00
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; GDT size
    dd gdt_start                ; GDT address

; ============================================================================
; Boot Sector Padding and Signature
; ============================================================================
times 510 - ($ - $$) db 0       ; Pad to 510 bytes
dw 0xAA55                       ; Boot signature
