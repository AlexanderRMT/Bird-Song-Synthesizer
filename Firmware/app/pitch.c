#include "pitch.h"
#include <math.h>
#include <stddef.h>

#define FS               ((float)frequencyUpdate)
#define MAX_BLOCK_LEN    512U
#define MAX_FRAMES       ((PITCH_MAX_SECONDS * frequencyUpdate) / MAX_BLOCK_LEN)
#define MAX_CROSSINGS    160U

#define GATE_RMS         25.0f
#define HYSTERESIS       0.3f
#define MIN_FREQ         300.0f
#define MAX_FREQ         10000.0f
#define MAX_BAD_PERIODS  0.25f
#define PERIOD_TOL       0.3f
#define MERGE_TOL        0.03f

static float    frameFreq[MAX_FRAMES];
static float    frameAmp[MAX_FRAMES];
static uint16_t frameCount;
static uint32_t blockLen = MAX_BLOCK_LEN;

void pitchReset(void)
{
    frameCount = 0;
}

bool pitchFull(void)
{
    return frameCount >= MAX_FRAMES;
}

static float estimateFreq(const uint16_t *s, uint32_t n, float mean, float rms)
{
    static float times[MAX_CROSSINGS];
    uint32_t count = 0;
    float h = HYSTERESIS * rms;
    bool armed = false;

    float prevRaw = (float)s[0] - mean;
    float prevY = prevRaw;
    for (uint32_t i = 1; i < n && count < MAX_CROSSINGS; i++) {
        float raw = (float)s[i] - mean;
        float y = 0.5f * (raw + prevRaw);
        prevRaw = raw;
        if (y < -h) {
            armed = true;
        } else if (armed && prevY < 0.0f && y >= 0.0f) {
            times[count++] = (float)(i - 1) + (-prevY) / (y - prevY);
            armed = false;
        }
        prevY = y;
    }
    if (count < 3) {
        return 0.0f;
    }

    float period = (times[count - 1] - times[0]) / (float)(count - 1);
    uint32_t bad = 0;
    for (uint32_t k = 1; k < count; k++) {
        float d = times[k] - times[k - 1];
        if (fabsf(d - period) > PERIOD_TOL * period) {
            bad++;
        }
    }
    if ((float)bad > MAX_BAD_PERIODS * (float)(count - 1)) {
        return 0.0f;
    }

    float f = FS / period;
    if (f < MIN_FREQ || f > MAX_FREQ) {
        return 0.0f;
    }
    return f;
}

void pitchProcessBlock(const uint16_t *samples, uint32_t n)
{
    if (pitchFull() || samples == NULL || n < 2) {
        return;
    }
    if (n > MAX_BLOCK_LEN) {
        n = MAX_BLOCK_LEN;
    }
    blockLen = n;

    float sum = 0.0f;
    for (uint32_t i = 0; i < n; i++) {
        sum += (float)samples[i];
    }
    float mean = sum / (float)n;

    float sumSq = 0.0f;
    for (uint32_t i = 0; i < n; i++) {
        float x = (float)samples[i] - mean;
        sumSq += x * x;
    }
    float rms = sqrtf(sumSq / (float)n);

    float f = 0.0f;
    if (rms >= GATE_RMS) {
        f = estimateFreq(samples, n, mean, rms);
    }
    frameFreq[frameCount] = f;
    frameAmp[frameCount] = (f > 0.0f) ? rms : 0.0f;
    frameCount++;
}

static void cleanFrames(void)
{
    for (uint16_t i = 1; i + 1 < frameCount; i++) {
        float a = frameFreq[i - 1], b = frameFreq[i], c = frameFreq[i + 1];
        if (b == 0.0f && a > 0.0f && c > 0.0f && fabsf(a - c) < 0.1f * a) {
            frameFreq[i] = 0.5f * (a + c);
            frameAmp[i]  = 0.5f * (frameAmp[i - 1] + frameAmp[i + 1]);
        } else if (b > 0.0f && a == 0.0f && c == 0.0f) {
            frameFreq[i] = 0.0f;
            frameAmp[i]  = 0.0f;
        }
    }
}

uint16_t pitchFinish(birdTuple *out, uint16_t maxTuples)
{
    if (out == NULL || maxTuples == 0) {
        return 0;
    }
    cleanFrames();

    uint16_t first = 0, last = frameCount;
    while (first < last && frameFreq[first] == 0.0f) first++;
    while (last > first && frameFreq[last - 1] == 0.0f) last--;
    if (first == last) {
        return 0;
    }

    float maxAmp = 0.0f;
    for (uint16_t i = first; i < last; i++) {
        if (frameAmp[i] > maxAmp) maxAmp = frameAmp[i];
    }

    uint16_t count = 0;
    birdTuple *cur = NULL;
    uint16_t curFrames = 0;
    for (uint16_t i = first; i < last; i++) {
        float f = frameFreq[i];
        float a = frameAmp[i] / maxAmp;
        bool voiced = f > 0.0f;

        bool join = cur != NULL &&
                    ((cur->freq > 0.0f) == voiced) &&
                    (!voiced || fabsf(f - cur->freq) <= MERGE_TOL * cur->freq);
        if (join) {
            curFrames++;
            cur->freq += (f - cur->freq) / (float)curFrames;
            cur->amp  += (a - cur->amp)  / (float)curFrames;
            cur->length += blockLen;
        } else {
            if (count == maxTuples) {
                break;
            }
            cur = &out[count++];
            cur->freq = f;
            cur->amp = a;
            cur->length = blockLen;
            curFrames = 1;
        }
    }
    return count;
}
