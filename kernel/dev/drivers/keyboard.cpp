#include "kernel/include/dev/drivers/keyboard.h"
#include "kernel/include/dev/console.h"
#include "kernel/include/inputs/keycodes.h"
#include "kernel/include/inputs/keymap.h"

namespace {
    constexpr uint16_t PS2_DATA_PORT = 0x60;
    constexpr uint16_t PS2_STATUS = 0x64;

    bool disable = false;
}

void _keyboard_callback(Registers *r) {
    (void)r;

    uint8_t scancode = Port::Port8Bits().in(PS2_DATA_PORT);

    if (disable) return;

    key_event e = Keymap::generateEvent(scancode);

    if (scancode == KEY_EXTENDED_PREFIX) return; // 'e' will be invalid if scancode is extended

    if (e.codepoint != 0) rawprintf("%c", (char)e.codepoint);
}

void Keyboard::init() {
    auto port = Port::Port8Bits();

    // flush buffer
    while ((port.in(PS2_STATUS) & 0x01) != 0) port.in(PS2_DATA_PORT);

    InstallIRQHandler(1, _keyboard_callback);
}
