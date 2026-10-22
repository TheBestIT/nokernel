#ifndef ACPI_H
#define ACPI_H

#include <stddef.h>
#include <stdint.h>

#include "shared/boot/info.h"
#include "shared/boot/acpi.h"

namespace ACPI {
    void init(const bootinfo_t* bootInfo);
    const ACPI_HEADER *find(const char sig[4]);
    bool checksum(const void *table, size_t length);
};

#endif // ACPI_H