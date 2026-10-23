#ifndef BLOCK_H
#define BLOCK_H

#include <stdint.h>
#include <stddef.h>

#include "lib/common/include/memory.h"
#include "lib/common/include/vector.h"

class BlockDevice {
    public:
        virtual ~BlockDevice() = default;
        virtual bool read(uint64_t lba, uint16_t count, PhysAddress buffer) = 0;
        virtual uint64_t sectors() const = 0;
        virtual uint32_t sectorSize() const { return 512; }
};

namespace Block {
    size_t count();
    size_t add(BlockDevice *device);
    BlockDevice *get(size_t index);
}

#endif // BLOCK_H