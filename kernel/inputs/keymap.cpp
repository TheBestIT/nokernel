#include "kernel/include/inputs/keymap.h"
#include "kernel/include/inputs/keycodes.h"
#include "kernel/include/dev/console.h"

#include "kernel/include/mm/heap.h"

bool Locale::v1::Frame::search(key_event &event) {
    event.codepoint = 0;
    if (this->entries.size() <= (event.keycode - 1)) return false;
    auto entry = this->entries.get(event.keycode - 1);

    // mod interessate SHIFT, ALT, ALTSHIFT, CAPS
    if ((event.mods & MOD_SHIFT) != 0 && (event.mods & MOD_ALTGR) != 0) {
        event.codepoint = entry->Level[3];
        return true;
    } else if ((event.mods & MOD_ALTGR) != 0) {
        event.codepoint = entry->Level[2];
        return true;
    } else if ((event.mods & MOD_SHIFT) != 0 || ( (event.mods & MOD_CAPS) != 0 ) && entry->CapsIsShift ) {
        event.codepoint = entry->Level[1];
        return true;
    }

    event.codepoint = entry->Level[0];
    return true;
}

namespace {
    bool caps  = false;
    bool shift = false;
    bool ctrl  = false;
    bool alt   = false;
    bool altgr = false;
    bool num   = false;

    bool extended = false;

    Locale::v1::Frame LoadedV1Frame;
}

void handleExtMods(uint8_t scancode) {
    if (KEY_CODE(scancode) == KEY_EXT_RCTRL) {
        if (KEY_IS_RELEASED(scancode)) ctrl = false;
        else ctrl = true;
    }
    else if (KEY_CODE(scancode) == KEY_EXT_RALT) {
        if (KEY_IS_RELEASED(scancode)) altgr = false;
        else altgr = true;
    }
    else if (KEY_CODE(scancode) == KEY_EXT_RCTRL) {
        if (KEY_IS_RELEASED(scancode)) ctrl = false;
        else ctrl = true;
    }
}

void handleMods(uint8_t scancode) {
    if (scancode == KEY_CAPSLOCK) caps = !caps;
    else if (KEY_CODE(scancode) == KEY_LSHIFT || KEY_CODE(scancode) == KEY_RSHIFT) {
        if (KEY_IS_RELEASED(scancode)) shift = false;
        else shift = true;
    }
    else if (KEY_CODE(scancode) == KEY_LCTRL) {
        if (KEY_IS_RELEASED(scancode)) ctrl = false;
        else ctrl = true;
    }
    else if (KEY_CODE(scancode) == KEY_LALT) {
        if (KEY_IS_RELEASED(scancode)) alt = false;
        else alt = true;
    }
    else if (KEY_CODE(scancode) == KEY_NUMLOCK) num = !num;
}

bool Keymap::loadLocale(FileEntry localeFile, Filesystem *targetFs) {
    kprintf("Locale '%s' size: %llu\n", localeFile.name, localeFile.size);

    if (localeFile.size < 12) return false;

    uint8_t *buffer = (uint8_t *)Heap::alloc(localeFile.size + 1);
    if (!targetFs->readFile(localeFile, 0, localeFile.size, buffer)) return false;

    if (Mem::memcmp(buffer, Locale::MAGIC, sizeof(Locale::MAGIC)) != 0) return false;

    switch (buffer[8]) {
        case 1: // version 1
            Locale::v1::Header *LocaleHeader = (Locale::v1::Header *)buffer;
            if ((LocaleHeader->Keycount * 5) / ((localeFile.size - 12)) != 1) return false;
            kprintf("Loaded locale file.\n- Version: %d\n- Name: %s\n- Key Count: %d\n", LocaleHeader->Version, (const char*)LocaleHeader->Name, LocaleHeader->Keycount);

            LoadedV1Frame.hdr = LocaleHeader;

            for (size_t i = 0; i < LocaleHeader->Keycount; i++) {
                Locale::v1::KeyEntry *entry = (Locale::v1::KeyEntry *)(&buffer[i * 5 + 12]);
                LoadedV1Frame.entries.push(entry);
            }
            kprintf("Assigned locale to current LoadedV1Frame\n");
            return true;
    }

    return false;
}

key_event Keymap::generateEvent(uint8_t scancode) {
    key_event e;
    if (scancode == KEY_EXTENDED_PREFIX) {
        extended = true;
        return e;
    }

    if (extended) handleExtMods(scancode);
    else handleMods(scancode);

    if (shift) e.mods |= MOD_SHIFT;
    if (ctrl) e.mods |= MOD_CTRL;
    if (alt) e.mods |= MOD_ALT;
    if (altgr) e.mods |= MOD_ALTGR;
    if (caps) e.mods |= MOD_CAPS;
    if (num) e.mods |= MOD_NUM;

    e.keycode = scancode;
    e.pressed = !KEY_IS_RELEASED(scancode);
    e.codepoint = 0;

    if (!extended) LoadedV1Frame.search(e);

    if (extended) extended = false;
    return e;
}
