#ifndef KEYMAP_H
#define KEYMAP_H

#include <stdint.h>
#include <stddef.h>
#include "kernel/include/fs/filesystem.h"

struct key_event {
    uint16_t keycode;
    bool     pressed;
    uint8_t  mods = 0;   // modifier state after this event
    uint32_t codepoint;  // 0 = no character
};

namespace Locale {
    constexpr uint8_t MAGIC[] = {0x6E, 0x4B, 0x65, 0x72, 0x46, 0x4D, 0x61, 0x70};

    namespace v1 {
        struct [[gnu::packed]] Header {
            uint8_t Magic[8];
            uint8_t Version;
            uint8_t Keycount;
            char Name[2];
        };
        static_assert(sizeof(Header) == 12);

        struct [[gnu::packed]] KeyEntry {
            uint8_t Level[4];
            bool CapsIsShift;
        };

        static_assert(sizeof(KeyEntry) == 5);

        struct Frame {
            Header *hdr;
            vector<KeyEntry *> entries;

            bool search(key_event &event);
        };
    }
}

namespace Keymap {
    key_event generateEvent(uint8_t scancode);
    bool loadLocale(FileEntry localeFile, Filesystem *targetFs);
}

#endif // KEYMAP_H
