#include "kernel/include/dev/drivers/AHCI.h"
#include "kernel/include/dev/console.h"

namespace {
    class Disk : public BlockDevice {
        public:
            bool read(uint64_t lba, uint16_t count, PhysAddress buffer) override;
            uint64_t sectors() const override { return sectorCount; }

            volatile AHCI::HBA_PORT *port = nullptr;
            AHCI::HBA_CMD_HEADER *cmdList = nullptr;
            AHCI::HBA_CMD_TABLE *cmdTable = nullptr;
            PhysAddress cmdTablePhys = 0;
            uint64_t sectorCount = 0;
    };

    volatile AHCI::HBA_MEMORY *hba = nullptr;
    vector<Disk *> disks;
}

constexpr uint32_t CMD_ST  = 1u << 0;
constexpr uint32_t CMD_FRE = 1u << 4;
constexpr uint32_t CMD_FR  = 1u << 14;
constexpr uint32_t CMD_CR  = 1u << 15;
constexpr uint32_t TFD_BSY = 1u << 7;
constexpr uint32_t TFD_DRQ = 1u << 3;
constexpr uint32_t IS_TFES = 1u << 30;
constexpr uint32_t TFD_ERR = 1u << 0;

bool wait(volatile uint32_t &reg, uint32_t mask, uint32_t value) {
    for (uint32_t i = 0; i < 1000000; i++) {
        if ((reg & mask) == value) return true;
        __asm__ volatile ("pause");
    }
    return false;
}

bool port_stop(volatile AHCI::HBA_PORT *port) {
    port->cmd &= ~CMD_ST;
    if (!wait(port->cmd, CMD_CR, 0)) return false;
    port->cmd &= ~CMD_FRE;
    return wait(port->cmd, CMD_FR, 0);
}

bool port_start(volatile AHCI::HBA_PORT *port) {
    if (!wait(port->cmd, TFD_DRQ | TFD_DRQ, 0)) return false;
    port->cmd |= CMD_FRE;
    port->cmd |= CMD_ST;
    return true;
}

Disk *port_init(volatile AHCI::HBA_PORT *port) {
    if (!port_stop(port)) return nullptr;

    PhysAddress frameA = PMM::alloc_frame();
    PhysAddress frameB = PMM::alloc_frame();
    if (!frameA || !frameB) return nullptr;
    Mem::memset(VMM::phys_to_virt(frameA), 0, PMM::FRAME_SIZE);
    Mem::memset(VMM::phys_to_virt(frameB), 0, PMM::FRAME_SIZE);

    port->clb = (uint32_t)frameA;
    port->clbu = (uint32_t)(frameA >> 32);
    port->fb = (uint32_t)(frameA + 0x400);
    port->fbu = (uint32_t)((frameA + 0x400) >> 32);
    port->serr = 0xFFFFFFFF;
    port->is   = 0xFFFFFFFF;

    if (!port_start(port)) return nullptr;

    Disk *disk = new Disk();
    disk->port = port;
    disk->cmdList = (AHCI::HBA_CMD_HEADER *)VMM::phys_to_virt(frameA);
    disk->cmdTable = (AHCI::HBA_CMD_TABLE *)VMM::phys_to_virt(frameB);
    disk->cmdTablePhys = frameB;
    return disk;
}

bool issue(Disk *disk, uint8_t command, uint64_t lba, uint16_t count,
           PhysAddress buffer, uint32_t bytes) {
    volatile AHCI::HBA_PORT *port = disk->port;
    if (!wait(port->tfd, TFD_BSY | TFD_DRQ, 0)) return false;

    AHCI::HBA_CMD_HEADER *header = &disk->cmdList[0];
    header->flags = sizeof(AHCI::FIS_REG_H2D) / 4;   // CFL = 5, W = 0 (read)
    header->prdtl = 1;
    header->prdbc = 0;
    header->ctba  = (uint32_t)disk->cmdTablePhys;
    header->ctbau = (uint32_t)(disk->cmdTablePhys >> 32);

    AHCI::HBA_CMD_TABLE *table = disk->cmdTable;
    Mem::memset(table, 0, sizeof(*table));
    table->prdt[0].dba  = (uint32_t)buffer;
    table->prdt[0].dbau = (uint32_t)(buffer >> 32);
    table->prdt[0].dbc  = bytes - 1;

    auto *fis = (AHCI::FIS_REG_H2D *)table->cfis;
    fis->type    = 0x27;
    fis->flags   = 0x80;          // C: command
    fis->command = command;
    fis->device  = 1 << 6;        // LBA mode
    fis->lba0 = lba;       fis->lba1 = lba >> 8;  fis->lba2 = lba >> 16;
    fis->lba3 = lba >> 24; fis->lba4 = lba >> 32; fis->lba5 = lba >> 40;
    fis->count = count;

    port->is = 0xFFFFFFFF;
    port->ci = 1;                 // start slot 0
    if (!wait(port->ci, 1, 0)) return false;

    return !(port->is & IS_TFES) && !(port->tfd & TFD_ERR);
}

bool identify(Disk *disk) {
    PhysAddress phys = PMM::alloc_frame();
    uint16_t *data = (uint16_t *)VMM::phys_to_virt(phys);

    if (!issue(disk, 0xEC, 0, 0, phys, 512)) { PMM::free_frame(phys); return false; }

    disk->sectorCount = *(uint64_t *)&data[100];

    char model[41];
    for (int i = 0; i < 20; i++) {            // the bytes of each word are swapped
        model[i * 2]     = data[27 + i] >> 8;
        model[i * 2 + 1] = data[27 + i] & 0xFF;
    }
    model[40] = 0;
    kprintf("AHCI: \"%s\", %d sectors\n", model, disk->sectors());

    PMM::free_frame(phys);
    return true;
}

bool Disk::read(uint64_t lba, uint16_t count, PhysAddress buffer) {
    return issue(this, 0x25, lba, count, buffer, count * 512); // 0x25 -> READ
}

bool AHCI::Load(PCI::PCIDevice &device) {
    PhysAddress abar = device.bar(5);
    if (abar == 0) {
        kprintfwarn("AHCI: BAR 5 is not a memory BAR\n");
        return false;
    }

    constexpr size_t ABAR_PAGES = 2;
    VirtAddress virt = VMM::HHDM_OFFSET + abar;
    if (!VMM::map_range(virt, abar, ABAR_PAGES,
                        VMM::Flags::Present | VMM::Flags::Writable | VMM::Flags::NoExecute | VMM::Flags::CacheDisable))
    {
        kprintfwarn("AHCI: cannot map ABAR at %#x\n", abar);
        return false;
    }

    device.enable_mmio();
    device.enable_bus_master();

    hba = (volatile HBA_MEMORY *)virt;
    kprintf("AHCI: CAP=%#x PI=%#x VS=%#x\n", hba->cap, hba->pi, hba->vs);
    
    hba->ghc |= 1u << 31; // AHCI Enable
    for (int i = 0; i < 32; i++) {
        if (!(hba->pi & (1u << i))) continue;
        volatile AHCI::HBA_PORT *port = &hba->ports[i];
        
        if ((port->ssts & 0xF) != 3 || port->sig != 0x00000101) continue;

        Disk *disk = port_init(port);
        if (!disk) {
            kprintfwarn("AHCI: port %d: cannot start the port\n", i);
            continue;
        }

        if (!identify(disk)) {
            kprintfwarn("AHCI: port %d: IDENTIFY failed\n", i);
            delete disk;
            continue;
        }

        disks.push(disk);
        Block::add(disk);
        kprintf("AHCI: port %d is disk %d\n", i, disks.size() - 1);
    }

    if (disks.size() > 0) {
        PhysAddress phys = PMM::alloc_frame();
        uint8_t *sector = (uint8_t *)VMM::phys_to_virt(phys);
        if (disks.get(0)->read(0, 1, phys))
            kprintf("AHCI: LBA 0 ends with %02x %02x\n", sector[510], sector[511]);
        else
            kprintfwarn("AHCI: read of LBA 0 failed\n");
        PMM::free_frame(phys);
    }

    return disks.size() > 0;
}