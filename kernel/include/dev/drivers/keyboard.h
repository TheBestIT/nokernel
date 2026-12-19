#ifndef KEYBOARD_DEV_H
#define KEYBOARD_DEV_H

#include <stdint.h>
#include <stddef.h>

#include "kernel/include/dev/ports.h"
#include "kernel/include/arch/x86_64/irq.h"

namespace Keyboard {
    void init();
}

#endif // KEYBOARD_DEV_H
