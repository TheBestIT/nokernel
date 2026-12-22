#include "kernel/include/lib/kstore.h"

namespace {
    constexpr size_t MAX_KEYS = 256;
    bool setreg[MAX_KEYS];
}

bool kStore::get(Keys key) {
    if ((size_t)key >= MAX_KEYS) return false;
    return setreg[key];
}

bool kStore::set(Keys key) {
    if ((size_t)key >= MAX_KEYS || setreg[key]) return false;

    setreg[key] = true;
    return true;
}
