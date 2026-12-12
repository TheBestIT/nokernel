#include "kernel/include/fs/GPT.h"
#include "kernel/include/panic.h"
#include "lib/common/include/vsnprintf.h"
#include "lib/common/include/math.h"

namespace {
    vector<FAT32Filesystem *> FAT32FS;
}

size_t FAT32_Filesystems::count() {
    return FAT32FS.size();
}

FAT32Filesystem *FAT32_Filesystems::get(size_t index) {
    return FAT32FS.get(index);
}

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

        char partitionGUID[37], diskGUID[37], partitionTypeGUID[37];
        guidToString(partitionHeader->UniqueGUID, partitionGUID);
        guidToString(lbaHeader->GUID, diskGUID);
        guidToString(partition->typeGUID, partitionTypeGUID);
        kprintf("Found partition '%s' (%s) in GPT device (%s). Sectors: %llu FirstLBA: %llu\n", partition->name, partitionGUID, diskGUID, partition->sectors(), partitionHeader->FirstLBA);

        // identify partition
        if (Mem::memcmp(partition->typeGUID, ESP_GUID, 16) == 0) { // it's an EFI System Partition, either FAT32/FAT16/FAT12
            // get first sector
            PhysAddress PartitionLBA0Phys = PMM::alloc_frame();
            if (PartitionLBA0Phys == 0) {
                kprintfwarn("PMM::alloc_frame() failed. Stopping Indexing.\n");
                break;
            }

            uint8_t *PartitionLBA0 = (uint8_t *)VMM::phys_to_virt(PartitionLBA0Phys);
            if (!partition->read(0, 1, PartitionLBA0Phys)) { // this is partitionHeader->FirstLBA + 0
                kprintfwarn("Couldn't read first LBA of partition. Skipping.\n");
                PMM::free_frame(PartitionLBA0Phys);
                continue;
            }

            // check mbr signature, must be hex 0x55AA
            if (PartitionLBA0[510] != 0x55 || PartitionLBA0[511] != 0xAA) {
                kprintfwarn("Missing MBR Signature. Skipping.\n");
                PMM::free_frame(PartitionLBA0Phys);
                continue;
            }

            // check jump at first 3 bytes (either EB .. 09 or E9 .. ..)
            if (
                !(PartitionLBA0[0] == 0xEB && PartitionLBA0[2] == 0x90) &&
                !(PartitionLBA0[0] == 0xE9)
            ) {
                kprintfwarn("Missing FATxx Jump. Skipping.\n");
                PMM::free_frame(PartitionLBA0Phys);
                continue;
            }

            // read header
            FAT::BPB *PartitionLBA0BPB = (FAT::BPB *)PartitionLBA0;

            // check values
            if (
                !(
                    PartitionLBA0BPB->BytesPerSec == 512  ||
                    PartitionLBA0BPB->BytesPerSec == 1024 ||
                    PartitionLBA0BPB->BytesPerSec == 2048 ||
                    PartitionLBA0BPB->BytesPerSec == 4096
                )
            ) {
                kprintfwarn("Invalid BytesPerSec in Partition BPB. Skipping.\n");
                PMM::free_frame(PartitionLBA0Phys);
                continue;
            }

            if (!math::isPowerOfTwo(PartitionLBA0BPB->SecPerClus)) {
                kprintfwarn("Invalid SecPerClus in Partition BPB. Skipping.\n");
                PMM::free_frame(PartitionLBA0Phys);
                continue;
            }

            if (!(PartitionLBA0BPB->NumFATs >= 1 && PartitionLBA0BPB->RsvdSecCnt >= 1)) {
                kprintfwarn("Invalid NumFATs or RsvdSecCnt values. Skipping.\n");
                PMM::free_frame(PartitionLBA0Phys);
                continue;
            }

            // valid FATxx!!!
            if (PartitionLBA0BPB->FATSz16 == 0) { // FAT32
                FAT32Filesystem *fs = FAT::parse32(partition, PartitionLBA0, partitionHeader->UniqueGUID, partitionHeader->Name);
                FAT32FS.push(fs);
            } else { // FAT16/12

            }

            PMM::free_frame(PartitionLBA0Phys);
        } else {
            kprintfwarn("No valid parser for Partition GUID: %s. Skipping.\n", partitionTypeGUID);
            continue;
        }

        partitions.push(partition);
    }

    PMM::free_frames(PartitionEntriesLBAPhys, totalFrames);
    return partitions;
}
