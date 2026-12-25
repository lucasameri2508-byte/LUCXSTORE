#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <stdint.h>
#include <ppu-types.h>
#include <sys/process.h>
#include <io/pad.h>
#include <sysutil/sysutil.h>
#include "rsxutil.h"

SYS_PROCESS_PARAM(1001, 0x100000);

static int running = 1;
static int selected = 0;
static int opened = 0;
static const char *categories[] = { "JUEGOS", "HOMEBREWS", "PORTS", "FIX", "CREDITOS" };
static const int categoryCount = 5;

static const u8 font5x7[36][5] = {
 {0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},
 {0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},
 {0x7f,0x49,0x49,0x49,0x41},{0x7f,0x09,0x09,0x09,0x01},
 {0x3e,0x41,0x49,0x49,0x7a},{0x7f,0x08,0x08,0x08,0x7f},
 {0x00,0x41,0x7f,0x41,0x00},{0x20,0x40,0x41,0x3f,0x01},
 {0x7f,0x08,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},
 {0x7f,0x02,0x0c,0x02,0x7f},{0x7f,0x04,0x08,0x10,0x7f},
 {0x3e,0x41,0x41,0x41,0x3e},{0x7f,0x09,0x09,0x09,0x06},
 {0x3e,0x41,0x51,0x21,0x5e},{0x7f,0x09,0x19,0x29,0x46},
 {0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7f,0x01,0x01},
 {0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},
 {0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,0x08,0x14,0x63},
 {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},
 {0x3e,0x51,0x49,0x45,0x3e},{0x00,0x42,0x7f,0x40,0x00},
 {0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},
 {0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},
 {0x3c,0x4a,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
 {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1e}
};

extern "C" {
static void exit_callback()
{
    if (context) {
        gcmSetWaitFlip(context);
        rsxFinish(context, 1);
    }
}
static void sysutil_callback(u64 status, u64 param, void *usrdata)
{
    (void)param; (void)usrdata;
    if (status == SYSUTIL_EXIT_GAME) running = 0;
}
}

static u32 rgb(u8 r, u8 g, u8 b) { return ((u32)r << 16) | ((u32)g << 8) | (u32)b; }

static void rect(int x, int y, int w, int h, u32 color)
{
    if (!color_buffer[curr_fb] || w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > (int)display_width ? (int)display_width : x + w;
    int y1 = y + h > (int)display_height ? (int)display_height : y + h;
    for (int py = y0; py < y1; ++py) {
        u32 *row = color_buffer[curr_fb] + py * display_width;
        for (int px = x0; px < x1; ++px) row[px] = color;
    }
}

static int glyph_index(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '0' && c <= '9') return 26 + c - '0';
    return -1;
}

static void text(int x, int y, const char *s, int scale, u32 color)
{
    int start = x;
    for (; *s; ++s) {
        char c = *s;
        if (c == '\n') { x = start; y += 9 * scale; continue; }
        int index = glyph_index(c);
        if (index >= 0) {
            for (int col = 0; col < 5; ++col) {
                u8 bits = font5x7[index][col];
                for (int row = 0; row < 7; ++row) {
                    if (bits & (1u << row))
                        rect(x + col * scale, y + row * scale, scale, scale, color);
                }
            }
        } else if (c == '-') {
            rect(x + scale, y + 3 * scale, 3 * scale, scale, color);
        } else if (c == '>') {
            rect(x, y + 2 * scale, scale, scale, color);
            rect(x + scale, y + 3 * scale, scale, scale, color);
            rect(x, y + 4 * scale, scale, scale, color);
        } else if (c == '.') {
            rect(x + 2 * scale, y + 6 * scale, scale, scale, color);
        }
        x += 6 * scale;
    }
}

static void border(int x, int y, int w, int h, u32 color, int t)
{
    rect(x, y, w, t, color);
    rect(x, y + h - t, w, t, color);
    rect(x, y, t, h, color);
    rect(x + w - t, y, t, h, color);
}

static void draw_screen()
{
    const u32 background = rgb(8, 14, 27);
    const u32 panel = rgb(17, 29, 48);
    const u32 panel2 = rgb(24, 42, 67);
    const u32 white = rgb(236, 244, 255);
    const u32 muted = rgb(126, 148, 181);
    const u32 cyan = rgb(101, 226, 224);
    const int W = (int)display_width, H = (int)display_height;
    const int margin = W / 18;
    const int topH = H / 5;
    const int leftW = W * 39 / 100;
    const int gap = W / 35;
    const int rightX = margin + leftW + gap;
    const int rightW = W - rightX - margin;
    const int contentY = topH + H / 18;
    const int rowH = (H - contentY - H / 7) / 5;

    rect(0, 0, W, H, background);
    rect(0, 0, W, topH, rgb(13, 24, 42));
    rect(0, topH - 3, W, 3, cyan);
    text(margin, H / 20, "LUCXSTORE", 4, cyan);
    text(margin, H / 20 + 4 * 10 * 4, "PLAYSTATION 3 HOMEbrew CATALOG", 1, muted);

    rect(margin - 2, contentY - 2, leftW, rowH * 5 + 4, panel);
    border(margin - 2, contentY - 2, leftW, rowH * 5 + 4, rgb(42, 63, 91), 2);
    text(margin + 12, contentY - 25, "CATEGORIES", 1, muted);

    for (int i = 0; i < categoryCount; ++i) {
        int y = contentY + i * rowH;
        if (i == selected) {
            rect(margin + 5, y + 3, leftW - 10, rowH - 6, panel2);
            rect(margin + 5, y + 3, 4, rowH - 6, cyan);
        }
        text(margin + 20, y + rowH / 2 - 7, categories[i], 2, i == selected ? cyan : white);
    }

    rect(rightX, contentY - 2, rightW, rowH * 5 + 4, panel);
    border(rightX, contentY - 2, rightW, rowH * 5 + 4, rgb(42, 63, 91), 2);
    text(rightX + 18, contentY + 22, opened ? "CATEGORY" : "WELCOME", 2, cyan);
    text(rightX + 18, contentY + 68, opened ? categories[selected] : "LUCXSTORE", 3, white);
    text(rightX + 18, contentY + 124, "PS3 HOMEBREW", 2, muted);
    text(rightX + 18, contentY + 154, "CATALOG", 2, muted);
    rect(rightX + 18, contentY + 198, rightW - 36, 2, rgb(42, 63, 91));
    if (opened) {
        text(rightX + 18, contentY + 218, "MORE CONTENT SOON", 1, cyan);
        text(rightX + 18, contentY + 242, "XML AND COVERS NEXT", 1, muted);
    } else {
        text(rightX + 18, contentY + 218, "SELECT A CATEGORY", 1, cyan);
        text(rightX + 18, contentY + 242, "WITH THE CONTROLLER", 1, muted);
    }

    const int footerY = H - H / 12;
    rect(0, footerY - 8, W, 2, rgb(37, 54, 78));
    text(margin, footerY + 4, opened ? "CIRCLE BACK" : "UP DOWN MOVE   CROSS OPEN", 1, muted);
    text(W - margin - 110, footerY + 4, "ALPHA 0.1", 1, cyan);
}

int main(int argc, const char *argv[])
{
    (void)argc; (void)argv;
    void *host_addr = memalign(HOST_ADDR_ALIGNMENT, HOSTBUFFER_SIZE);
    if (!host_addr) return 1;

    init_screen(host_addr, HOSTBUFFER_SIZE);
    ioPadInit(7);
    sysUtilRegisterCallback(0, sysutil_callback, NULL);
    atexit(exit_callback);
    setRenderTarget(curr_fb);

    u8 wasUp = 0, wasDown = 0, wasCross = 0, wasCircle = 0;
    while (running) {
        sysUtilCheckCallback();
        padInfo info;
        memset(&info, 0, sizeof(info));
        ioPadGetInfo(&info);
        if (info.status[0]) {
            padData pad;
            memset(&pad, 0, sizeof(pad));
            ioPadGetData(0, &pad);
            if (!opened) {
                if (pad.BTN_UP && !wasUp) selected = (selected + categoryCount - 1) % categoryCount;
                if (pad.BTN_DOWN && !wasDown) selected = (selected + 1) % categoryCount;
                if (pad.BTN_CROSS && !wasCross) opened = 1;
            } else if (pad.BTN_CIRCLE && !wasCircle) {
                opened = 0;
            }
            wasUp = pad.BTN_UP;
            wasDown = pad.BTN_DOWN;
            wasCross = pad.BTN_CROSS;
            wasCircle = pad.BTN_CIRCLE;
        }
        draw_screen();
        flip();
    }
    exit_callback();
    return 0;
}
