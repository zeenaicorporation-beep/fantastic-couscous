/**
 * ============================================================================
 * ComOS Keyboard Driver
 * drivers/keyboard.h
 * 
 * Driver de teclado PS/2 e USB HID
 * Converte scancodes para caracteres ASCII/Unicode
 * 
 * Autor: ComOS Development Team
 * Licença: Proprietary
 * ============================================================================
 */

#ifndef _COMOS_DRIVERS_KEYBOARD_H
#define _COMOS_DRIVERS_KEYBOARD_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================================
 * Constants
 * ============================================================================ */

/* PS/2 Controller Ports */
#define PS2_DATA_PORT       0x60
#define PS2_STATUS_PORT     0x64
#define PS2_COMMAND_PORT    0x64

/* PS/2 Status Register Bits */
#define PS2_STATUS_OUTPUT   0x01    /* Output buffer full */
#define PS2_STATUS_INPUT    0x02    /* Input buffer full */
#define PS2_STATUS_SYSTEM   0x04    /* System flag */
#define PS2_STATUS_COMMAND  0x08    /* Command/data */
#define PS2_STATUS_TIMEOUT  0x40    /* Timeout error */
#define PS2_STATUS_PARITY   0x80    /* Parity error */

/* PS/2 Commands */
#define PS2_CMD_READ_CONFIG     0x20
#define PS2_CMD_WRITE_CONFIG    0x60
#define PS2_CMD_DISABLE_PORT2   0xA7
#define PS2_CMD_ENABLE_PORT2    0xA8
#define PS2_CMD_TEST_PORT2      0xA9
#define PS2_CMD_TEST_CONTROLLER 0xAA
#define PS2_CMD_SCAN_PORT1      0xAE
#define PS2_CMD_ENABLE_PORT1    0xAD
#define PS2_CMD_SEND_TO_MOUSE   0xD4
#define PS2_CMD_RESEND          0xFE

/* PS/2 Keyboard Commands */
#define PS2_KBD_SET_LED         0xED
#define PS2_KBD_ECHO            0xEE
#define PS2_KBD_SCANCODE        0xF0
#define PS2_KBD_GET_ID          0xF2
#define PS2_KBD_SET_RATE        0xF3
#define PS2_KBD_ENABLE          0xF4
#define PS2_KBD_DISABLE         0xF5
#define PS2_KBD_RESET_DEFAULT   0xF6
#define PS2_KBD_SET_ALL_MAKE    0xF7
#define PS2_KBD_SET_ALL_MB      0xF8
#define PS2_KBD_SET_MAMK_MB     0xF9
#define PS2_KBD_2CHAR_MB        0xFA
#define PS2_KBD_RESET           0xFF

/* Scancode Set 1 Make Codes */
#define SCAN_ESCAPE         0x01
#define SCAN_1              0x02
#define SCAN_2              0x03
#define SCAN_3              0x04
#define SCAN_4              0x05
#define SCAN_5              0x06
#define SCAN_6              0x07
#define SCAN_7              0x08
#define SCAN_8              0x09
#define SCAN_9              0x0A
#define SCAN_0              0x0B
#define SCAN_MINUS          0x0C
#define SCAN_EQUAL          0x0D
#define SCAN_BACKSPACE      0x0E
#define SCAN_TAB            0x0F
#define SCAN_Q              0x10
#define SCAN_W              0x11
#define SCAN_E              0x12
#define SCAN_R              0x13
#define SCAN_T              0x14
#define SCAN_Y              0x15
#define SCAN_U              0x16
#define SCAN_I              0x17
#define SCAN_O              0x18
#define SCAN_P              0x19
#define SCAN_BRACKET_OPEN   0x1A
#define SCAN_BRACKET_CLOSE  0x1B
#define SCAN_ENTER          0x1C
#define SCAN_LCTRL          0x1D
#define SCAN_A              0x1E
#define SCAN_S              0x1F
#define SCAN_D              0x20
#define SCAN_F              0x21
#define SCAN_G              0x22
#define SCAN_H              0x23
#define SCAN_J              0x24
#define SCAN_K              0x25
#define SCAN_L              0x26
#define SCAN_SEMICOLON      0x27
#define SCAN_QUOTE          0x28
#define SCAN_GRAVE          0x29
#define SCAN_LSHIFT         0x2A
#define SCAN_BACKSLASH      0x2B
#define SCAN_Z              0x2C
#define SCAN_X              0x2D
#define SCAN_C              0x2E
#define SCAN_V              0x2F
#define SCAN_B              0x30
#define SCAN_N              0x31
#define SCAN_M              0x32
#define SCAN_COMMA          0x33
#define SCAN_DOT            0x34
#define SCAN_SLASH          0x35
#define SCAN_RSHIFT         0x36
#define SCAN_KPASTERISK     0x37
#define SCAN_RALT           0x38
#define SCAN_SPACE          0x39
#define SCAN_CAPSLOCK       0x3A
#define SCAN_F1             0x3B
#define SCAN_F2             0x3C
#define SCAN_F3             0x3D
#define SCAN_F4             0x3E
#define SCAN_F5             0x3F
#define SCAN_F6             0x40
#define SCAN_F7             0x41
#define SCAN_F8             0x42
#define SCAN_F9             0x43
#define SCAN_F10            0x44
#define SCAN_NUMLOCK        0x45
#define SCAN_SCROLLLOCK     0x46
#define SCAN_KP7            0x47
#define SCAN_KP8            0x48
#define SCAN_KP9            0x49
#define SCAN_KPMINUS        0x4A
#define SCAN_KP4            0x4B
#define SCAN_KP5            0x4C
#define SCAN_KP6            0x4D
#define SCAN_KPPLUS         0x4E
#define SCAN_KP1            0x4F
#define SCAN_KP2            0x50
#define SCAN_KP3            0x51
#define SCAN_KP0            0x52
#define SCAN_KPDOT          0x53
#define SCAN_SYSRQ          0x54
#define SCAN_F11            0x57
#define SCAN_F12            0x58

/* Break code prefix */
#define SCAN_BREAK_PREFIX   0x80

/* Special codes */
#define SCAN_E0_PREFIX      0xE0
#define SCAN_E1_PREFIX      0xE1

/* Modifier flags */
#define MOD_LSHIFT          0x01
#define MOD_RSHIFT          0x02
#define MOD_LCTRL           0x04
#define MOD_RCTRL           0x08
#define MOD_LALT            0x10
#define MOD_RALT            0x20
#define MOD_LWIN            0x40
#define MOD_RWIN            0x80

/* LED flags */
#define LED_SCROLLLOCK      0x01
#define LED_NUMLOCK         0x02
#define LED_CAPSLOCK        0x04

/* Buffer size */
#define KEYBOARD_BUFFER_SIZE    256

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief Key event types
 */
typedef enum {
    KEY_EVENT_NONE = 0,
    KEY_EVENT_MAKE,     /* Key pressed */
    KEY_EVENT_BREAK,    /* Key released */
    KEY_EVENT_REPEAT    /* Key held down (repeat) */
} key_event_type_t;

/**
 * @brief Keyboard event structure
 */
typedef struct {
    uint8_t scancode;           /* Raw scancode */
    char ascii;                 /* ASCII character (if applicable) */
    uint16_t unicode;           /* Unicode codepoint (if applicable) */
    key_event_type_t type;      /* Event type */
    uint8_t modifiers;          /* Active modifiers */
    uint8_t led_state;          /* LED state */
} keyboard_event_t;

/**
 * @brief Keyboard driver state
 */
typedef struct {
    int initialized;                /* Driver initialized */
    int present;                    /* Keyboard detected */
    int scancode_set;               /* Active scancode set (1, 2, or 3) */
    uint8_t modifiers;              /* Current modifier state */
    uint8_t led_state;              /* Current LED state */
    int capslock;                   /* CapsLock state */
    int numlock;                    /* NumLock state */
    int scrolllock;                 /* ScrollLock state */
    
    /* Circular buffer for key events */
    keyboard_event_t buffer[KEYBOARD_BUFFER_SIZE];
    size_t buffer_head;
    size_t buffer_tail;
    size_t buffer_count;
    
    /* Callback function */
    void (*callback)(keyboard_event_t* event);
} keyboard_state_t;

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/**
 * @brief Initialize keyboard driver
 * @return 0 on success, -1 on error
 */
int keyboard_init(void);

/**
 * @brief Check if keyboard is present
 * @return 1 if present, 0 if not
 */
int keyboard_is_present(void);

/**
 * @brief Read a key event from buffer
 * @param event Output: key event
 * @return 1 if event available, 0 if buffer empty
 */
int keyboard_read_event(keyboard_event_t* event);

/**
 * @brief Wait for a key press (blocking)
 * @return ASCII character, or 0 for non-character keys
 */
char keyboard_wait_key(void);

/**
 * @brief Check if a key is available
 * @return 1 if key available, 0 if not
 */
int keyboard_available(void);

/**
 * @brief Get current modifier state
 * @return Modifier flags
 */
uint8_t keyboard_get_modifiers(void);

/**
 * @brief Set LED state
 * @param leds LED flags to set
 */
void keyboard_set_leds(uint8_t leds);

/**
 * @brief Enable keyboard interrupts
 */
void keyboard_enable_interrupts(void);

/**
 * @brief Disable keyboard interrupts
 */
void keyboard_disable_interrupts(void);

/**
 * @brief PS/2 controller interrupt handler
 * @param irq IRQ number
 * @param frame Interrupt frame
 */
void keyboard_irq_handler(int irq, void* frame);

/**
 * @brief Translate scancode to ASCII
 * @param scancode Scancode value
 * @param shift Shift state
 * @return ASCII character, or 0 if not mappable
 */
char keyboard_scancode_to_ascii(uint8_t scancode, int shift);

/**
 * @brief Set keyboard callback function
 * @param callback Callback function
 */
void keyboard_set_callback(void (*callback)(keyboard_event_t*));

#endif /* _COMOS_DRIVERS_KEYBOARD_H */
