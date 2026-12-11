#include "params.h"

const synthParams presets[] = {
    {   // 0: Northern Cardinal (Cornell)
        .name       = "CARDINAL",
        .swoopLow   = 1740.0f,
        .swoopHigh  = 2000.0f,
        .chirpStart = 2000.0f,
        .chirpEnd   = 7000.0f,
        .length     = 5720,
        .amplitude  = 1740.0f,
    },
    {   // 1: second species
        .name       = "SPECIES 2",
        .swoopLow   = 3000.0f,
        .swoopHigh  = 3600.0f,
        .chirpStart = 4500.0f,
        .chirpEnd   = 2500.0f,     
        .length     = 4400,        
        .amplitude  = 1740.0f,
    },
};

const paramInfo paramTable[NUM_PARAMS] = {
    [PARAM_SWOOP_LOW]   = { "SWOOP LO",    "HZ",  500.0f,  8000.0f },
    [PARAM_SWOOP_HIGH]  = { "SWOOP HI",    "HZ",  500.0f,  8000.0f },
    [PARAM_CHIRP_START] = { "CHIRP START", "HZ",  500.0f, 10000.0f },
    [PARAM_CHIRP_END]   = { "CHIRP END",   "HZ",  500.0f, 10000.0f },
    [PARAM_LENGTH]      = { "LENGTH",      "",   1000.0f, 22000.0f },  // samples
    [PARAM_AMPLITUDE]   = { "AMPLITUDE",   "",      0.0f,  2047.0f },  // DAC is 12-bit around 2048
};

volatile uint8_t currPage = 0;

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

float paramGet(paramId id)
{
    switch (id) {
        case PARAM_SWOOP_LOW:   return params.swoopLow;
        case PARAM_SWOOP_HIGH:  return params.swoopHigh;
        case PARAM_CHIRP_START: return params.chirpStart;
        case PARAM_CHIRP_END:   return params.chirpEnd;
        case PARAM_LENGTH:      return (float)params.length;
        case PARAM_AMPLITUDE:   return params.amplitude;
        default:                return 0.0f;
    }
}

void paramSet(paramId id, float value)
{
    if (id >= NUM_PARAMS) {
        return;
    }
    if (value < paramTable[id].min) value = paramTable[id].min;
    if (value > paramTable[id].max) value = paramTable[id].max;

    switch (id) {
        case PARAM_SWOOP_LOW:   params.swoopLow   = value; break;
        case PARAM_SWOOP_HIGH:  params.swoopHigh  = value; break;
        case PARAM_CHIRP_START: params.chirpStart = value; break;
        case PARAM_CHIRP_END:   params.chirpEnd   = value; break;
        case PARAM_LENGTH:      params.length     = (uint32_t)value; break;
        case PARAM_AMPLITUDE:   params.amplitude  = value; break;
        default: break;
    }
}
