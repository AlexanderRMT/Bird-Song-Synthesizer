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

#define LOOP_GAP_SAMPLES (frequencyUpdate * 2 / 5)
#define FREQ_GLIDE 0.02f
#define AMP_GLIDE  0.005f
#define AMP_SNAP   0.01f

static const birdTuple *tupleList;
static volatile uint16_t tupleCount;
static volatile uint16_t tupleIndex;
static volatile uint32_t tupleLeft;
static float tupleFreq;
static float tupleAmp;
static float tupleScale;

void synthStartTuples(const birdTuple *tuples, uint16_t count)
{
    tupleList  = tuples;
    tupleCount = count;
    tupleIndex = 0;
    tupleLeft  = (count > 0) ? tuples[0].length : LOOP_GAP_SAMPLES;
    tupleFreq  = (count > 0) ? tuples[0].freq : 0.0f;
    tupleAmp   = 0.0f;
    tupleScale = params.amplitude;
    phase      = 0;
}

uint16_t synthTupleSample(void)
{
    float targetAmp = 0.0f;
    float targetFreq = tupleFreq;
    if (tupleIndex < tupleCount) {
        const birdTuple *t = &tupleList[tupleIndex];
        if (t->freq > 0.0f) {
            targetFreq = t->freq;
            targetAmp = t->amp;
        }
    }

    tupleAmp += (targetAmp - tupleAmp) * AMP_GLIDE;
    if (tupleAmp < AMP_SNAP) {
        tupleFreq = targetFreq;
    } else {
        tupleFreq += (targetFreq - tupleFreq) * FREQ_GLIDE;
    }

    if (--tupleLeft == 0) {
        tupleIndex++;
        if (tupleIndex == tupleCount) {
            tupleLeft = LOOP_GAP_SAMPLES;
        } else {
            if (tupleIndex > tupleCount) {
                tupleIndex = 0;
            }
            tupleLeft = tupleList[tupleIndex].length;
        }
    }

    phase += freqToInc(tupleFreq);
    return 2048 + tupleScale * tupleAmp * sineTable[phase >> 24];
}