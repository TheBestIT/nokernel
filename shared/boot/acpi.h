#ifndef COMMON_EFI_ACPI_H
#define COMMON_EFI_ACPI_H

#include <stdint.h>

typedef struct  {
    char Signature[4]; // MCFG
    uint32_t Length;
    uint8_t Revision;
    uint8_t Checksum;
    char OemId[6];
    char OemTableId[8];
    uint32_t OemRevision;
    uint32_t CreatorId;
    uint32_t CreatorRevision;
} __attribute__((packed)) ACPI_HEADER;
static_assert(sizeof(ACPI_HEADER) == 36);

typedef struct {
    char Signature[8]; // "RSD PTR "
    uint8_t Checksum;
    char OemId[6];
    uint8_t Revision;
    uint32_t RsdtAddress;
    uint32_t Length;
    uint64_t XsdtAddress;
    uint8_t ExtendedChecksum;
    uint8_t Reserved[3];
} __attribute__((packed)) ACPI_RSDP;

typedef struct {
    uint64_t BaseAddress;
    uint16_t PciSegmentGroup;
    uint8_t StartBusNumber;
    uint8_t EndBusNumber;
    uint32_t Reserved;
} __attribute__((packed)) MCFG_CONFIG_ENTRY;

typedef struct  {
    ACPI_HEADER Header;
    uint64_t Reserved;
    MCFG_CONFIG_ENTRY Entries[];
} __attribute__((packed)) MCFG_TABLE;

#endif // COMMON_EFI_ACPI_H