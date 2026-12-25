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

struct CatalogItem {
    const char *title;
    const char *description;
    const char *version;
    const char *source;
    int style;
};

static int running = 1;
static int screen = 0;
static int selectedCategory = 0;
static int selectedItem = 0;
static const char *categories[] = {"JUEGOS","HOMEBREWS","PORTS","FIXES","CREDITOS"};
static const int categoryCount = 5;

static const CatalogItem games[] = {
    {"SGT PUZZLES","COLECCION DE 33 JUEGOS DE LOGICA Y ROMPECABEZAS.\nHOMEbrew GRATUITO PARA PLAYSTATION 3.","VERSION 1.0","BREWOLOGY",0},
    {"WINTERS END","JUEGO HOMEbrew DE UN MUNECO DE NIEVE.\nRECOLECTA NIEVE Y EXPLORA.","VERSION 1.0","BREWOLOGY",1},
    {"UFO RACER","CARRERAS ARCADE CON OVNIS.\nJUEGO INDEPENDIENTE PARA PS3.","VERSION 3.4","BREWOLOGY",2},
    {"WE ARE NOWHERE","EXPERIMENTO DE HUMOR ABSURDO.\nUNA CONVERSACION MUY EXTRANA.","VERSION 0.2","BREWOLOGY",3}
};
static const CatalogItem homebrews[] = {
    {"PKGI PS3","CATALOGO Y DESCARGADOR DE CONTENIDO HOMEbrew.\nEL CONTENIDO DEPENDE DE LAS LISTAS CONFIGURADAS.","VERSION 1.3.0","BUCANERO / GITHUB",1},
    {"APOLLO SAVE TOOL","HERRAMIENTA PARA ADMINISTRAR PARTIDAS GUARDADAS.\nINCLUYE FUNCIONES DE COPIA Y UTILIDADES.","VERSION 2.5.0","BUCANERO / GITHUB",2},
    {"WEBMAN MOD","GESTION DE JUEGOS, SERVIDOR WEB Y UTILIDADES\nPARA CONSOLAS CON HEN O CFW.","VERSION 1.47.50","ALDOSTOOLS / GITHUB",3}
};
static const CatalogItem ports[] = {
    {"YAMAGI QUAKE2","PORT DEL MOTOR QUAKE 2 PARA PS3.\nLOS ARCHIVOS PAK DEL JUEGO NO ESTAN INCLUIDOS.","VERSION 1.3","BREWOLOGY",4},
    {"XASH3D FWGS","MOTOR PORTADO A PS3 PARA JUEGOS COMPATIBLES.\nREQUIERE ARCHIVOS ORIGINALES APORTADOS POR VOS.","VERSION 1.7","BREWOLOGY",5}
};
static const CatalogItem credits[] = {
    {"LUCXSTORE","PROYECTO Y DISENO DE LUCXSTORE.\nCATALOGO COMUNITARIO PARA PLAYSTATION 3.","ALPHA 0.2","LUCX",0},
    {"PSL1GHT","SDK HOMEbrew UTILIZADO PARA COMPILAR\nLA APLICACION NATIVA DE PLAYSTATION 3.","OPEN SOURCE","PSL1GHT CONTRIBUTORS",1}
};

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

static u32 rgb(u8 r, u8 g, u8 b)
{
    return ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}

static void rect(int x, int y, int w, int h, u32 color)
{
    if (!color_buffer[curr_fb] || w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > (int)display_width ? (int)display_width : x + w;
    int y1 = y + h > (int)display_height ? (int)display_height : y + h;
    for (int py = y0; py < y1; ++py) {
        u32 *row = color_buffer[curr_fb] + py * display_width;
        for (int px = x0; px < x1; ++px) row[px] = color;
    }
}

static int glyph_index(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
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
        } else if (c == ':') {
            rect(x + 2 * scale, y + 2 * scale, scale, scale, color);
            rect(x + 2 * scale, y + 6 * scale, scale, scale, color);
        } else if (c == '/') {
            rect(x + 3 * scale, y, scale, scale, color);
            rect(x + 2 * scale, y + 2 * scale, scale, scale, color);
            rect(x + scale, y + 4 * scale, scale, scale, color);
            rect(x, y + 6 * scale, scale, scale, color);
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

static const CatalogItem *get_items(int category, int *count)
{
    switch (category) {
        case 0: *count = (int)(sizeof(games) / sizeof(games[0])); return games;
        case 1: *count = (int)(sizeof(homebrews) / sizeof(homebrews[0])); return homebrews;
        case 2: *count = (int)(sizeof(ports) / sizeof(ports[0])); return ports;
        case 4: *count = (int)(sizeof(credits) / sizeof(credits[0])); return credits;
        default: *count = 0; return NULL;
    }
}

static const CatalogItem *get_selected_item()
{
    int count = 0;
    const CatalogItem *items = get_items(selectedCategory, &count);
    if (!items || count <= 0) return NULL;
    if (selectedItem < 0) selectedItem = 0;
    if (selectedItem >= count) selectedItem = count - 1;
    return &items[selectedItem];
}

static void draw_cover(int x, int y, int w, int h, int style)
{
    const u32 colors[][3] = {
        {0x153653, 0x65e2e0, 0x2e7fa2},
        {0x202b5c, 0x8d8aff, 0x4b4bb4},
        {0x143e3e, 0x75e0b4, 0x237c73},
        {0x39274b, 0xe58dff, 0x8953a8},
        {0x3b3020, 0xffc979, 0x98713c},
        {0x183b51, 0x76c9ff, 0x327ca7}
    };
    int s = style % 6;
    rect(x, y, w, h, colors[s][0]);
    rect(x, y + h * 3 / 4, w, h / 4, rgb(7, 15, 30));
    rect(x + w / 12, y + h / 8, w / 3, h / 2, colors[s][2]);
    rect(x + w / 8, y + h / 5, w / 4, h / 3, colors[s][1]);
    rect(x + w / 2, y + h / 5, w / 3, h / 7, colors[s][1]);
    rect(x + w / 2, y + h * 2 / 5, w / 4, h / 9, colors[s][1]);
    rect(x + w / 2, y + h * 3 / 5, w / 5, h / 9, colors[s][1]);
    border(x, y, w, h, rgb(72, 101, 139), 2);
}

static void draw_category_screen(int margin, int contentY, int leftW, int rightX, int rightW, int panelH)
{
    const u32 white = rgb(236, 244, 255);
    const u32 muted = rgb(126, 148, 181);
    const u32 cyan = rgb(101, 226, 224);
    int rowH = panelH / categoryCount;

    rect(margin - 2, contentY - 2, leftW, panelH + 4, rgb(17, 29, 48));
    border(margin - 2, contentY - 2, leftW, panelH + 4, rgb(42, 63, 91), 2);
    text(margin + 14, contentY - 24, "CATEGORIES", 1, muted);
    for (int i = 0; i < categoryCount; ++i) {
        int y = contentY + i * rowH;
        if (i == selectedCategory) {
            rect(margin + 5, y + 3, leftW - 10, rowH - 6, rgb(24, 42, 67));
            rect(margin + 5, y + 3, 5, rowH - 6, cyan);
        }
        text(margin + 22, y + rowH / 2 - 7, categories[i], 2,
             i == selectedCategory ? cyan : white);
    }

    rect(rightX, contentY - 2, rightW, panelH + 4, rgb(17, 29, 48));
    border(rightX, contentY - 2, rightW, panelH + 4, rgb(42, 63, 91), 2);
    text(rightX + 26, contentY + 28, "WELCOME TO LUCXSTORE", 3, cyan);
    text(rightX + 26, contentY + 88, "HOMEbrew FOR PLAYSTATION 3", 2, white);
    text(rightX + 26, contentY + 132, "GAMES - APPS - PORTS - TOOLS", 2, muted);

    int artY = contentY + panelH / 2;
    int artW = rightW / 5;
    for (int i = 0; i < 3; ++i) {
        int ax = rightX + 30 + i * (artW + 24);
        draw_cover(ax, artY, artW, panelH / 3, i);
    }
    text(rightX + 30, contentY + panelH - 62, "SELECT A CATEGORY AND PRESS X", 1, cyan);
}

static void draw_items_screen(int rightX, int contentY, int rightW, int panelH)
{
    const u32 white = rgb(236, 244, 255);
    const u32 muted = rgb(126, 148, 181);
    const u32 cyan = rgb(101, 226, 224);
    int count = 0;
    const CatalogItem *items = get_items(selectedCategory, &count);

    rect(rightX, contentY - 2, rightW, panelH + 4, rgb(17, 29, 48));
    border(rightX, contentY - 2, rightW, panelH + 4, rgb(42, 63, 91), 2);
    text(rightX + 22, contentY + 22, categories[selectedCategory], 3, cyan);
    text(rightX + rightW - 180, contentY + 30, "CATALOG", 1, muted);

    if (!items || count == 0) {
        text(rightX + 30, contentY + panelH / 2 - 10, "NO VERIFIED ITEMS YET", 2, white);
        text(rightX + 30, contentY + panelH / 2 + 28, "CHECK BACK FOR NEW CONTENT", 1, muted);
        return;
    }

    int top = contentY + 78;
    int gap = 18;
    int cardW = (rightW - 3 * gap) / 2;
    int cardH = (panelH - 110) / 2;
    if (cardH < 128) cardH = 128;
    for (int i = 0; i < count; ++i) {
        int col = i % 2;
        int row = i / 2;
        int x = rightX + gap + col * (cardW + gap);
        int y = top + row * (cardH + gap);
        rect(x, y, cardW, cardH, i == selectedItem ? rgb(27, 52, 76) : rgb(21, 35, 55));
        border(x, y, cardW, cardH, i == selectedItem ? cyan : rgb(42, 63, 91), i == selectedItem ? 3 : 1);
        int coverW = cardW / 3;
        draw_cover(x + 10, y + 10, coverW - 18, cardH - 20, items[i].style);
        text(x + coverW, y + 26, items[i].title, 2, i == selectedItem ? cyan : white);
        text(x + coverW, y + 66, items[i].version, 1, muted);
        text(x + coverW, y + 92, items[i].source, 1, rgb(123, 190, 205));
    }
    text(rightX + 22, contentY + panelH - 30, "UP DOWN SELECT   X DETAILS   O BACK", 1, muted);
}

static void draw_detail_screen(int rightX, int contentY, int rightW, int panelH)
{
    const u32 white = rgb(236, 244, 255);
    const u32 muted = rgb(126, 148, 181);
    const u32 cyan = rgb(101, 226, 224);
    const CatalogItem *item = get_selected_item();
    rect(rightX, contentY - 2, rightW, panelH + 4, rgb(17, 29, 48));
    border(rightX, contentY - 2, rightW, panelH + 4, rgb(42, 63, 91), 2);

    if (!item) {
        text(rightX + 28, contentY + 70, "NO CONTENT IN THIS CATEGORY", 2, white);
        text(rightX + 28, contentY + 112, "PRESS CIRCLE TO RETURN", 1, muted);
        return;
    }

    int artW = rightW / 3;
    draw_cover(rightX + 28, contentY + 54, artW - 50, panelH - 110, item->style);
    int tx = rightX + artW + 12;
    text(tx, contentY + 60, item->title, 4, cyan);
    text(tx, contentY + 126, item->version, 2, white);
    text(tx, contentY + 178, item->description, 2, muted);
    text(tx, contentY + panelH - 106, "SOURCE:", 1, muted);
    text(tx + 72, contentY + panelH - 106, item->source, 1, cyan);
    text(tx, contentY + panelH - 70, "INFO ONLY - OPEN THE OFFICIAL SOURCE", 1, muted);
    text(tx, contentY + panelH - 48, "FOR DOWNLOAD AND INSTALL DETAILS", 1, muted);
}

static void draw_screen()
{
    const u32 background = rgb(8, 14, 27);
    const u32 muted = rgb(126, 148, 181);
    const u32 cyan = rgb(101, 226, 224);
    int W = (int)display_width;
    int H = (int)display_height;
    int margin = W / 18;
    int topH = H / 5;
    int leftW = W * 31 / 100;
    int gap = W / 35;
    int rightX = margin + leftW + gap;
    int rightW = W - rightX - margin;
    int contentY = topH + H / 18;
    int footerY = H - H / 12;
    int panelH = footerY - contentY - 22;

    rect(0, 0, W, H, background);
    rect(0, 0, W, topH, rgb(13, 24, 42));
    rect(0, topH - 3, W, 3, cyan);
    text(margin, H / 20, "LUCXSTORE", 4, cyan);
    text(margin, H / 20 + 4 * 10 * 4, "PLAYSTATION 3 HOMEbrew STORE", 1, muted);

    draw_category_screen(margin, contentY, leftW, rightX, rightW, panelH);
    if (screen == 1) draw_items_screen(rightX, contentY, rightW, panelH);
    if (screen == 2) draw_detail_screen(rightX, contentY, rightW, panelH);

    rect(0, footerY - 8, W, 2, rgb(37, 54, 78));
    if (screen == 0)
        text(margin, footerY + 4, "UP DOWN MOVE   X OPEN CATEGORY", 1, muted);
    else if (screen == 1)
        text(margin, footerY + 4, "UP DOWN SELECT   X DETAILS   O BACK", 1, muted);
    else
        text(margin, footerY + 4, "O BACK TO CATALOG", 1, muted);
    text(W - margin - 105, footerY + 4, "ALPHA 0.2", 1, cyan);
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
            if (pad.BTN_UP && !wasUp) {
                if (screen == 0) selectedCategory = (selectedCategory + categoryCount - 1) % categoryCount;
                else if (screen == 1) {
                    int count = 0; get_items(selectedCategory, &count);
                    if (count > 0) selectedItem = (selectedItem + count - 1) % count;
                }
            }
            if (pad.BTN_DOWN && !wasDown) {
                if (screen == 0) selectedCategory = (selectedCategory + 1) % categoryCount;
                else if (screen == 1) {
                    int count = 0; get_items(selectedCategory, &count);
                    if (count > 0) selectedItem = (selectedItem + 1) % count;
                }
            }
            if (pad.BTN_CROSS && !wasCross) {
                if (screen == 0) { screen = 1; selectedItem = 0; }
                else if (screen == 1) {
                    int count = 0; get_items(selectedCategory, &count);
                    if (count > 0) screen = 2;
                }
            }
            if (pad.BTN_CIRCLE && !wasCircle) {
                if (screen == 2) screen = 1;
                else if (screen == 1) screen = 0;
            }
            wasUp = pad.BTN_UP;
            wasDown = pad.BTN_DOWN;
            wasCross = pad.BTN_CROSS;
            wasCircle = pad.BTN_CIRCLE;
        }
        draw_screen();
        flip();
    }
    return 0;
}
