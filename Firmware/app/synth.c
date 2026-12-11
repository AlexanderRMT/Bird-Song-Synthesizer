#include "params.h"
#include "math.h"


#define PHASE_PER_HZ (4294967296.0f / frequencyUpdate)   // ≈ 97,578
#define PI_F 3.14159265358979323846f
#define SINE_TABLE_SIZE 256

static float sineTable[SINE_TABLE_SIZE];
static volatile uint32_t phase;
static volatile uint32_t n;
static volatile soundProduced currentSound;
static volatile uint8_t active;

void synthInit() {
    for (int i = 0; i < SINE_TABLE_SIZE; i++) {
        sineTable[i] = sinf(i * (2 * PI_F / SINE_TABLE_SIZE)); 
    } 
}

static synthParams current;

static float chirpK;

void synthStart(soundProduced s) 
{
    current = params;
    chirpK = (current.chirpEnd - current.chirpStart) / ((float)current.length * (float)current.length);

    currentSound = s;
    n = 0;
    phase = 0;
    active = 1;
   
}

uint8_t synthBusy(void) 
{
    return active;
}

static float swoopFreq(uint32_t sample) 
{
    return current.swoopLow + (current.swoopHigh - current.swoopLow) * sineTable[128 * sample / current.length];
}

static float chirpFreq(uint32_t sample) 
{
    return chirpK * sample * sample + current.chirpStart;
}

static float envelope(uint32_t sample) // ramps sound up to prevent popping sound
{
    if (sample < 1000) {
        return sample / 1000.0f;
    }
    else if (sample >= current.length - 1000) {
        return (current.length - sample) / 1000.0f;
    }
    return 1.0f;
}


static uint32_t freqToInc(float f)
{
    return (uint32_t)(f * PHASE_PER_HZ);
}

uint16_t synthNextSample(void) 
{
    if (!active) {
        return 2048;
    }
    switch (currentSound) {
        case CHIRP1:
            phase += freqToInc(chirpFreq(n));
            break;
        
        case SWOOP1:
            phase += freqToInc(swoopFreq(n));
            break;
    }
    n += 1;
    if (n == current.length) {
        active = 0;
    }
    if (currentSound == SILENCE) {
        return 2048;
    }
    return 2048 + current.amplitude * envelope(n) * sineTable[phase >> 24];
}