#ifndef FAT_H
#define FAT_H

#include <stddef.h>
#include <stdint.h>

#include "filesystem.h"
#include "partition.h"
#include "kernel/include/mm/pmm.h"
#include "kernel/include/mm/vmm.h"
#include "lib/common/include/stdlib.h"

class FAT32Filesystem;

namespace FAT {
    struct [[gnu::packed]] BPB {
        uint8_t Jump[3];
        char OEMName[8];

        uint16_t BytesPerSec;
        uint8_t SecPerClus;
        uint16_t RsvdSecCnt;

        uint8_t NumFATs;
        uint16_t RootEntCnt;
        uint16_t TotSec16;

        uint8_t Media;
        uint16_t FATSz16;
        uint16_t SecPerTrk;
        uint16_t NumHeads;

        uint32_t HiddSec;
        uint32_t TotSec32;
    };
    static_assert(sizeof(BPB) == 36);

    struct [[gnu::packed]] BS16 {
        BPB bpb;

        uint8_t DrvNum;

        uint8_t Reserved1;

        uint8_t BootSig;
        uint32_t VolID;
        char VolLabel[11];

        uint64_t FilSysType;
        uint8_t BootCode[448];

        uint8_t Signature[2];
    };
    static_assert(sizeof(BS16) == 512);

    struct [[gnu::packed]] BS32 {
        BPB bpb;

        uint32_t FATSz32;
        uint8_t ExtFlags[2];
        uint8_t FSVer[2];

        uint32_t RootClus;
        uint8_t FSInfo[2];
        uint8_t BkBootSec[2];

        uint8_t Reserved[12];

        uint8_t DrvNum;

        uint8_t Reserved1;

        uint8_t BootSig;
        uint32_t VolID;
        char VolLabel[11];

        uint64_t FilSysType;
        uint8_t BootCode[420];

        uint8_t Signature[2];
    };
    static_assert(sizeof(BS32) == 512);

    enum : uint8_t {
        ENTRY_EMPTY           = 0x00,
        ENTRY_DELETED         = 0x0E,

        ATTR_READ_ONLY       = 0x01,
        ATTR_HIDDEN          = 0x02,
        ATTR_SYSTEM          = 0x04,
        ATTR_VOLUME_LABEL    = 0x08,
        ATTR_DIRECTORY       = 0x10,
        ATTR_ARCHIVE         = 0x20,
        ATTR_LONG_NAME       = 0x0F, // made by OR-ing the other ATTR flags

        NTRES_LOWER_BASE = 0x08,
        NTRES_LOWER_EXT  = 0x10,

        LFN_LAST_ENTRY = 0x40
    };

    struct [[gnu::packed]] ShortEntry {
        char Name[11]; // 8 + 3
        uint8_t Attribs;
        uint8_t NTRes;

        uint8_t CrtTimeTenth;
        uint16_t CrtTime;
        uint16_t CrtDate;
        uint16_t LstAccDate;

        uint16_t FstClusterHIGH;

        uint16_t WrtTime;
        uint16_t WrtDate;

        uint16_t FstClusterLOW;

        uint32_t FileSize; // 0 for dirs
    };
    static_assert(sizeof(ShortEntry) == 32);

    struct [[gnu::packed]] LFNEntry { // Long File Name (0x0B & 0x0F)
        uint8_t Ord;
        char Name1[10]; // Characters 1–5 (UTF-16LE)

        uint8_t Attr; // 0x0F
        uint8_t Type; // 0

        uint8_t Checksum;
        char Name2[12]; // Characters 6–11 (UTF-16LE)

        uint16_t FstClusterLOW; // 0

        char Name3[4]; // Characters 12–13 (UTF-16LE)
    };
    static_assert(sizeof(LFNEntry) == 32);

    FAT32Filesystem *parse32(Partition *partition, uint8_t *partitionLBA0, const uint8_t uniqueGUID[16], const char name[72]);
}

class FAT32Filesystem : public Filesystem {
    public:
        FAT32Filesystem(Partition *partition, const FAT::BS32 *bootSector, const uint8_t uniqueGUID[16], const char name[72]);

        bool root(FileEntry &out) override;
        bool readDir(const FileEntry &dir, vector<FileEntry> &out) override;
        bool getDirChild(const FileEntry &rootDir, const char name[256], FileEntry &out) override;
        bool readFile(const FileEntry &file, uint64_t offset, size_t size, uint8_t *dst) override;
    private:
        // Gives the next cluster of the chain from the FAT (>= 0x0FFFFFF8 is the end)
        uint32_t nextCluster(uint32_t cluster);

        // Gives the first sector of 'cluster': dataStart + (cluster - 2) * secPerClus
        uint64_t clusterToSector(uint32_t cluster) const;

        // Reads all the sectors of 'cluster' into 'buffer'
        bool readCluster(uint32_t cluster, PhysAddress buffer);

        // Converts the 8.3 name of a ShortEntry to "NAME.EXT"
        static void shortName(const FAT::ShortEntry *entry, char *out);

        // Calculates the LFN checksum of an 11-byte short name
        static uint8_t lfnChecksum(const char name[11]);

        static bool isDir(const FileEntry &file);

        uint8_t _uniqueGUID[16];
        char _name[72];

        // Layout of the partition, in sectors relative to partition LBA 0
        uint32_t bytesPerSec;
        uint32_t secPerClus;
        uint32_t fatStart;   // = RsvdSecCnt
        uint32_t fatSz;      // sectors in one FAT
        uint32_t numFATs;
        uint32_t dataStart;  // first sector of cluster 2
        uint32_t rootClus;
        uint32_t clusters;   // number of data clusters
};

#endif // FAT_H
