#ifndef GUID_PARTITION_TABLE_H
#define GUID_PARTITION_TABLE_H

#include <stdint.h>

#include "lib/common/include/vector.h"
#include "kernel/include/mm/pmm.h"
#include "kernel/include/mm/vmm.h"
#include "lib/common/include/memory.h"
#include "partition.h"

namespace GPT {
    // From: https://en.wikipedia.org/wiki/GUID_Partition_Table#Partition_table_header_(LBA_1)
    struct Header {
        uint64_t Signature; // "EFI PART"
        uint32_t Revision;
        uint32_t Size;
        uint32_t CRC32;
        uint32_t Reserved0;
        
        uint64_t CurrentLBA;
        uint64_t BackupLBA;
        uint64_t FirstUsableLBA;
        uint64_t LastUsableLBA;

        uint8_t GUID[16];

        uint64_t PartitionEntriesLBA;
        uint32_t PartitionCount;
        uint32_t PartitionSize;
        uint32_t CRC32PartitionEntries;

        uint8_t Reserved1[420]; // 420 Zero Pad
    };
    static_assert(sizeof(Header) == 512);

    struct PartitionEntry {
        uint8_t TypeGUID[16];
        uint8_t UniqueGUID[16];

        uint64_t FirstLBA;
        uint64_t LastLBA;
        
        uint64_t Flags;
        char Name[72];
    };
    static_assert(sizeof(PartitionEntry) == 128);

    constexpr uint8_t ZERO_GUID[16] = {0};

    vector<Partition *> scan(BlockDevice *device, uint8_t *header);
}


#endif // GUID_PARTITION_TABLE_H