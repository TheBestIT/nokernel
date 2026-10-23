#include "kernel/include/panic.h"

extern "C" {
    void *__dso_handle = nullptr;
    int __cxa_atexit(void (*)(void *), void *, void *) { return 0; }
    extern "C" void __cxa_pure_virtual() { PANIC("Pure virtual function call"); }
}