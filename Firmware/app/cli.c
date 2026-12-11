#include "cli.h"
#include "params.h"
#include "uart.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CLI_LINE_MAX   64U
#define CLI_MAX_TOKENS 8U
#define CLI_MAX_BYTES_PER_STEP 32U   // keep each main-loop pass short

static char line[CLI_LINE_MAX];
static uint8_t lineLen;
static bool lastWasCR;
static uint8_t escState;   // 0 = normal, 1 = got ESC, 2 = inside ESC [ ... sequence

/* ---------- output ---------- */

// sendText() drops bytes when the TX queue is full, so keep offering the rest
// until it is all queued. Only long replies (help, get) ever wait here.
static void cliWrite(const char *text, size_t len)
{
    while (len > 0U) {
        size_t sent = sendText((char *)text, len);
        text += sent;
        len -= sent;
    }
}

static void cliPrint(const char *text)
{
    cliWrite(text, strlen(text));
}

// nano.specs printf has no %f, so format floats by hand (two decimals,
// trailing zeros dropped).
static void formatFloat(char *out, size_t size, float value)
{
    bool negative = value < 0.0f;
    if (negative) {
        value = -value;
    }
    uint32_t scaled = (uint32_t)(value * 100.0f + 0.5f);
    uint32_t whole = scaled / 100U;
    uint32_t frac = scaled % 100U;
    const char *sign = negative ? "-" : "";

    if (frac == 0U) {
        snprintf(out, size, "%s%lu", sign, (unsigned long)whole);
    } else if (frac % 10U == 0U) {
        snprintf(out, size, "%s%lu.%lu", sign, (unsigned long)whole, (unsigned long)(frac / 10U));
    } else {
        snprintf(out, size, "%s%lu.%02lu", sign, (unsigned long)whole, (unsigned long)frac);
    }
}

static void printParam(paramId id)
{
    const paramInfo *info = &paramTable[id];
    char value[16], lo[16], hi[16], out[96];

    formatFloat(value, sizeof value, paramGet(id));
    formatFloat(lo, sizeof lo, info->min);
    formatFloat(hi, sizeof hi, info->max);
    snprintf(out, sizeof out, "  %-12s %8s %-3s (%s..%s)\r\n",
             info->name, value, info->unit, lo, hi);
    cliPrint(out);
}

/* ---------- parsing helpers ---------- */

static char lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

static bool isSeparator(char c)
{
    return c == ' ' || c == '_' || c == '-';
}

// Case-insensitive compare that ignores spaces, '_' and '-', so
// "chirpstart", "chirp_start" and "CHIRP START" all match.
static bool nameMatches(const char *typed, const char *name)
{
    for (;;) {
        while (isSeparator(*typed)) typed++;
        while (isSeparator(*name)) name++;
        if (*typed == '\0' || *name == '\0') {
            return *typed == *name;
        }
        if (lower(*typed) != lower(*name)) {
            return false;
        }
        typed++;
        name++;
    }
}

static bool parseFloat(const char *s, float *out)
{
    bool negative = false;
    bool anyDigit = false;
    float value = 0.0f;

    if (*s == '-' || *s == '+') {
        negative = (*s == '-');
        s++;
    }
    while (*s >= '0' && *s <= '9') {
        value = value * 10.0f + (float)(*s - '0');
        anyDigit = true;
        s++;
    }
    if (*s == '.') {
        float scale = 0.1f;
        s++;
        while (*s >= '0' && *s <= '9') {
            value += (float)(*s - '0') * scale;
            scale *= 0.1f;
            anyDigit = true;
            s++;
        }
    }
    if (!anyDigit || *s != '\0') {
        return false;
    }
    *out = negative ? -value : value;
    return true;
}

static bool parseUint(const char *s, uint32_t *out)
{
    uint32_t value = 0U;
    if (*s == '\0') {
        return false;
    }
    while (*s != '\0') {
        if (*s < '0' || *s > '9' || value > 100000U) {
            return false;
        }
        value = value * 10U + (uint32_t)(*s - '0');
        s++;
    }
    *out = value;
    return true;
}

// Finds a parameter by name, or by its number as listed by "get" (1-based).
static bool findParam(const char *typed, paramId *out)
{
    uint32_t number;
    if (parseUint(typed, &number)) {
        if (number >= 1U && number <= NUM_PARAMS) {
            *out = (paramId)(number - 1U);
            return true;
        }
        return false;
    }
    for (uint8_t i = 0; i < NUM_PARAMS; i++) {
        if (nameMatches(typed, paramTable[i].name)) {
            *out = (paramId)i;
            return true;
        }
    }
    return false;
}

// Joins tokens [first, last) back into one string with single spaces, so
// multi-word parameter names like "chirp start" work.
static void joinTokens(char *out, size_t size, char **tokens, uint8_t first, uint8_t last)
{
    out[0] = '\0';
    for (uint8_t i = first; i < last; i++) {
        if (i > first) {
            strncat(out, " ", size - strlen(out) - 1U);
        }
        strncat(out, tokens[i], size - strlen(out) - 1U);
    }
}

/* ---------- commands ---------- */

static void cmdHelp(void)
{
    cliPrint("Commands:\r\n"
             "  help                 this list\r\n"
             "  get [param]          show all params, or one\r\n"
             "  set <param> <value>  set a param (CUSTOM preset only)\r\n");
    cliPrint("  preset [n]           list presets, or load preset n\r\n"
             "  page [n]             show or select the knob page\r\n"
             "<param> is a name (e.g. chirp start, swooplo) or its number from get.\r\n");
}

static void cmdGet(char **tokens, uint8_t count)
{
    if (count == 1U) {
        for (uint8_t i = 0; i < NUM_PARAMS; i++) {
            char num[8];
            snprintf(num, sizeof num, "%u", (unsigned)(i + 1U));
            cliPrint(num);
            printParam((paramId)i);
        }
        return;
    }
    char name[CLI_LINE_MAX];
    paramId id;
    joinTokens(name, sizeof name, tokens, 1U, count);
    if (!findParam(name, &id)) {
        cliPrint("unknown param (try: get)\r\n");
        return;
    }
    printParam(id);
}

static void cmdSet(char **tokens, uint8_t count)
{
    if (count < 3U) {
        cliPrint("usage: set <param> <value>\r\n");
        return;
    }
    char name[CLI_LINE_MAX];
    paramId id;
    float value;
    joinTokens(name, sizeof name, tokens, 1U, (uint8_t)(count - 1U));
    if (!findParam(name, &id)) {
        cliPrint("unknown param (try: get)\r\n");
        return;
    }
    if (!parseFloat(tokens[count - 1U], &value)) {
        cliPrint("bad value\r\n");
        return;
    }
    if (!presetIsEditable(currPreset)) {
        char out[80];
        snprintf(out, sizeof out, "%s is read-only, load preset %u (%s) to edit\r\n",
                 presets[currPreset].name, (unsigned)(customPresetIndex + 1U),
                 presets[customPresetIndex].name);
        cliPrint(out);
        return;
    }
    const paramInfo *info = &paramTable[id];
    if (value < info->min || value > info->max) {
        cliPrint("out of range, clamped\r\n");
    }
    paramSet(id, value);
    printParam(id);
}

static void cmdPreset(char **tokens, uint8_t count)
{
    if (count == 1U) {
        for (uint8_t i = 0; i < numPresets; i++) {
            char out[48];
            snprintf(out, sizeof out, "%c %u %s%s\r\n",
                     (i == currPreset) ? '*' : ' ', (unsigned)(i + 1U), presets[i].name,
                     presetIsEditable(i) ? " (editable)" : "");
            cliPrint(out);
        }
        return;
    }
    uint32_t number;
    if (!parseUint(tokens[1], &number) || number < 1U || number > numPresets) {
        char out[40];
        snprintf(out, sizeof out, "preset must be 1..%u\r\n", (unsigned)numPresets);
        cliPrint(out);
        return;
    }
    loadPreset((uint8_t)(number - 1U));
    char out[48];
    snprintf(out, sizeof out, "loaded %s\r\n", presets[currPreset].name);
    cliPrint(out);
}

static void cmdPage(char **tokens, uint8_t count)
{
    char out[64];
    if (count >= 2U) {
        uint32_t number;
        if (!parseUint(tokens[1], &number) || number < 1U || number > NUM_PAGES) {
            snprintf(out, sizeof out, "page must be 1..%u\r\n", (unsigned)NUM_PAGES);
            cliPrint(out);
            return;
        }
        currPage = (uint8_t)(number - 1U);
    }
    uint8_t page = currPage;
    snprintf(out, sizeof out, "page %u/%u: knobs control\r\n",
             (unsigned)(page + 1U), (unsigned)NUM_PAGES);
    cliPrint(out);
    for (uint8_t i = 0; i < PARAMS_PER_PAGE; i++) {
        uint8_t id = (uint8_t)(page * PARAMS_PER_PAGE + i);
        if (id < NUM_PARAMS) {
            printParam((paramId)id);
        }
    }
}

static void runLine(char *text)
{
    char *tokens[CLI_MAX_TOKENS];
    uint8_t count = 0;

    for (char *tok = strtok(text, " \t"); tok != NULL && count < CLI_MAX_TOKENS;
         tok = strtok(NULL, " \t")) {
        tokens[count++] = tok;
    }
    if (count == 0U) {
        return;
    }

    const char *cmd = tokens[0];
    if (nameMatches(cmd, "help") || strcmp(cmd, "?") == 0) {
        cmdHelp();
    } else if (nameMatches(cmd, "get")) {
        cmdGet(tokens, count);
    } else if (nameMatches(cmd, "set")) {
        cmdSet(tokens, count);
    } else if (nameMatches(cmd, "preset")) {
        cmdPreset(tokens, count);
    } else if (nameMatches(cmd, "page")) {
        cmdPage(tokens, count);
    } else {
        cliPrint("unknown command (try: help)\r\n");
    }
}

/* ---------- line editing ---------- */

static void cliPrompt(void)
{
    cliPrint("> ");
}

void cliInit(void)
{
    lineLen = 0U;
    lastWasCR = false;
    escState = 0U;
    cliPrint("\r\nBird Song Synthesizer, type help\r\n");
    cliPrompt();
}

void cliStep(void)
{
    for (uint8_t n = 0; n < CLI_MAX_BYTES_PER_STEP; n++) {
        uint16_t got = getAByte();
        if (got > 0xFFU) {
            return;   // nothing waiting
        }
        char c = (char)got;

        // Swallow terminal escape sequences (arrow keys etc.): ESC [ ... letter.
        if (escState == 1U) {
            escState = (c == '[') ? 2U : 0U;
            continue;
        }
        if (escState == 2U) {
            if (c >= 0x40 && c <= 0x7E) {
                escState = 0U;
            }
            continue;
        }
        if (c == 0x1B) {
            escState = 1U;
            continue;
        }

        if (c == '\r' || c == '\n') {
            // Treat CR, LF and CRLF all as one Enter.
            bool skip = (c == '\n' && lastWasCR);
            lastWasCR = (c == '\r');
            if (skip) {
                continue;
            }
            cliPrint("\r\n");
            line[lineLen] = '\0';
            runLine(line);
            lineLen = 0U;
            cliPrompt();
            continue;
        }
        lastWasCR = false;

        if (c == '\b' || c == 0x7F) {
            if (lineLen > 0U) {
                lineLen--;
                cliPrint("\b \b");
            }
        } else if (c == 0x03) {           // Ctrl-C: drop the line
            lineLen = 0U;
            cliPrint("^C\r\n");
            cliPrompt();
        } else if (c >= ' ' && c <= '~') {
            if (lineLen < CLI_LINE_MAX - 1U) {
                line[lineLen++] = c;
                cliWrite(&c, 1U);
            }
        }
        // other control characters are ignored
    }
}
