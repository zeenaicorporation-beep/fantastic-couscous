/* ============================================================================
 * Kerkil OS - Serial Driver (serial.c)
 * ============================================================================
 * Driver para porta serial COM1 (UART 16550A)
 * Usado para debug via QEMU -serial stdio
 * ============================================================================
 */

#include "serial.h"

#define COM1_PORT 0x3F8

/* Registradores UART */
#define RBR_OFFSET 0    /* Receiver Buffer Register (read) */
#define THR_OFFSET 0    /* Transmitter Holding Register (write) */
#define IER_OFFSET 1    /* Interrupt Enable Register */
#define FCR_OFFSET 2    /* FIFO Control Register (write) */
#define ISR_OFFSET 2    /* Interrupt Status Register (read) */
#define LCR_OFFSET 3    /* Line Control Register */
#define MCR_OFFSET 4    /* Modem Control Register */
#define LSR_OFFSET 5    /* Line Status Register */

/* Bits do LSR */
#define LSR_DATA_READY  0x01
#define LSR_THR_EMPTY   0x20

/* ============================================================================
 * serial_init - Inicializar porta serial COM1
 * ============================================================================
 */
void serial_init(void)
{
    /* Desabilitar interrupts */
    asm volatile("outb %0, %1" :: "a"(0x00), "d"(COM1_PORT + IER_OFFSET));
    
    /* Habilitar DLAB (Divisor Latch Access Bit) */
    asm volatile("outb %0, %1" :: "a"(0x80), "d"(COM1_PORT + LCR_OFFSET));
    
    /* Configurar divisor para 9600 baud (115200 / 9600 = 12) */
    asm volatile("outb %0, %1" :: "a"(0x01), "d"(COM1_PORT + 0));  /* Low byte */
    asm volatile("outb %0, %1" :: "a"(0x00), "d"(COM1_PORT + 1));  /* High byte */
    
    /* 8 bits, no parity, one stop bit */
    asm volatile("outb %0, %1" :: "a"(0x03), "d"(COM1_PORT + LCR_OFFSET));
    
    /* Habilitar FIFOs */
    asm volatile("outb %0, %1" :: "a"(0xC7), "d"(COM1_PORT + FCR_OFFSET));
    
    /* Habilitar interrupts de received data */
    asm volatile("outb %0, %1" :: "a"(0x0B), "d"(COM1_PORT + IER_OFFSET));
}

/* ============================================================================
 * serial_write - Escrever caractere na serial
 * ============================================================================
 */
void serial_write(char c)
{
    /* Aguardar THR (Transmitter Holding Register) ficar vazio */
    while (1) {
        u8 status;
        asm volatile("inb %1, %0" : "=a"(status) : "d"(COM1_PORT + LSR_OFFSET));
        if (status & LSR_THR_EMPTY) {
            break;
        }
    }
    
    /* Escrever caractere */
    asm volatile("outb %0, %1" :: "a"(c), "d"(COM1_PORT + THR_OFFSET));
}

/* ============================================================================
 * serial_puts - Escrever string na serial
 * ============================================================================
 */
void serial_puts(const char* str)
{
    if (!str) return;
    
    while (*str) {
        serial_write(*str);
        str++;
    }
}

/* ============================================================================
 * serial_received - Verificar se há dado recebido
 * ============================================================================
 */
bool serial_received(void)
{
    u8 status;
    asm volatile("inb %1, %0" : "=a"(status) : "d"(COM1_PORT + LSR_OFFSET));
    return (status & LSR_DATA_READY) ? true : false;
}

/* ============================================================================
 * serial_read - Ler caractere da serial
 * ============================================================================
 */
char serial_read(void)
{
    while (!serial_received()) {
        asm volatile("hlt");
    }
    
    char c;
    asm volatile("inb %1, %0" : "=a"(c) : "d"(COM1_PORT + RBR_OFFSET));
    return c;
}
