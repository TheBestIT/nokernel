#ifndef PARTITION_H
#define PARTITION_H

#include "kernel/include/mm/pmm.h"
#include "kernel/include/mm/vmm.h"
#include "kernel/include/dev/block.h"
#include "lib/common/include/vector.h"

class Partition : public BlockDevice {
    public:
        Partition(BlockDevice *device, uint64_t firstLBA, uint64_t sectorCount) 
            : device(device), firstLBA(firstLBA), sectorCount(sectorCount) {}
        
        bool read(uint64_t lba, uint16_t count, PhysAddress buffer) override {
            return this->device->read(firstLBA + lba, count, buffer);
        };
        uint64_t sectors() const override { return this->sectorCount; }
        virtual uint32_t sectorSize() const { return device->sectorSize(); }

        uint8_t uniqueGUID[16];
        uint8_t typeGUID[16]; // GPT; 0 for MBR
        uint8_t mbrType; // MBR; 0 for GPT
        char name[72];

    private:
        BlockDevice *device;
        uint64_t firstLBA;
        uint64_t sectorCount;
};

#endif //PARTITION_H
