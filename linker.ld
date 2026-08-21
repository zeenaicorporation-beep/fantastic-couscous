/* ============================================================================
 * Kerkil OS - Linker Script (linker.ld)
 * ============================================================================
 * Script de linkagem para posicionar o kernel em 0x100000 (1MB)
 * ============================================================================
 */

ENTRY(start)

SECTIONS
{
    /* Endereço base do kernel: 1MB */
    . = 0x100000;

    /* Seção do Multiboot deve vir primeiro para ser encontrada pelo GRUB */
    .multiboot ALIGN(4K) :
    {
        *(.multiboot)
    }

    /* Código */
    .text ALIGN(4K) :
    {
        *(.text)
        *(.text.*)
    }

    /* Dados inicializados */
    .rodata ALIGN(4K) :
    {
        *(.rodata)
        *(.rodata.*)
    }

    .data ALIGN(4K) :
    {
        *(.data)
        *(.data.*)
    }

    /* Dados não inicializados (BSS) */
    .bss ALIGN(4K) :
    {
        __bss_start = .;
        *(COMMON)
        *(.bss)
        *(.bss.*)
        __bss_end = .;
    }

    /* Fim do kernel */
    __kernel_end = .;

    /* Símbolos úteis para o kernel */
    PROVIDE(__kernel_start = 0x100000);
    PROVIDE(__kernel_size = __kernel_end - __kernel_start);
}
