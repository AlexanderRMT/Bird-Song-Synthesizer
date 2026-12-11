#include "ui.h"
#include "ssd1309.h"
#include "params.h"
#include "sequencer.h"
#include "synth.h"
#include <stdio.h>

// 3x5 font, row-based: 5 rows per character, each row's 3 low bits are the
// pixels (bit 2 = left column, bit 0 = right column).
static const uint8_t fontDigits[10][5] = {
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7},
};
static const uint8_t fontAlpha[26][5] = {
    {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},
    {7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,2},
    {5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{6,5,5,5,5},{2,5,5,5,2},
    {6,5,6,4,4},{2,5,5,6,3},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},
    {5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},
    {7,1,2,4,7},
};
static const uint8_t glyphSpace[5]   = {0,0,0,0,0};
static const uint8_t glyphPercent[5] = {5,1,2,4,5};
static const uint8_t glyphSlash[5]   = {1,1,2,4,4};
static const uint8_t glyphColon[5]   = {0,2,0,2,0};
static const uint8_t glyphDash[5]    = {0,0,7,0,0};

#define GLYPH_W     3
#define GLYPH_H     5
#define CHAR_STEP   (GLYPH_W + 1)   // 3 pixels of character + 1 of space

#define BAR_HEIGHT  7
#define BAR_INNER_W (OLED_WIDTH - 4)

static void fillRect(int x, int y, int w, int h) {
    for (int j = y; j < y + h; j++) {
        for (int i = x; i < x + w; i++) {
            if (i >= 0 && i < OLED_WIDTH && j >= 0 && j < OLED_HEIGHT) {
                ssd1309SetPixel((uint8_t)i, (uint8_t)j, 1);
            }
        }
    }
}

static void drawRect(int x, int y, int w, int h) {
    fillRect(x, y, w, 1);               // top
    fillRect(x, y + h - 1, w, 1);       // bottom
    fillRect(x, y, 1, h);               // left
    fillRect(x + w - 1, y, 1, h);       // right
}

static const uint8_t *glyph(char c) {
    if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    if (c >= '0' && c <= '9') return fontDigits[c - '0'];
    if (c >= 'A' && c <= 'Z') return fontAlpha[c - 'A'];
    switch (c) {
        case '%': return glyphPercent;
        case '/': return glyphSlash;
        case ':': return glyphColon;
        case '-': return glyphDash;
        default:  return glyphSpace;
    }
}

static void drawText(int x, int y, const char *str, int scale) {
    for (; *str; str++) {
        const uint8_t *rows = glyph(*str);
        for (int r = 0; r < GLYPH_H; r++) {
            for (int col = 0; col < GLYPH_W; col++) {
                if (rows[r] & (4 >> col)) {
                    fillRect(x + col * scale, y + r * scale, scale, scale);
                }
            }
        }
        x += CHAR_STEP * scale;
    }
}

static int textWidth(const char *str, int scale) {
    int n = 0;
    while (str[n]) n++;
    return n * CHAR_STEP * scale;
}

// Name on the left, value+unit right-aligned, and a bar showing where the
// value sits between the parameter's min and max.
static void drawParam(int y, paramId id) {
    const paramInfo *info = &paramTable[id];
    float value = paramGet(id);

    char buf[16];
    snprintf(buf, sizeof buf, "%u%s", (unsigned)value, info->unit);   // integers only: nano.specs

    drawText(0, y, info->name, 1);
    drawText(OLED_WIDTH - textWidth(buf, 1), y, buf, 1);

    drawRect(0, y + 7, OLED_WIDTH, BAR_HEIGHT);
    int w = (int)(BAR_INNER_W * (value - info->min) / (info->max - info->min));
    if (w < 0) w = 0;
    if (w > BAR_INNER_W) w = BAR_INNER_W;
    fillRect(2, y + 9, w, 3);
}

void uiDraw(void) {
    ssd1309Clear();

    // Title and mode
    drawText(0, 0, presets[currPreset].name, 2);
    const char *mode = sequencerIsRecording()   ? "REC"
                     : sequencerIsParroting()   ? "PARROT"
                     : sequencerIsPlayingSong() ? "SEQ" : "PLAY";
    drawText(OLED_WIDTH - textWidth(mode, 1), 0, mode, 1);

    // Busy dot while a sound is playing
    if (synthBusy()) {
        fillRect(123, 7, 4, 4);
    }

    // Knob page and its two parameters
    uint8_t page = currPage;
    if (page >= NUM_PAGES) page = 0;

    char buf[16];
    snprintf(buf, sizeof buf, "PAGE %u/%u", (unsigned)(page + 1), (unsigned)NUM_PAGES);
    drawText(0, 13, buf, 1);

    static const int paramY[PARAMS_PER_PAGE] = {24, 44};
    for (int i = 0; i < PARAMS_PER_PAGE; i++) {
        int id = page * PARAMS_PER_PAGE + i;
        if (id < NUM_PARAMS) {
            drawParam(paramY[i], (paramId)id);
        }
    }

    ssd1309Flush();
}
