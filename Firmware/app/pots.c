#include "pots.h"
#include "params.h"
#include "adc_in.h"
#include "stm32l4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

enum { POT_COUNT = PARAMS_PER_PAGE };

static const uint32_t POT_INTERVAL_MS = 10U;

/* Smoothing: exponential moving average, alpha = 1 / 2^POT_SMOOTH_SHIFT.
 * State is kept with POT_FRAC_BITS of extra precision so the average can
 * settle exactly on 0 and 4095. */
#define POT_SMOOTH_SHIFT 3U
#define POT_FRAC_BITS    4U
#define POT_MAX_READING  4095U

/* Hysteresis: the filtered value must move more than this many ADC counts
 * (out of 4095) before the parameter is updated. */
#define POT_DEADBAND     6U

static bool potsWaiting;
static uint32_t lastPotStart;

static bool potsPrimed;
static uint32_t potFiltered[POT_COUNT];   /* Q(POT_FRAC_BITS) */
static uint16_t potApplied[POT_COUNT];
static uint8_t lastPage = 0xFFU;

static void setPotParam(uint8_t page, uint8_t potIndex, uint16_t reading)
{
    paramId id = (paramId)(page * PARAMS_PER_PAGE + potIndex);
    const paramInfo *info = &paramTable[id];
    float fraction = (float)reading / (float)POT_MAX_READING;
    float value = info->min + fraction * (info->max - info->min);

    paramSet(id, value);
}

static uint16_t filterPot(uint8_t potIndex, uint16_t raw)
{
    uint32_t target = (uint32_t)raw << POT_FRAC_BITS;

    if (!potsPrimed) {
        potFiltered[potIndex] = target;
    } else {
        int32_t diff = (int32_t)target - (int32_t)potFiltered[potIndex];
        potFiltered[potIndex] = (uint32_t)((int32_t)potFiltered[potIndex] + (diff >> POT_SMOOTH_SHIFT));
    }

    uint32_t rounded = (potFiltered[potIndex] + (1U << (POT_FRAC_BITS - 1U))) >> POT_FRAC_BITS;
    if (rounded > POT_MAX_READING) {
        rounded = POT_MAX_READING;
    }
    return (uint16_t)rounded;
}

static bool potChanged(uint16_t filtered, uint16_t applied)
{
    uint16_t delta = (filtered > applied) ? (filtered - applied) : (applied - filtered);
    if (delta > POT_DEADBAND) {
        return true;
    }
    /* Let the ends of travel through so min/max are always reachable. */
    if (delta != 0U && (filtered == 0U || filtered == POT_MAX_READING)) {
        return true;
    }
    return false;
}

void potsStep(void){
    uint16_t readings[POT_COUNT];
    if (potsWaiting) {
        if (!potsReady()) {
            return;
        }
        readPots(&readings[0], &readings[1]);
        potsWaiting = false;
    } else {
        uint32_t now = HAL_GetTick();
        if (now - lastPotStart < POT_INTERVAL_MS) {
            return;
        }
        startPots();
        potsWaiting = true;
        lastPotStart = now;
        return;
    }

    uint8_t page = currPage;
    bool pageChanged = (page != lastPage);
    lastPage = page;

    for (uint8_t potIndex = 0; potIndex < POT_COUNT; potIndex++) {
        uint16_t filtered = filterPot(potIndex, readings[potIndex]);
        if (pageChanged || !potsPrimed || potChanged(filtered, potApplied[potIndex])) {
            potApplied[potIndex] = filtered;
            setPotParam(page, potIndex, filtered);
        }
    }
    potsPrimed = true;
}
