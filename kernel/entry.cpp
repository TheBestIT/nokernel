#include <stdint.h>

#include "shared/boot/info.h"

#include "include/dev/framebuffer.h"
#include "include/dev/console.h"
#include "include/dev/acpi.h"
#include "include/dev/pci.h"
#include "include/dev/modload.h"
#include "include/dev/block.h"
#include "include/dev/PIT.h"

#include "include/dev/drivers/keyboard.h"
#include "kernel/include/inputs/keymap.h"

#include "include/arch/x86_64/arch.h"

#include "include/lib/font.h"
#include "include/lib/kstore.h"

#include "include/fs/partitions.h"
#include "include/fs/GPT.h"

#include "include/mm/pmm.h"
#include "include/mm/vmm.h"
#include "include/mm/heap.h"

#include "include/scheduler/scheduler.h"

#include "include/panic.h"

#define KERNEL_VERSION "0.2.1-PRE"
#define PIT_FREQUENCY 1000 // Hz

void HeapAlloc() {
    size_t HeapInitSize = 0ULL;
    size_t targetSize = 256ULL;
    do {
        if (targetSize == 1ULL) break;
        if (PMM::free_count() < targetSize) targetSize /= 2ULL;
        else HeapInitSize = targetSize;
    } while (HeapInitSize == 0ULL);

    if (HeapInitSize == 0ULL) PANIC("Out of Memory. Can't establish HeapInitSize. Free Memory: %d bytes", PMM::free_count() * PMM::FRAME_SIZE);

    VirtAddress HeapStart = 0xFFFFC00000000000;
    Heap::init(HeapStart, HeapInitSize);
}

Filesystem *IOTest() {
    constexpr uint8_t SIGNATURE[] = {0x6e, 0x6f, 0x4b, 0x65, 0x72, 0x6e};

    for (size_t i = 0; i < FAT32_Filesystems::count(); i++) {
        auto *fs = FAT32_Filesystems::get(i);

        FileEntry root;
        fs->root(root);

        FileEntry assets;
        if (!fs->getDirChild(root, "assets", assets)) continue;

        FileEntry file;
        if (!fs->getDirChild(assets, "signature", file)) continue;

        kprintf("reading file: %s, size: %llu, location: %llu\n", file.name, file.size, file.location);

        uint8_t *buffer = (uint8_t *)Heap::alloc(file.size + 1);
        fs->readFile(file, 0, file.size, buffer);

        ASSERT(Mem::memcmp(buffer, SIGNATURE, math::min(file.size, sizeof(SIGNATURE))) == 0);

        kprintf("Signature Matches Expected Value.\n");
        kStore::set(kStore::Keys::DISKAVAIL);

        Heap::free(buffer);
        return fs;
    }
    return nullptr;
}

void InitKeyboard(Filesystem *bootFs) {
    // load us locale from assets
    ASSERT(kStore::get(kStore::Keys::DISKAVAIL));
    FileEntry root, assets, locales, locale_us;
    // root and assets' existance is already checked in the IOTest method
    bootFs->root(root);
    bootFs->getDirChild(root, "assets", assets);

    if (!bootFs->getDirChild(assets, "locales", locales)) return;
    if (!bootFs->getDirChild(locales, "us.nkloc", locale_us)) return;

    if (!Keymap::loadLocale(locale_us, bootFs)) return;

    // keyboard init -> flushes PS2 data port buffer and registers IRQ1
    Keyboard::init();

    kStore::set(kStore::Keys::KEYBOARDAVAIL);
}

void runsIn10Seconds() {
    kprintf("I Run After 10 Seconds\n");
}

extern "C" [[noreturn]] void _start(bootinfo_t *bootInfo) {
    x86_64::ArchInit(); // Inits GDT, IDT, IRQs, ISRs
    PIT::init(PIT_FREQUENCY);
    PMM::init(bootInfo);
    VMM::init(bootInfo);
    HeapAlloc(); // Heap!

    auto *fb = new Framebuffer(&bootInfo->fb);
    font_t font = buildFontStruct(&bootInfo->font, 16, 32);
    console_init(fb, font);

    console().clear();
    console().setFGColor(0xFF00FF00);
    kprintf("noKernel version %s\n\n", KERNEL_VERSION);
    console().setFGColor(0xFFFFFFFF);
    kprintf("The framebuffer is loaded at %#x. Screen size is %ix%i\n", bootInfo->fb.base, bootInfo->fb.width, bootInfo->fb.height);
    kprintf("Current loaded font is %ix%i. Font file loaded by EFI loader at base address %#x\n", font.CellWidth, font.CellHeight, bootInfo->font.BaseAddress);
    kprintf("RSDP Base is at %#x\n", bootInfo->rsdp);

    uint16_t cs;
    __asm__ volatile("movw %%cs, %0" : "=r"(cs)); // moves the content of %cs to cs
    kprintf("The index of the 'cs' register is %#x\n", cs);

    ACPI::init(bootInfo);
    // use the firmware table directly: Entries[] follows the header in the same memory
    Filesystem *mountedBootFs = nullptr;
    const MCFG_TABLE *mcfg = (const MCFG_TABLE *)ACPI::find("MCFG");
    if (mcfg) {
        PCI::init(mcfg);
        PCI::enumerate(LoadDriver);
        for (size_t deviceIndex = 0; deviceIndex < Block::count(); deviceIndex++)
            Partitions::scan(Block::get(deviceIndex));
        mountedBootFs = IOTest();
    } else kprintfwarn("No MCFG table. PCIe is not available\n");

    InitKeyboard(mountedBootFs);

    Scheduler::Event timedEvent;
    timedEvent.repeats = false;
    timedEvent.time_ms = SECTOMS(10);
    timedEvent.handler = runsIn10Seconds;

    auto eventIndex = Scheduler::registerEvent(timedEvent);
    if (eventIndex != -1) Scheduler::activateEvent(eventIndex);

    for (;;) __asm__ volatile ("hlt");
}
