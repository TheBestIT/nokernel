#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stddef.h>
#include <stdint.h>

#include "lib/common/include/vector.h"

#define SECTOMS(sec) (sec * 1000)

namespace Scheduler {
    struct Event {
        uint64_t time_ms;
        bool repeats;
        void (*handler)();
    };

    void _tick();

    int registerEvent(Event event); // Returns index of event in the Event Buffer
    bool unregisterEvent(size_t eventIndex);

    bool activateEvent(size_t eventIndex);
    bool deactivateEvent(size_t eventIndex);

    bool getEvent(size_t eventIndex, Scheduler::Event &out);
}

#endif // SCHEDULER_H
