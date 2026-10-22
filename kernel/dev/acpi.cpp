#include "kernel/include/dev/acpi.h"

uint64_t NumberOfTables = 0;
uint64_t *TablePtrs = NULL;

void ACPI::init(const bootinfo_t* bootInfo) {
    ACPI_RSDP *RSDP = (ACPI_RSDP*)bootInfo->rsdp;
    ACPI_HEADER *XSDT = (ACPI_HEADER*) RSDP->XsdtAddress;

    NumberOfTables = (XSDT->Length - sizeof(ACPI_HEADER)) / sizeof(uint64_t);
    TablePtrs = (uint64_t*)((uint64_t)XSDT + sizeof(ACPI_HEADER));
}

const ACPI_HEADER* ACPI::find(const char sig[4]) {
    if (TablePtrs == NULL) return NULL;

    for (uint64_t i = 0; i < NumberOfTables; i++) {
        ACPI_HEADER *currentTable = (ACPI_HEADER*)TablePtrs[i];

        if (
            currentTable->Signature[0] == sig[0] &&
            currentTable->Signature[1] == sig[1] &&
            currentTable->Signature[2] == sig[2] &&
            currentTable->Signature[3] == sig[3]
        ) return currentTable;
    }

    return NULL;
}

bool ACPI::checksum(const void *table, size_t length) {
    const uint8_t *bytes = static_cast<const uint8_t *>(table);
    uint8_t sum = 0;
    for (size_t i = 0; i < length; i++)
        sum += bytes[i];
    return sum == 0;
}