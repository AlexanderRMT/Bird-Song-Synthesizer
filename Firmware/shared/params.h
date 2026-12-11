#ifndef __PARAMS_H
#define __PARAMS_H
#include <stdint.h>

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
    float swoopLow;    // 1740 Hz
    float swoopHigh;   // 2000 Hz
    float chirpStart;  // 2000 Hz
    float chirpEnd;    // 7000 Hz
    uint32_t length;   // 5720 samples (130 ms)
    float amplitude;   // A
} synthParams;

extern volatile synthParams params;          // the live settings
extern const synthParams presets[];          // built-in species
extern const uint8_t numPresets;
extern volatile uint8_t currPreset;

void loadPreset(uint8_t index);

#endif /* __PARAMS_H */
