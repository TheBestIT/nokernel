#include "kernel/include/dev/console.h"
#include "kernel/include/dev/PIT.h"

static Console *s_console = nullptr;
bool ROUTE_TO_COM = true;

Console::Console(Framebuffer *fb, font_t font) {
    this->fb = fb;
    this->font = font;

    // alloc shadow framebuffer for screen scrolling
    this->fbShadow = fb->clone();
}

void Console::scroll() {
    size_t offset = fb->getDescriptor()->pitch * this->font.CellHeight * 4; // 1 screen line with the current font
    this->fb->copy(this->fbShadow, offset);
    this->fb->fill(this->backgroundColor);
    this->fbShadow->copy(this->fb, 0);
    this->y -= this->font.CellHeight;
}

void Console::newline() {
    this->x = 0;
    this->y += this->font.CellHeight;
    if (this->y + this->font.CellHeight > this->fb->getHeight()) this->scroll();
}

void Console::print_char(char c) {
    if (c == '\n') return this->newline();

    // wrap before the glyph goes past the right edge
    if (this->x + this->font.CellWidth > this->fb->getWidth()) this->newline();

    uint32_t col = (uint8_t)c % this->font.CellsPerXAxis;
    uint32_t row = (uint8_t)c / this->font.CellsPerXAxis;

    uint32_t x0 = col * this->font.CellWidth;
    uint32_t y0 = row * this->font.CellHeight;

    uint8_t *pixels = this->font.BMPDataSegmentOffsetted;

    for (uint32_t gy = 0; gy < this->font.CellHeight; gy++) {
        uint32_t imageRow = y0 + gy;
        uint32_t fileRow  = this->font.BMPImageHeight - 1 - imageRow;
        uint8_t *rowStart = pixels + (uint64_t)fileRow * this->font.Stride
                                   + (uint64_t)x0 * this->font.BitsPerPixel / 8;

        uint16_t bits = (uint16_t)((rowStart[0] << 8) | rowStart[1]);
        for (uint32_t gx = 0; gx < this->font.CellWidth; gx++)
            if (bits >> (15 - gx) & 1) this->fb->draw(gx + this->x, gy + this->y, this->foregroundColor);
    }

    this->x += this->font.CellWidth;
}

void Console::clear() {
    this->x = 0;
    this->y = 0;
    this->fb->fill(this->backgroundColor);
    this->fbShadow->fill(this->backgroundColor);
}

void Console::print(const char *str) {
    for (uint32_t i = 0; str[i]; i++)
        this->print_char(str[i]);
}

void Console::setBGColor(uint32_t color) {
    this->backgroundColor = color;
}

void Console::setFGColor(uint32_t color) {
    this->foregroundColor = color;
}

uint32_t Console::getBGColor() {
    return this->backgroundColor;
}

uint32_t Console::getFGColor() {
    return this->foregroundColor;
}

void console_init(Framebuffer *fb, font_t font) {
    if (s_console != nullptr) return;
    s_console = new Console(fb, font);
}

Console &console() {
    return *s_console;
}

static inline void com1_write(uint8_t c) {
    __asm__ volatile ("outb %0,%1" :: "a"(c), "Nd"((uint16_t)COM1));
}

void serialout(char v, void *arg) {
    (void)arg;
    uint8_t c = (uint8_t)v;

    // QEMU puts the host terminal in raw mode: LF only moves down, so send CR first
    if (c == '\n') com1_write('\r');
    // control and non-ASCII bytes can change the state of the host terminal
    else if ((c < 0x20 && c != '\t') || c >= 0x7F) c = '?';

    com1_write(c);
};

static void conout(char c, void *arg) {
    if (ROUTE_TO_COM) serialout(c, NULL);
    ((Console *)arg)->print_char(c);
}

int rawprintf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    const int ret = _vfctprintf(conout, &console(), format, args);
    va_end(args);
    return ret;
}

int _kprintftime(const char *format, ...) {
    uint32_t oldColor = console().getFGColor();
    console().setFGColor(0xFFFFFFFF); // White

    uint64_t now = PIT::ticks();
    uint64_t s = now / 1000;
    uint64_t ms = now % 1000;

    rawprintf("[%llu.%03llu] ", s, ms);
    console().setFGColor(oldColor);

    va_list args;
    va_start(args, format);
    const int ret = _vfctprintf(conout, &console(), format, args);
    va_end(args);
    return ret;
}


int kprintf(Console &console, const char *format, ...) {
    _kprintftime("");

    va_list args;
    va_start(args, format);
    const int ret = _vfctprintf(conout, &console, format, args);
    va_end(args);
    return ret;
}

int kprintf(const char *format, ...) {
    _kprintftime("");

    va_list args;
    va_start(args, format);
    const int ret = _vfctprintf(conout, &console(), format, args);
    va_end(args);
    return ret;
}

int kvprintf(const char *format, va_list args) {
    // a panic can occur before console_init: only the serial port is available
    if (s_console == nullptr) return 0;
    return _vfctprintf(conout, &console(), format, args);
}

int kprintfwarn(const char *format, ...) {
    uint32_t oldColor = console().getFGColor();
    console().setFGColor(0xFFFFA500); // Orange
    _kprintftime("[WARNING] ");
    console().setFGColor(oldColor);

    va_list args;
    va_start(args, format);
    const int ret = _vfctprintf(conout, &console(), format, args);
    va_end(args);
    return ret;
}
