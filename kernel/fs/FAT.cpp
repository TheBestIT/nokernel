#include "kernel/include/fs/FAT.h"
#include "fs/filesystem.h"
#include "fs/partition.h"
#include "mm/pmm.h"
#include "lib/common/include/vector.h"

uint8_t FAT32Filesystem::lfnChecksum(const char name[11]) {
    uint8_t sum = 0;
    for (int i = 0; i < 11; i++)
        sum = ((sum & 1) << 7) + (sum >> 1) + (uint8_t)name[i];
    return sum;
}

void FAT32Filesystem::shortName(const FAT::ShortEntry *se, char *out) {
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

uint32_t FAT32Filesystem::nextCluster(uint32_t cluster) {
    if (cluster >= 2 && cluster < 0x0FFFFFF8) return cluster + 1;
    return 0;
}

uint64_t FAT32Filesystem::clusterToSector(uint32_t cluster) const {
    return this->dataStart + (uint64_t)(cluster - 2) * this->secPerClus;
}

bool FAT32Filesystem::readCluster(uint32_t cluster, PhysAddress buffer) {
    if (!partition->read(clusterToSector(cluster), 1, buffer)) return false;
    return true;
}

bool FAT32Filesystem::isDir(const FileEntry &file) {
    return file.attribs & FAT::ATTR_DIRECTORY;
}

FAT32Filesystem::FAT32Filesystem(Partition *partition, const FAT::BS32 *bootSector, const uint8_t uniqueGUID[16], const char name[72]) : Filesystem(partition) {
    uint32_t totSec = bootSector->bpb.TotSec16 ? bootSector->bpb.TotSec16 : bootSector->bpb.TotSec32;
    uint32_t rootSecs = (bootSector->bpb.RootEntCnt * 32 + bootSector->bpb.BytesPerSec - 1) / bootSector->bpb.BytesPerSec;


    this->bytesPerSec = bootSector->bpb.BytesPerSec;
    this->secPerClus = bootSector->bpb.SecPerClus;
    this->fatStart = bootSector->bpb.RsvdSecCnt;
    this->fatSz = bootSector->bpb.FATSz16 ? bootSector->bpb.FATSz16 : bootSector->FATSz32;
    this->numFATs = bootSector->bpb.NumFATs;
    this->dataStart = bootSector->bpb.RsvdSecCnt + bootSector->bpb.NumFATs * fatSz + rootSecs;
    this->rootClus = bootSector->RootClus;
    this->clusters = (totSec - dataStart) / bootSector->bpb.SecPerClus;

    Mem::memcpy(this->_uniqueGUID, uniqueGUID, sizeof(this->_uniqueGUID));
    Mem::memcpy(this->_name, name, sizeof(this->_name));
}

bool FAT32Filesystem::root(FileEntry &out) {
    if (this->clusters <= 65525) return false; // invalid FAT32 cluster count
    out.attribs = FAT::ATTR_DIRECTORY;
    Mem::memcpy(out.name, "/\0", 2);
    out.location = this->rootClus;
    return true;
}

bool FAT32Filesystem::readDir(const FileEntry &dir, vector<FileEntry> &out) {
    if (!isDir(dir)) return false; // not a directory

    // read file list header
    PhysAddress clusterPhys = PMM::alloc_frame();
    if (clusterPhys == 0) return false;
    uint8_t *cluster = (uint8_t *)VMM::phys_to_virt(clusterPhys);

    uint32_t entriesPerSector = this->bytesPerSec / 32;

    // loaded whole directory cluster to memory
    uint32_t clusterLocation = dir.location;
    if (!this->readCluster(clusterLocation, clusterPhys)) return false; // failed to read

    char lfnName[256];
    bool lfnValid = false;
    uint8_t lfnChecksumVal = 0;
    uint8_t lfnExpected = 0;

    for (uint32_t s = 0; s < this->secPerClus; s++) {
        uint8_t *sector = cluster + s * this->bytesPerSec;

        for (uint32_t i = 0; i < entriesPerSector; i++) {
            const uint8_t *e = sector + i * 32;
            if (e[0] == FAT::ENTRY_EMPTY) goto done; // all next entries are empty
            if (e[0] == FAT::ENTRY_DELETED) {
                lfnValid = false;
                continue;
            }
            if (e[0x0B] == FAT::ATTR_LONG_NAME) {
                const FAT::LFNEntry *lfn = (const FAT::LFNEntry *)e;
                uint8_t n = lfn->Ord & 0x1F;

                if (lfn->Ord & FAT::LFN_LAST_ENTRY) { // new entry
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
            const FAT::ShortEntry *se = (const FAT::ShortEntry *)e;
            bool useLong = lfnValid && lfnExpected == 0 && lfnChecksum(se->Name) == lfnChecksumVal;
            lfnValid = false;

            if (se->Attribs & FAT::ATTR_VOLUME_LABEL) continue;

            uint32_t first = ((uint32_t)se->FstClusterHIGH << 16) | se->FstClusterLOW;

            FileEntry fe;
            if (useLong) Mem::memcpy(fe.name, lfnName, sizeof(lfnName));
            else shortName(se, fe.name);
            fe.attribs = se->Attribs;
            fe.location = first;
            fe.size = se->FileSize;
            out.push(fe);
        }
    }

    done:
        PMM::free_frame(clusterPhys);
        return true;
}

bool FAT32Filesystem::getDirChild(const FileEntry &rootDir, const char name[256], FileEntry &out) {
    if (!this->isDir(rootDir)) return false;

    vector<FileEntry> rootDirList;
    this->readDir(rootDir, rootDirList);

    size_t nameLen = strlen(name);
    size_t childIndex = rootDirList.size();

    for (size_t i = 0; i < rootDirList.size(); i++) {
        FileEntry fe = rootDirList.get(i);
        bool check = (Mem::memcmp(fe.name, name, nameLen) == 0);
        if (check) {
            childIndex = i;
            break;
        }
    }

    if (childIndex == rootDirList.size()) return false; // not found

    out = rootDirList.get(childIndex);
    return true;
}

bool FAT32Filesystem::readFile(const FileEntry &file, uint64_t offset, size_t size, uint8_t *dst) {
    if (this->isDir(file)) return false;

    // 1 cluster is this->secPerClus * this->bytesPerSec

    size_t bytesPerCluster = this->secPerClus * this->bytesPerSec;

    PhysAddress fileClusterPhys = PMM::alloc_frame();
    if (fileClusterPhys == 0) return false;
    uint8_t *fileClusterAddr = (uint8_t *)VMM::phys_to_virt(fileClusterPhys);

    size_t trueFileSize = math::min(file.size, size);

    // read loop
    size_t clustersToRead = ALIGN_UP(trueFileSize, bytesPerCluster) / bytesPerCluster;
    size_t remainingToRead = trueFileSize;

    for (size_t clusterOffset = 0; clusterOffset < clustersToRead && remainingToRead != 0; clusterOffset++) {
        if (!this->readCluster(file.location + clusterOffset, fileClusterPhys)) return false;

        size_t toRead = remainingToRead >= bytesPerCluster ? math::min(trueFileSize, bytesPerCluster) : remainingToRead;
        Mem::memcpy(dst + (trueFileSize - remainingToRead), fileClusterAddr, toRead);
        remainingToRead -= toRead;
    }

    PMM::free_frame(fileClusterPhys);
    return true;
};

FAT32Filesystem *FAT::parse32(Partition *partition, uint8_t *partitionLBA0, const uint8_t uniqueGUID[16], const char name[72]) {
    BS32 *PartitionBS32 = (BS32 *)partitionLBA0; // FAT32 Boot sector of Partition (512 bytes)
    FAT32Filesystem *fs = new FAT32Filesystem(partition, PartitionBS32, uniqueGUID, name);
    return fs;
}
