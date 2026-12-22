#include "kernel/include/scheduler/scheduler.h"
#include "kernel/include/lib/kstore.h"

namespace {
    struct ScheduledEvent {
        uint64_t _internalCounter = 0;
        bool active = false;
        bool registered = false;
        Scheduler::Event event = {};
    };

    // Stops the interrupts while the buffer changes, because _tick reads it from IRQ0.
    // The destructor restores the previous state of the interrupts.
    class InterruptGuard {
        uintptr_t rflags;

        public:
            InterruptGuard() { asm volatile("pushf\n\tpop %0\n\tcli" : "=r"(rflags) : : "memory"); }
            ~InterruptGuard() { asm volatile("push %0\n\tpopf" : : "r"(rflags) : "memory", "cc"); }
    };

    vector<ScheduledEvent> eventBuffer;
    bool eventExists(size_t eventIndex) {
        if (eventIndex >= eventBuffer.size()) return false;
        return eventBuffer.get(eventIndex).registered;
    }
}

bool Scheduler::getEvent(size_t eventIndex, Scheduler::Event &out) {
    InterruptGuard guard;
    if (!eventExists(eventIndex)) return false;
    out = eventBuffer.get(eventIndex).event;
    return true;
}

int Scheduler::registerEvent(Event event) {
    if (!kStore::get(kStore::Keys::PITAVAIL)) return -1;

    ScheduledEvent wrapper;
    wrapper.registered = true;
    wrapper.event = event;

    InterruptGuard guard;
    eventBuffer.push(wrapper);
    return eventBuffer.size()-1;
}

bool Scheduler::unregisterEvent(size_t eventIndex) {
    InterruptGuard guard;
    if (!eventExists(eventIndex)) return false;
    ScheduledEvent e;

    eventBuffer.set(e, eventIndex);

    return true;
}

bool Scheduler::activateEvent(size_t eventIndex) {
    InterruptGuard guard;
    if (!eventExists(eventIndex)) return false;
    ScheduledEvent e = eventBuffer.get(eventIndex);

    e.active = true;
    e._internalCounter = e.event.time_ms;
    eventBuffer.set(e, eventIndex);
    return true;
}

bool Scheduler::deactivateEvent(size_t eventIndex) {
    InterruptGuard guard;
    if (!eventExists(eventIndex)) return false;
    ScheduledEvent e = eventBuffer.get(eventIndex);

    e.active = false;
    eventBuffer.set(e, eventIndex);
    return true;
}

void Scheduler::_tick() {
    for (size_t eventIndex = 0; eventIndex < eventBuffer.size(); eventIndex++) {
        if (!eventExists(eventIndex)) continue;

        auto scheduledEvent = eventBuffer.get(eventIndex);
        if (!scheduledEvent.active) continue;

        if (scheduledEvent._internalCounter > 0) scheduledEvent._internalCounter--;
        bool expired = scheduledEvent._internalCounter == 0;
        if (expired) {
            if (!scheduledEvent.event.repeats) scheduledEvent.active = false;
            else scheduledEvent._internalCounter = scheduledEvent.event.time_ms;
        }

        eventBuffer.set(scheduledEvent, eventIndex);
        if (expired) scheduledEvent.event.handler();
    }
}
