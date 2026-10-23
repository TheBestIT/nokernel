#include "kernel/include/dev/block.h"

namespace {
    vector<BlockDevice *> devices;
}

size_t Block::count() {
    return devices.size();
}

size_t Block::add(BlockDevice *device) {
    devices.push(device);
    return devices.size() - 1;
}

BlockDevice *Block::get(size_t index) {
    return devices.get(index);
}