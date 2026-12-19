#ifndef KEYCODES_H
#define KEYCODES_H

/* PS/2 Scan Code Set 1 - US QWERTY - make codes */

#define KEY_ESCAPE          0x01
#define KEY_1               0x02
#define KEY_2               0x03
#define KEY_3               0x04
#define KEY_4               0x05
#define KEY_5               0x06
#define KEY_6               0x07
#define KEY_7               0x08
#define KEY_8               0x09
#define KEY_9               0x0A
#define KEY_0               0x0B
#define KEY_MINUS           0x0C
#define KEY_EQUALS          0x0D
#define KEY_BACKSPACE       0x0E
#define KEY_TAB             0x0F

#define KEY_Q               0x10
#define KEY_W               0x11
#define KEY_E               0x12
#define KEY_R               0x13
#define KEY_T               0x14
#define KEY_Y               0x15
#define KEY_U               0x16
#define KEY_I               0x17
#define KEY_O               0x18
#define KEY_P               0x19
#define KEY_LBRACKET        0x1A
#define KEY_RBRACKET        0x1B
#define KEY_ENTER           0x1C
#define KEY_LCTRL           0x1D

#define KEY_A               0x1E
#define KEY_S               0x1F
#define KEY_D               0x20
#define KEY_F               0x21
#define KEY_G               0x22
#define KEY_H               0x23
#define KEY_J               0x24
#define KEY_K               0x25
#define KEY_L               0x26
#define KEY_SEMICOLON       0x27
#define KEY_APOSTROPHE      0x28
#define KEY_BACKTICK        0x29
#define KEY_LSHIFT          0x2A
#define KEY_BACKSLASH       0x2B

#define KEY_Z               0x2C
#define KEY_X               0x2D
#define KEY_C               0x2E
#define KEY_V               0x2F
#define KEY_B               0x30
#define KEY_N               0x31
#define KEY_M               0x32
#define KEY_COMMA           0x33
#define KEY_PERIOD          0x34
#define KEY_SLASH           0x35
#define KEY_RSHIFT          0x36
#define KEY_KP_ASTERISK     0x37
#define KEY_LALT            0x38
#define KEY_SPACE           0x39
#define KEY_CAPSLOCK        0x3A

#define KEY_F1              0x3B
#define KEY_F2              0x3C
#define KEY_F3              0x3D
#define KEY_F4              0x3E
#define KEY_F5              0x3F
#define KEY_F6              0x40
#define KEY_F7              0x41
#define KEY_F8              0x42
#define KEY_F9              0x43
#define KEY_F10             0x44
#define KEY_NUMLOCK         0x45
#define KEY_SCROLLLOCK      0x46

#define KEY_KP_7            0x47
#define KEY_KP_8            0x48
#define KEY_KP_9            0x49
#define KEY_KP_MINUS        0x4A
#define KEY_KP_4            0x4B
#define KEY_KP_5            0x4C
#define KEY_KP_6            0x4D
#define KEY_KP_PLUS         0x4E
#define KEY_KP_1            0x4F
#define KEY_KP_2            0x50
#define KEY_KP_3            0x51
#define KEY_KP_0            0x52
#define KEY_KP_PERIOD       0x53

#define KEY_F11             0x57
#define KEY_F12             0x58

/* Released (break) code = pressed code | 0x80, e.g. 0x81 = escape released.
 * The same rule holds for the second byte of extended keys (0xE0 0x48 -> 0xE0 0xC8). */
#define KEY_RELEASED_MASK   0x80
#define KEY_IS_RELEASED(sc) (((sc) & KEY_RELEASED_MASK) != 0)
#define KEY_CODE(sc)        ((sc) & 0x7F)

/* ------------------------------------------------------------------------
 * Extended keys: the keyboard sends 0xE0 first (its own interrupt), then
 * the byte below. Several of these values clash with normal keys
 * (e.g. 0x1C is Enter, 0xE0 0x1C is keypad Enter), so remember the prefix.
 * ------------------------------------------------------------------------ */
#define KEY_EXTENDED_PREFIX     0xE0

/* Navigation / editing */
#define KEY_EXT_HOME            0x47
#define KEY_EXT_UP              0x48
#define KEY_EXT_PAGE_UP         0x49
#define KEY_EXT_LEFT            0x4B
#define KEY_EXT_RIGHT           0x4D
#define KEY_EXT_END             0x4F
#define KEY_EXT_DOWN            0x50
#define KEY_EXT_PAGE_DOWN       0x51
#define KEY_EXT_INSERT          0x52
#define KEY_EXT_DELETE          0x53

/* Modifiers and keypad */
#define KEY_EXT_KP_ENTER        0x1C
#define KEY_EXT_RCTRL           0x1D
#define KEY_EXT_KP_SLASH        0x35
#define KEY_EXT_RALT            0x38    /* right alt / AltGr */
#define KEY_EXT_LGUI            0x5B    /* left Windows / Super */
#define KEY_EXT_RGUI            0x5C    /* right Windows / Super */
#define KEY_EXT_APPS            0x5D    /* menu key */

/* ACPI */
#define KEY_EXT_ACPI_POWER      0x5E
#define KEY_EXT_ACPI_SLEEP      0x5F
#define KEY_EXT_ACPI_WAKE       0x63

/* Multimedia */
#define KEY_EXT_PREV_TRACK      0x10
#define KEY_EXT_NEXT_TRACK      0x19
#define KEY_EXT_MUTE            0x20
#define KEY_EXT_CALCULATOR      0x21
#define KEY_EXT_PLAY            0x22
#define KEY_EXT_STOP            0x24
#define KEY_EXT_VOLUME_DOWN     0x2E
#define KEY_EXT_VOLUME_UP       0x30
#define KEY_EXT_MY_COMPUTER     0x6B
#define KEY_EXT_EMAIL           0x6C
#define KEY_EXT_MEDIA_SELECT    0x6D

/* Multimedia - web */
#define KEY_EXT_WWW_HOME        0x32
#define KEY_EXT_WWW_SEARCH      0x65
#define KEY_EXT_WWW_FAVORITES   0x66
#define KEY_EXT_WWW_REFRESH     0x67
#define KEY_EXT_WWW_STOP        0x68
#define KEY_EXT_WWW_FORWARD     0x69
#define KEY_EXT_WWW_BACK        0x6A

/* Print Screen arrives as two extended codes:
 *   pressed:  0xE0 0x2A, 0xE0 0x37
 *   released: 0xE0 0xB7, 0xE0 0xAA
 * 0xE0 0x2A / 0xE0 0xAA is a "fake" left shift: ignore it, and treat
 * 0xE0 0x37 / 0xE0 0xB7 as Print Screen pressed / released. */
#define KEY_EXT_FAKE_LSHIFT     0x2A
#define KEY_EXT_PRINTSCREEN     0x37
#define KEY_SEQ_PRTSC_PRESSED   { 0xE0, 0x2A, 0xE0, 0x37 }
#define KEY_SEQ_PRTSC_RELEASED  { 0xE0, 0xB7, 0xE0, 0xAA }

/* Pause has its own 0xE1 prefix, sends 6 bytes in one go and has no release
 * code. Don't decode its bytes as normal keys (0x1D, 0x45 would read as
 * left control + NumLock). */
#define KEY_PAUSE_PREFIX        0xE1
#define KEY_SEQ_PAUSE           { 0xE1, 0x1D, 0x45, 0xE1, 0x9D, 0xC5 }
#define KEY_SEQ_PAUSE_LEN       6

// Modifier bits
#define MOD_SHIFT  0x01
#define MOD_CTRL   0x02
#define MOD_ALT    0x04
#define MOD_ALTGR  0x08
#define MOD_CAPS   0x10
#define MOD_NUM    0x20

#endif // KEYCODES_H
