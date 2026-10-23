#include "kernel/include/fs/partitions.h"
#include "kernel/include/dev/console.h"

namespace {
    vector<Partition *> partitions;
}

size_t Partitions::count() {
    return partitions.size();
}

Partition *Partitions::get(size_t index) {
    return partitions.get(index);
}

Partition *Partitions::find(uint8_t GUID[16]) {
    for (size_t i = 0; i < partitions.size(); i++) {
        auto *partition = partitions.get(i);
        if (partition->uniqueGUID == GUID) return partition;
    }
    return nullptr;
}

void Partitions::scan(BlockDevice *device) {
    PhysAddress physLBA0 = PMM::alloc_frame();
    PhysAddress physLBA1 = PMM::alloc_frame();

    if (physLBA0 == 0 || physLBA1 == 0) {
        kprintfwarn("PMM::alloc_frame() failed\n");
        return;
    }

    uint8_t *LBA0 = (uint8_t *)VMM::phys_to_virt(physLBA0);
    uint8_t *LBA1 = (uint8_t *)VMM::phys_to_virt(physLBA1);

    if (!device->read(0, 1, physLBA0) || !device->read(1, 1, physLBA1)) {
        kprintfwarn("Failed to read LBA0 and LBA1 while scanning device\n");
        goto cleanup;
    }

    if (LBA0[510] == 0x55 && LBA0[511] == 0xAA) { // MBR
        if (LBA0[450] == 0xEE) { // GPT (probably)
            if ( 
                LBA1[0] == 'E' &&
                LBA1[1] == 'F' &&
                LBA1[2] == 'I' &&
                LBA1[3] == ' ' &&
                LBA1[4] == 'P' &&
                LBA1[5] == 'A' &&
                LBA1[6] == 'R' &&
                LBA1[7] == 'T'
            ) { // GPT 100%
                vector<Partition *> scanned = GPT::scan(device, LBA1);
                for (size_t i = 0; i < scanned.size(); i++) partitions.push(scanned.get(i));
            } else {
                kprintfwarn("No Valid Partition Table for device\n");
                goto cleanup;
            }
        } else { // MBR
            kprintfwarn("No Valid Partition Table for device\n");
            goto cleanup;
        }
    } else {
        kprintfwarn("No Valid Partition Table for device\n");
        goto cleanup;
    }

cleanup:
    PMM::free_frame(physLBA0);
    PMM::free_frame(physLBA1);
    return;
}