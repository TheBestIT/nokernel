#include "kernel/include/dev/pci.h"
#include "kernel/include/dev/console.h"

namespace {
    vector<PCI::PCIDevice *> devices;
}

PCI::PCIDevice::PCIDevice(uint16_t seg, uint8_t bus, uint8_t dev, uint8_t fn, volatile uint8_t *config) {
    this->segment = seg;
    this->bus = bus;
    this->device = dev;
    this->function = fn;
    this->config = config;

    vendorId   = read16(0x00);
    deviceId   = read16(0x02);
    progIf     = read8(0x09);
    subClass   = read8(0x0A);
    classCode  = read8(0x0B);
    headerType = read8(0x0E);
}

uint8_t PCI::PCIDevice::read8(uint16_t offset) const {
    return *(this->config + offset);
}

uint16_t PCI::PCIDevice::read16(uint16_t offset) const {
    return *(volatile uint16_t *)(this->config + offset);
}

uint32_t PCI::PCIDevice::read32(uint16_t offset) const {
    return *(volatile uint32_t *)(this->config + offset);
}

void PCI::PCIDevice::write16(uint16_t offset, uint16_t value) const {
    *(volatile uint16_t *)(this->config + offset) = value;
}

void PCI::PCIDevice::write32(uint16_t offset, uint32_t value) const {
    *(volatile uint32_t *)(this->config + offset) = value;
}

void PCI::PCIDevice::enable_mmio() {
    write16(COMMAND, read16(COMMAND) | COMMAND_MEMORY);
}

void PCI::PCIDevice::enable_bus_master() {
    write16(COMMAND, read16(COMMAND) | COMMAND_BUS_MASTER);
}

PhysAddress PCI::PCIDevice::bar(uint8_t index) const {
    uint8_t count = (headerType & HEADER_LAYOUT_MASK) == HEADER_LAYOUT_BRIDGE ? 2 : 6;
    if (index >= count) return 0;

    uint16_t offset = 0x10 + index * 4;
    uint32_t low = read32(offset);

    if (low & 0x1) return 0;

    PhysAddress address = low & ~0xFULL;
    if (((low >> 1) & 0x3) == 0x2) {
        if (index + 1 >= count) return 0;
        address |= (uint64_t)read32(offset + 4) << 32;
    }
    return address;
}

PCI::PCIDevice *PCI::find(uint8_t classCode, uint8_t subClass, uint8_t progIf) {
    for (size_t i = 0; i < devices.size(); i++) {
        auto *d = devices.get(i);
        if (
            d->classCode == classCode &&
            d->subClass == subClass &&
            d->progIf == progIf
        ) return d;
    }
    return nullptr;
}

volatile uint8_t *PCI::config(uint16_t seg, uint8_t bus, uint8_t dev, uint8_t fn) {
    if (dev >= 32 || fn >= 8) return nullptr;

    for (size_t i = 0; i < NumberOfMCFGEntries; i++) {
        const MCFG_CONFIG_ENTRY &entry = MCFG->Entries[i];
        if (entry.PciSegmentGroup != seg || bus < entry.StartBusNumber || bus > entry.EndBusNumber) continue;

        uint64_t offset = ((uint64_t)bus << 20) | ((uint64_t)dev << 15) | ((uint64_t)fn << 12);
        return (volatile uint8_t *)(VMM::HHDM_OFFSET + entry.BaseAddress + offset);
    }

    return nullptr;
}

void PCI::enumerate(void (*callback)(PCIDevice &)) {
    for (size_t i = 0; i < devices.size(); i++) {
        callback(*devices.get(i));
    }
}

void PCI::scan_function(const MCFG_CONFIG_ENTRY entry, uint8_t bus, uint8_t dev, uint8_t fn) {
    volatile uint8_t *fun_config = config(entry.PciSegmentGroup, bus, dev, fn);
    if (!fun_config) return;

    uint16_t vendor = *(volatile uint16_t *)(fun_config + 0x00);
    if (vendor == 0xFFFF) return;

    PCIDevice *device = new PCIDevice(entry.PciSegmentGroup, bus, dev, fn, fun_config);
    devices.push(device);
}

void PCI::init(const MCFG_TABLE *mcfg) {
    MCFG = mcfg;
    NumberOfMCFGEntries = (mcfg->Header.Length - sizeof(MCFG_TABLE)) / sizeof(MCFG_CONFIG_ENTRY);
    if (NumberOfMCFGEntries == 0) {
        kprintfwarn("System has no PCIe Devices\n");
        return;
    }
    
    for (size_t entryIndex = 0; entryIndex < NumberOfMCFGEntries; entryIndex++) {
        const MCFG_CONFIG_ENTRY entry = mcfg->Entries[entryIndex];
        // map the full region
        PhysAddress start = entry.BaseAddress + ((uint64_t)entry.StartBusNumber << 20);
        size_t pages = (entry.EndBusNumber - entry.StartBusNumber + 1) * 256;
        VMM::map_range(VMM::HHDM_OFFSET + start, start, pages, VMM::Flags::Present | VMM::Flags::Writable | VMM::Flags::NoExecute | VMM::Flags::CacheDisable);

        // uint16_t: a uint8_t wraps from 255 to 0 and the loop never ends when EndBusNumber is 255
        for (uint16_t bus = entry.StartBusNumber; bus <= entry.EndBusNumber; bus++) {
            for (uint8_t dev = 0; dev < 32; dev++) {
                volatile uint8_t *f0 = config(entry.PciSegmentGroup, bus, dev, 0);
                if (*(volatile uint16_t *)(f0 + 0x00) == 0xFFFF) continue; // no functions in this device

                scan_function(entry, bus, dev, 0);
                if (f0[0x0E] & HEADER_MULTI_FUNCTION) { // if it's multifunction we scan everything
                    for (uint8_t fn = 1; fn < 8; fn++) scan_function(entry, bus, dev, fn);
                }
            }
        }
    }
}