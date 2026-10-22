#ifndef PCI_H
#define PCI_H

#include <stdint.h>
#include <stddef.h>

#include "shared/boot/acpi.h"
#include "kernel/include/dev/ports.h"
#include "lib/common/include/vector.h"
#include "lib/common/include/memory.h"

namespace PCI {
    constexpr uint8_t HEADER_MULTI_FUNCTION = 0x80;
    constexpr uint8_t HEADER_LAYOUT_MASK    = 0x7F;
    constexpr uint8_t HEADER_LAYOUT_BRIDGE  = 0x01;
    constexpr uint16_t COMMAND              = 0x04;
    constexpr uint16_t COMMAND_IO_SPACE     = 1 << 0;
    constexpr uint16_t COMMAND_MEMORY       = 1 << 1;
    constexpr uint16_t COMMAND_BUS_MASTER   = 1 << 2;

    class PCIDevice {
        public:
            // location
            uint16_t segment;
            uint8_t bus;
            uint8_t device; // 32
            uint8_t function; // 8

            // header
            uint16_t vendorId;
            uint16_t deviceId;
            uint8_t classCode;  // at b+0x0B
            uint8_t subClass;   // at b+0x0A
            uint8_t progIf;     // at b+0x09
            uint8_t headerType; // at b+0x0E

            PCIDevice(uint16_t seg, uint8_t bus, uint8_t dev, uint8_t fn, volatile uint8_t *config);

            uint8_t  read8 (uint16_t offset) const;
            uint16_t read16(uint16_t offset) const;
            uint32_t read32(uint16_t offset) const;
            void write16(uint16_t offset, uint16_t value) const;
            void write32(uint16_t offset, uint32_t value) const;

            PhysAddress bar(uint8_t index) const;
            void enable_mmio();
            void enable_bus_master();
        private:
            volatile uint8_t *config;


    };

    inline size_t NumberOfMCFGEntries = 0;
    inline const MCFG_TABLE *MCFG = nullptr;

    PCIDevice *find(uint8_t classCode, uint8_t subClass, uint8_t progIf);
    void scan_function(const MCFG_CONFIG_ENTRY entry, uint8_t bus, uint8_t dev, uint8_t fn);
    void init(const MCFG_TABLE *mcfg);
    volatile uint8_t *config(uint16_t seg, uint8_t bus, uint8_t dev, uint8_t fn);
    void enumerate(void (*callback)(PCIDevice &));
}

#endif // PCI_H