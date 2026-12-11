#include "params.h"

const synthParams presets[] = {
    {   // 0: Northern Cardinal (Cornell)
        .swoopLow   = 1740.0f,
        .swoopHigh  = 2000.0f,
        .chirpStart = 2000.0f,
        .chirpEnd   = 7000.0f,
        .length     = 5720,
        .amplitude  = 1740.0f,
    },
    {   // 1: second species, fill in for M2
        .swoopLow   = 3000.0f,
        .swoopHigh  = 3600.0f,
        .chirpStart = 4500.0f,
        .chirpEnd   = 2500.0f,     // falling chirp
        .length     = 4400,        // 100 ms
        .amplitude  = 1740.0f,
    },
};

const uint8_t numPresets = sizeof(presets) / sizeof(presets[0]);

volatile synthParams params;
volatile uint8_t currPreset = 0;
void loadPreset(uint8_t index)
{
    if (index < numPresets) {
        params = presets[index];
        currPreset = index;
    }
}