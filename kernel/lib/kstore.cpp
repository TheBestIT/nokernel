#include "kernel/include/lib/kstore.h"
#include "lib/common/include/vector.h"

namespace {
    vector<kStore::Keys> setreg;
}

bool kStore::get(Keys key) {
    for (size_t i = 0; i < setreg.size(); i++)
        if (setreg.get(i) == key) return true;

    return false;
}

bool kStore::set(Keys key) {
    if (get(key)) return false;

    setreg.push(key);
    return true;
}
