/* ============================================================================
 * Kerkil OS - Keyboard Driver Header (keyboard.h)
 * ============================================================================
 */

#ifndef _KEYBOARD_H
#define _KEYBOARD_H

#include "kernel.h"

#define KEYBOARD_BUFFER_SIZE 256

void keyboard_init(void);
char keyboard_read_char(void);
bool keyboard_available(void);
void keyboard_handler(void);

#endif /* _KEYBOARD_H */
