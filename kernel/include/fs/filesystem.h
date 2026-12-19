#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stdint.h>
#include <stddef.h>

#include "partition.h"
#include "lib/common/include/vector.h"

// One entry of a directory. The filesystem reads the data only when a read is requested.
struct FileEntry {
    char name[256];
    uint8_t attribs;  // FILE_* flags
    uint64_t size = 0;    // 0 for directories
    uint32_t location; // filesystem-specific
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

        // Gets a child dir/file from a parent directory and puts its entry in &out
        virtual bool getDirChild(const FileEntry &rootDir, const char name[256], FileEntry &out) = 0;

    protected:
        Filesystem(Partition *partition) : partition(partition) {}

        Partition *partition;

};

#endif // FILESYSTEM_H
