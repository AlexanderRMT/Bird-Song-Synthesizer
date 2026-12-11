#ifndef __PARAMS_H
#define __PARAMS_H
#include <stdint.h>
#include <stdbool.h>

#define frequencyUpdate 44016

typedef uint16_t (*callbackFunction)(void);
typedef enum {
    CHIRP1,
    CHIRP2,
    SWOOP1,
    SWOOP2,
    SWOOP3,
    SILENCE
} soundProduced;

typedef struct {
    float    freq;
    float    amp;
    uint32_t length;
} birdTuple;

typedef struct {
    const char *name;  // shown on the display (A-Z, 0-9, space % / : -)
    float swoopLow;    // 1740 Hz
    float swoopHigh;   // 2000 Hz
    float chirpStart;  // 2000 Hz
    float chirpEnd;    // 7000 Hz
    uint32_t length;   // 5720 samples (130 ms)
    float amplitude;   // A
} synthParams;

// One entry per knob-adjustable parameter. paramTable holds the name, unit and
// range of each; use it for the pot scaling, the CLI set limits and the display
// bars so all three always agree.
typedef enum {
    PARAM_SWOOP_LOW,
    PARAM_SWOOP_HIGH,
    PARAM_CHIRP_START,
    PARAM_CHIRP_END,
    PARAM_LENGTH,
    PARAM_AMPLITUDE,
    NUM_PARAMS
} paramId;

typedef struct {
    const char *name;   // display label (A-Z, 0-9, space % / : -)
    const char *unit;   // appended to the value, "" for none
    float min;
    float max;
} paramInfo;

extern const paramInfo paramTable[NUM_PARAMS];

#define PARAMS_PER_PAGE 2
#define NUM_PAGES       ((NUM_PARAMS + PARAMS_PER_PAGE - 1) / PARAMS_PER_PAGE)
extern volatile uint8_t currPage;            // knob page: which params the pots control

float paramGet(paramId id);
// Clamps to paramTable[id].min..max. Only the custom preset can be changed:
// returns false and changes nothing while any other preset is loaded.
bool  paramSet(paramId id, float value);

extern volatile synthParams params;          // the live settings
extern const synthParams presets[];          // built-in species, then CUSTOM last
extern const uint8_t numPresets;
extern const uint8_t customPresetIndex;      // the one editable preset; starts as the cardinal
                                             // (read its live values with paramGet, not presets[])
bool presetIsEditable(uint8_t index);
extern volatile uint8_t currPreset;

void loadPreset(uint8_t index);

#endif /* __PARAMS_H */
