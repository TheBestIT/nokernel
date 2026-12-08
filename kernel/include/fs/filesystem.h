#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stdint.h>
#include <stddef.h>

#include "partition.h"
#include "lib/common/include/vector.h"

// Generic attributes of a FileEntry. Each filesystem converts its own flags to these.
enum : uint8_t {
    FILE_DIRECTORY = 0x01,
    FILE_READ_ONLY = 0x02,
    FILE_HIDDEN    = 0x04,
    FILE_SYSTEM    = 0x08,
};

// One entry of a directory. The filesystem reads the data only when a read is requested.
struct FileEntry {
    char name[256];
    uint8_t attribs;   // FILE_* flags
    uint64_t size;     // 0 for directories
    uint64_t location; // filesystem-specific (FAT: first cluster)

    bool isDir() const { return attribs & FILE_DIRECTORY; }
};

class Filesystem {
    public:
        virtual ~Filesystem() = default;

        // Gives the entry of the root directory
        virtual bool root(FileEntry &out) = 0;

        // Adds the entries of the directory 'dir' to 'out'
        virtual bool readDir(const FileEntry &dir, vector<FileEntry> &out) = 0;

        // Reads 'size' bytes of 'file', from 'offset', into 'dst'
        virtual bool readFile(const FileEntry &file, uint64_t offset, size_t size, uint8_t *dst) = 0;

    protected:
        Filesystem(Partition *partition) : partition(partition) {}

        Partition *partition;
};

#endif // FILESYSTEM_H
