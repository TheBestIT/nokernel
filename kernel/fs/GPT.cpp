#include "kernel/include/fs/GPT.h"
#include "kernel/include/panic.h"
#include "lib/common/include/vsnprintf.h"

// GUID on disk is mixed-endian: the first 3 groups are little-endian
static void guidToString(const uint8_t *guid, char out[37]) {
    _snprintf(out, 37, "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        guid[3], guid[2], guid[1], guid[0],
        guid[5], guid[4],
        guid[7], guid[6],
        guid[8], guid[9],
        guid[10], guid[11], guid[12], guid[13], guid[14], guid[15]);
}

vector<Partition *> GPT::scan(BlockDevice *device, uint8_t *header) {
    Header *lbaHeader = (Header *)header;
    vector<Partition *> partitions;
    
    // usually 128 entries of 128 bytes = 16 KiB = 32 sectors
    size_t totalPartitionEntries = lbaHeader->PartitionCount;
    size_t partitionEntrySize = lbaHeader->PartitionSize;
    if (totalPartitionEntries == 0 || partitionEntrySize < sizeof(PartitionEntry)) {
        kprintfwarn("Invalid Partition Entry Count or Size for disk %04x\n", lbaHeader->GUID);
        return partitions;
    }

    size_t sectorSize = device->sectorSize();
    size_t tableSize = totalPartitionEntries * partitionEntrySize;
    size_t tableSectors = ALIGN_UP(tableSize, sectorSize) / sectorSize;
    if (tableSectors > UINT16_MAX) {
        kprintfwarn("Partition Entry Table too big for disk %04x\n", lbaHeader->GUID);
        return partitions;
    }

    size_t totalFrames = ALIGN_UP(tableSectors * sectorSize, PMM::FRAME_SIZE) / PMM::FRAME_SIZE;
    PhysAddress PartitionEntriesLBAPhys = PMM::alloc_frames(totalFrames); 

    if (PartitionEntriesLBAPhys == 0) {
        kprintfwarn("PMM::alloc_frames() failed\n");
        return partitions;
    }

    uint8_t *PartitionEntriesLBAs = (uint8_t *)VMM::phys_to_virt(PartitionEntriesLBAPhys);
    if (!device->read(lbaHeader->PartitionEntriesLBA, tableSectors, PartitionEntriesLBAPhys)) {
        kprintfwarn("Couldn't read %d Partition Entries from disk %04x\n", totalPartitionEntries, lbaHeader->GUID);
        PMM::free_frames(PartitionEntriesLBAPhys, totalFrames);
        return partitions;
    }
    
    for (size_t offset = 0; offset < tableSize; offset += partitionEntrySize) {
        // check if partition is empty
        if (Mem::memcmp(&PartitionEntriesLBAs[offset], ZERO_GUID, 16) == 0) continue;

        PartitionEntry *partitionHeader = (PartitionEntry *)&PartitionEntriesLBAs[offset];
        Partition *partition = new Partition(
            device,
            partitionHeader->FirstLBA,
            partitionHeader->LastLBA - partitionHeader->FirstLBA + 1
        );

        partition->mbrType = 0;
        Mem::memcpy(partition->uniqueGUID, partitionHeader->UniqueGUID, 16);
        Mem::memcpy(partition->typeGUID, partitionHeader->TypeGUID, 16);

        Mem::memset(partition->name, 0, sizeof(partition->name));
        for (size_t i = 0; i < 36; i++) {
            char c = partitionHeader->Name[i * 2];
            if (c == 0) break;
            partition->name[i] = c;
        }

        char partitionGUID[37], diskGUID[37];
        guidToString(partitionHeader->UniqueGUID, partitionGUID);
        guidToString(lbaHeader->GUID, diskGUID);
        kprintf("Found partition '%s' (%s) in GPT device (%s). Sectors: %llu FirstLBA: %llu\n", partition->name, partitionGUID, diskGUID, partition->sectors(), partitionHeader->FirstLBA);
        partitions.push(partition);
    }

    PMM::free_frames(PartitionEntriesLBAPhys, totalFrames);
    return partitions;
}