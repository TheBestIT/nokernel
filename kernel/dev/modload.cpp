#include "kernel/include/dev/modload.h"
#include "kernel/include/dev/console.h"

#include "kernel/include/dev/drivers/AHCI.h"

namespace ProgIf {
    void AHCI(PCI::PCIDevice &device) {
        kprintf("PCI: Device is a Storage SATA AHCI.\n");
        AHCI::Load(device); // binds the AHCI driver to the device
    }
}

namespace SubClass {
    void SATA(PCI::PCIDevice &device) {
        switch (device.progIf) {
            case 0x01:
                ProgIf::AHCI(device);
                break;

            default:
                kprintfwarn("PCI: No suitable module for device ProgIf. Full Class Code: Storage.SATA.%x\n", device.progIf);
        }
    }
}

namespace Class {
    void Storage(PCI::PCIDevice &device) {
        switch (device.subClass) {
            case 0x06:
                SubClass::SATA(device);
                break;

            default:
                kprintfwarn("PCI: No suitable module for device subclass. Full Class Code: Storage.%x.%x\n", device.subClass, device.progIf);
        }
    }
}

void LoadDriver(PCI::PCIDevice &device) {
    kprintf("PCI: %d:%df.%d %x:%x %d.%d.%d\n", device.bus, device.device, device.function, device.vendorId, device.deviceId, device.classCode, device.subClass, device.progIf);

    switch (device.classCode) {
        case 0x01:
            Class::Storage(device);
            break;

        default:
            kprintfwarn("PCI: No suitable module for device class. Full Class Code: %d.%d.%d\n", device.classCode, device.subClass, device.progIf);
    }
}