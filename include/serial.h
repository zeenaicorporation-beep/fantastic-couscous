/* ============================================================================
 * Kerkil OS - Serial Driver Header (serial.h)
 * ============================================================================
 */

#ifndef _SERIAL_H
#define _SERIAL_H

#include "kernel.h"

void serial_init(void);
void serial_write(char c);
void serial_puts(const char* str);
bool serial_received(void);
char serial_read(void);

#endif /* _SERIAL_H */
