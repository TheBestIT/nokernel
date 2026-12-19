#ifndef PIT_H // Programmable Interval Timer
#define PIT_H

#include <stddef.h>
#include <stdint.h>

#include "kernel/include/arch/x86_64/irq.h"
#include "ports.h"

namespace PIT {
    constexpr uint32_t BASE_FREQUENCY = 1193182;

    void init(uint32_t frequency);

    uint64_t ticks();
    uint32_t frequency();

    void sleep_ms(uint32_t ms);
}

#endif // PIT_H
