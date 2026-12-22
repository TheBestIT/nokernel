#include "kernel/include/dev/PIT.h"
#include "kernel/include/lib/kstore.h"
#include "kernel/include/scheduler/scheduler.h"

namespace {
    constexpr uint16_t PIT_CHANNEL0 = 0x40;
    constexpr uint16_t PIT_COMMAND  = 0x43;

    constexpr uint8_t PIT_CH0_LOHI_SQUARE = 0b00'11'011'0;

    volatile uint64_t tick_count = 0;
    uint32_t actual_frequency = 0;
}

void _tick(Registers *r) {
    (void)r;
    tick_count = tick_count + 1;
    Scheduler::_tick();
}

void PIT::init(uint32_t frequency) {
    uintptr_t eflags;
    asm volatile("pushf\n\tpop %0\n\tcli" : "=r"(eflags) : : "memory");

    uint32_t divisor = (frequency == 0) ? 65536 : (BASE_FREQUENCY + frequency / 2) / frequency;
    if (divisor < 2)     divisor = 2;
    if (divisor > 65536) divisor = 65536;
    actual_frequency = (BASE_FREQUENCY + divisor / 2) / divisor;

    auto port = Port::Port8Bits();
    port.out(PIT_CH0_LOHI_SQUARE, PIT_COMMAND);
    port.out(static_cast<uint8_t>(divisor & 0xFF), PIT_CHANNEL0);
    port.out(static_cast<uint8_t>((divisor >> 8) & 0xFF), PIT_CHANNEL0);

    InstallIRQHandler(0, _tick);

    asm volatile("push %0\n\tpopf" : : "r"(eflags) : "memory", "cc");

    kStore::set(kStore::Keys::PITAVAIL);
}


uint64_t PIT::ticks() { return tick_count; }
uint32_t PIT::frequency() { return actual_frequency; }

void PIT::sleep_ms(uint32_t ms) {
    uint64_t needed = (ms / 1000) * actual_frequency + ((ms % 1000) * actual_frequency + 999) / 1000;
    uint64_t start = tick_count;

    while (tick_count - start < needed) {
        asm volatile("hlt");
    }
}
