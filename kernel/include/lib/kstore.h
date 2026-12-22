#ifndef KSTORE_H
#define KSTORE_H

#include <stdint.h>
#include <stddef.h>

// atomic store operations for kernel capabilities
namespace kStore {
    enum Keys {
        DISKAVAIL     = 0xa0,
        KEYBOARDAVAIL = 0xa1,
        PITAVAIL      = 0xa2
    };

    bool set(Keys key);
    bool get(Keys key);
}

#endif // KSTORE_H
