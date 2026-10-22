#ifndef DRIVER_AHCI_H
#define DRIVER_AHCI_H

#include "kernel/include/dev/pci.h"
#include "kernel/include/mm/vmm.h"
#include "kernel/include/mm/pmm.h"
#include "lib/common/include/memory.h"
#include "lib/common/include/vector.h"

namespace AHCI {
    struct HBA_PORT {
        uint32_t clb;        // 0x00 Command List Base (1 KiB aligned)
        uint32_t clbu;       // 0x04 Command List Base, upper 32 bits
        uint32_t fb;         // 0x08 FIS Base (256 B aligned)
        uint32_t fbu;        // 0x0C FIS Base, upper 32 bits
        uint32_t is;         // 0x10 Interrupt Status
        uint32_t ie;         // 0x14 Interrupt Enable
        uint32_t cmd;        // 0x18 Command and Status: ST, FRE, FR, CR
        uint32_t rsv0;       // 0x1C
        uint32_t tfd;        // 0x20 Task File Data: BSY, DRQ, ERR
        uint32_t sig;        // 0x24 Signature: 0x00000101 = SATA disk
        uint32_t ssts;       // 0x28 SATA Status: DET in bits 3..0
        uint32_t sctl;       // 0x2C SATA Control
        uint32_t serr;       // 0x30 SATA Error
        uint32_t sact;       // 0x34 SATA Active (NCQ)
        uint32_t ci;         // 0x38 Command Issue: one bit for each slot
        uint32_t sntf;       // 0x3C SATA Notification
        uint32_t fbs;        // 0x40 FIS-based Switching
        uint32_t rsv1[11];   // 0x44..0x6F
        uint32_t vendor[4];  // 0x70..0x7F
    };
    static_assert(sizeof(HBA_PORT) == 0x80);

    struct HBA_MEMORY {
        uint32_t cap;        // 0x00 Capabilities: NP, NCS, S64A
        uint32_t ghc;        // 0x04 Global Host Control: AE (bit 31), HR (bit 0)
        uint32_t is;         // 0x08 Interrupt Status: one bit for each port
        uint32_t pi;         // 0x0C Ports Implemented: one bit for each port
        uint32_t vs;         // 0x10 Version
        uint32_t ccc_ctl;    // 0x14 Command Completion Coalescing Control
        uint32_t ccc_pts;    // 0x18 Command Completion Coalescing Ports
        uint32_t em_loc;     // 0x1C Enclosure Management Location
        uint32_t em_ctl;     // 0x20 Enclosure Management Control
        uint32_t cap2;       // 0x24 Extended Capabilities: BOH (bit 0)
        uint32_t bohc;       // 0x28 BIOS/OS Handoff Control
        uint8_t  rsv[0x74];  // 0x2C..0x9F
        uint8_t  vendor[0x60]; // 0xA0..0xFF
        HBA_PORT ports[32];  // 0x100, port i at 0x100 + i * 0x80
    };
    static_assert(sizeof(HBA_MEMORY) == 0x1100);

    struct HBA_CMD_HEADER {
        uint16_t flags;   // bits 4..0 CFL: FIS length in dwords (5)
                        // bit 6 W: 1 = write to disk, 0 = read
        uint16_t prdtl;   // number of PRDT entries in the Command Table
        uint32_t prdbc;   // the controller writes the bytes it transferred
        uint32_t ctba;    // Command Table address (128 B aligned)
        uint32_t ctbau;   // Command Table address, upper 32 bits
        uint32_t rsv[4];
    };
    static_assert(sizeof(HBA_CMD_HEADER) == 32);

    struct HBA_PRDT_ENTRY {
        uint32_t dba;     // data buffer address (2 B aligned)
        uint32_t dbau;    // data buffer address, upper 32 bits
        uint32_t rsv;
        uint32_t dbc;     // bits 21..0: byte count - 1 (max 4 MiB), bit 31: interrupt on completion
    };
    static_assert(sizeof(HBA_PRDT_ENTRY) == 16);

    struct HBA_CMD_TABLE {
        uint8_t cfis[64];             // 0x00 Command FIS
        uint8_t acmd[16];             // 0x40 ATAPI command (CD-ROM only)
        uint8_t rsv[48];              // 0x50
        HBA_PRDT_ENTRY prdt[8];       // 0x80 Physical Region Descriptor Table
    };
    static_assert(sizeof(HBA_CMD_TABLE) == 0x100);

    struct FIS_REG_H2D {
        uint8_t type;      // 0x27
        uint8_t flags;     // bit 7 C: 1 = this FIS has a command
        uint8_t command;   // 0xEC IDENTIFY, 0x25 READ DMA EXT, 0x35 WRITE DMA EXT
        uint8_t featurel;
        uint8_t lba0, lba1, lba2;
        uint8_t device;    // bit 6: 1 = LBA mode
        uint8_t lba3, lba4, lba5;
        uint8_t featureh;
        uint16_t count;    // number of sectors
        uint8_t icc;
        uint8_t control;
        uint32_t rsv;
    };
    static_assert(sizeof(FIS_REG_H2D) == 20);

    bool read(size_t disk, uint64_t lba, uint16_t count, PhysAddress buffer);
    bool Load(PCI::PCIDevice &device);
}

#endif // DRIVER_AHCI_H