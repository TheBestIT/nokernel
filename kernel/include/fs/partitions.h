#ifndef PARTITIONS_H
#define PARTITIONS_H

#include <stdint.h>
#include "kernel/include/mm/pmm.h"
#include "kernel/include/mm/vmm.h"
#include "kernel/include/dev/block.h"
#include "lib/common/include/vector.h"
#include "GPT.h"
#include "partition.h"

namespace Partitions {
    void scan(BlockDevice *device);
    size_t count();
    Partition *get(size_t index);
    Partition *find(uint8_t GUID[16]);
}

#endif // PARTITIONS_H