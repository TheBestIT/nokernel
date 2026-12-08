#include "kernel/include/fs/FAT.h"
#include "fs/filesystem.h"
#include "kernel/include/dev/console.h"
#include "mm/pmm.h"
#include "lib/common/include/vector.h"

static uint8_t lfnChecksum(const char name[11]) {
    uint8_t sum = 0;
    for (int i = 0; i < 11; i++)
        sum = ((sum & 1) << 7) + (sum >> 1) + (uint8_t)name[i];
    return sum;
}

static void shortName(const FAT::ShortEntry *se, char *out) {
    int p = 0;
    for (int i = 0; i < 8 && se->Name[i] != ' '; i++) {
        char c = se->Name[i];
        if (i == 0 && (uint8_t)c == 0x05) c = (char)0xE5;
        if ((se->NTRes & FAT::NTRES_LOWER_BASE) && c >= 'A' && c <= 'Z') c += 32;
        out[p++] = c;
    }
    if (se->Name[8] != ' ') {
        out[p++] = '.';
        for (int i = 8; i < 11 && se->Name[i] != ' '; i++) {
            char c = se->Name[i];
            if ((se->NTRes & FAT::NTRES_LOWER_EXT) && c >= 'A' && c <= 'Z') c += 32;
            out[p++] = c;
        }
    }
    out[p] = '\0';
}

FAT32Filesystem *FAT::parse32(Partition *partition, uint8_t *partitionLBA0) {
    BS32 *PartitionBS32 = (BS32 *)partitionLBA0; // FAT32 Boot sector of Partition (512 bytes)

    uint32_t totSec = PartitionBS32->bpb.TotSec16 ? PartitionBS32->bpb.TotSec16 : PartitionBS32->bpb.TotSec32;
    uint32_t fatSz = PartitionBS32->bpb.FATSz16 ? PartitionBS32->bpb.FATSz16 : PartitionBS32->FATSz32;
    uint32_t rootSecs = (PartitionBS32->bpb.RootEntCnt * 32 + PartitionBS32->bpb.BytesPerSec - 1) / PartitionBS32->bpb.BytesPerSec;

    uint32_t dataStart = PartitionBS32->bpb.RsvdSecCnt + PartitionBS32->bpb.NumFATs * fatSz + rootSecs;
    uint32_t clusters = (totSec - dataStart) / PartitionBS32->bpb.SecPerClus;

    if (clusters <= 65525) return nullptr; // invalid FAT32 cluster count

    // read file list header
    PhysAddress sectorPhys = PMM::alloc_frame();
    if (sectorPhys == 0) return nullptr;
    uint8_t *sector = (uint8_t *)VMM::phys_to_virt(sectorPhys);

    // TODO: finish implementing
    uint32_t entriesPerSector = PartitionBS32->bpb.BytesPerSec / 32;
    uint32_t cluster = PartitionBS32->RootClus;
    uint32_t guard = 0;

    char lfnName[256];
    bool lfnValid = false;
    uint8_t lfnChecksumVal = 0;
    uint8_t lfnExpected = 0;

    vector<FileEntry> files;

    while (cluster >= 2 && cluster < 0x0FFFFFF8 && guard++ < clusters) {
        for (uint32_t s = 0; s < PartitionBS32->bpb.SecPerClus; s++) {
            if (!partition->read(dataStart + (uint64_t)(cluster - 2) * PartitionBS32->bpb.SecPerClus + s, 1, sectorPhys)) return nullptr;

            for (uint32_t i = 0; i < entriesPerSector; i++) {
                const uint8_t *e = sector + i * 32;
                if (e[0] == ENTRY_EMPTY) goto done; // all next entries are empty
                if (e[0] == ENTRY_DELETED) {
                    lfnValid = false;
                    continue;
                }
                if (e[0x0B] == ATTR_LONG_NAME) {
                    const LFNEntry *lfn = (const LFNEntry *)e;
                    uint8_t n = lfn->Ord & 0x1F;

                    if (lfn->Ord & LFN_LAST_ENTRY) { // new entry
                        Mem::memset(lfnName, 0, sizeof(lfnName));
                        lfnChecksumVal = lfn->Checksum;
                        lfnExpected = n;
                        lfnValid = (n >= 1 && n <= 20);
                    }

                    if (!lfnValid || n != lfnExpected || lfn->Checksum != lfnChecksumVal) {
                        lfnValid = false;
                        continue;
                    }

                    const uint8_t *parts[3] = {
                        (const uint8_t *)lfn->Name1,
                        (const uint8_t *)lfn->Name2,
                        (const uint8_t *)lfn->Name3
                    };

                    const int counts[3] = { 5, 6, 2 };

                    int pos = (n - 1) * 13;
                    for (int p = 0; p < 3; p++)
                        for (int c = 0; c < counts[p]; c++, pos++) {
                            uint16_t ch = parts[p][c * 2] | (parts[p][c * 2 + 1] << 8);
                            if (ch == 0x0000 || ch == 0xFFFF) continue;
                            if (pos < 255) lfnName[pos] = (ch < 0x80) ? (char)ch : '?';
                        }

                    lfnExpected--;
                    continue;
                }

                // ShortEntry
                const ShortEntry *se = (const ShortEntry *)e;
                bool useLong = lfnValid && lfnExpected == 0 && lfnChecksum(se->Name) == lfnChecksumVal;
                lfnValid = false;

                if (se->Attribs & ATTR_VOLUME_LABEL) continue;

                uint32_t first = ((uint32_t)se->FstClusterHIGH << 16) | se->FstClusterLOW;

                FileEntry fe;
                if (useLong) Mem::memcpy(fe.name, lfnName, sizeof(lfnName));
                else shortName(se, fe.name);
                fe.attribs = se->Attribs;
                fe.location = first;
                fe.size = se->FileSize;
                files.push(fe);
            }
        }
    }

done:
    for (size_t i = 0; i < files.size(); i++) {
        FileEntry fe = files.get(i);
        kprintf("%s -> Size: %llu, Attribs: %#x, Location: %llu\n", fe.name, fe.size, fe.attribs, fe.location);
    }
    PMM::free_frame(sectorPhys);
    return nullptr;
}
