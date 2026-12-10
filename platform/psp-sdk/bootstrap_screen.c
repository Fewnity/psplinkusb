/* Text renderer shared by the loader, screen logger and debug menu.
 * Uses PSP-SDK's font; supports the PSP's four framebuffer pixel formats. */
#include "psplink_sdk.h"
extern unsigned char pspGuFont8x8(int character, int row);
static volatile unsigned char *pixels = (void *)0x44000000;
static int cursor_x, cursor_y, pixel_format = 3;
static unsigned int text_color = 0xffffffff;
static void pixel(int index, unsigned int color)
{
    unsigned int r = color & 255, g = (color >> 8) & 255, b = (color >> 16) & 255;
    unsigned short packed;
    if (pixel_format == 3) { ((volatile u32 *)pixels)[index] = color; return; }
    if (pixel_format == 0) packed = (r >> 3) | ((g >> 2) << 5) | ((b >> 3) << 11);
    else if (pixel_format == 1) packed = (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | ((color >> 31) << 15);
    else packed = (r >> 4) | ((g >> 4) << 4) | ((b >> 4) << 8) | ((color >> 28) << 12);
    ((volatile u16 *)pixels)[index] = packed;
}
void pspDebugScreenInitEx(void *base, int format, int setup)
{
    if (format < 0 || format > 3) return;
    pixels = base ? base : (void *)0x44000000;
    pixel_format = format; cursor_x = cursor_y = 0;
    for (int i = 0; i < 512 * 272; ++i) pixel(i, 0);
    if (setup) {
        sceDisplaySetMode(SCE_DISPLAY_MODE_LCD, 480, 272);
        sceDisplaySetFrameBuf((const void *)pixels, 512, format, SCE_DISPLAY_UPDATETIMING_NEXTVSYNC);
        sceDisplayWaitVblankStart();
    }
}
void pspDebugScreenInit(void) { pspDebugScreenInitEx(NULL, 3, 1); }
void pspDebugScreenSetXY(int x, int y)
{
    cursor_x = x < 0 ? 0 : x > 59 ? 59 : x;
    cursor_y = y < 0 ? 0 : y > 33 ? 33 : y;
}
void pspDebugScreenSetTextColor(u32 color) { text_color = color; }
static void newline(void)
{
    cursor_x = 0;
    if (++cursor_y < 34) return;
    int row_bytes = 512 * (pixel_format == 3 ? 4 : 2);
    for (int i = 0; i < row_bytes * 264; ++i) pixels[i] = pixels[i + row_bytes * 8];
    for (int i = 512 * 264; i < 512 * 272; ++i) pixel(i, 0);
    cursor_y = 33;
}
int pspDebugScreenPrintData(const char *text, int length)
{
    for (int i = 0; i < length; ++i) {
        unsigned char ch = text[i];
        if (ch == '\r') { cursor_x = 0; continue; }
        if (ch == '\n') { newline(); continue; }
        if (cursor_x >= 60) newline();
        for (int y = 0; y < 8; ++y) {
            unsigned char bits = pspGuFont8x8(ch, y);
            for (int x = 0; x < 8; ++x)
                pixel((cursor_y * 8 + y) * 512 + cursor_x * 8 + x,
                      bits & (0x80 >> x) ? text_color : 0);
        }
        ++cursor_x;
    }
    return length;
}
int pspDebugScreenPuts(const char *text) { return pspDebugScreenPrintData(text, strlen(text)); }
void pspDebugScreenPrintf(const char *format, ...)
{
    char line[1024]; va_list args;
    va_start(args, format); vsnprintf(line, sizeof(line), format, args); va_end(args);
    pspDebugScreenPuts(line);
}
