#include "pots.h"
#include "params.h"
#include "adc_in.h"
#include "stm32l4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

enum { POT_COUNT = PARAMS_PER_PAGE };

static const uint32_t POT_INTERVAL_MS = 10U;
static bool potsWaiting;
static uint32_t lastPotStart;

static void setPotParam(uint8_t page, uint8_t potIndex, uint16_t reading)
{
    paramId id = (paramId)(page * PARAMS_PER_PAGE + potIndex);
    const paramInfo *info = &paramTable[id];
    float fraction = (float)reading / 4095.0f;
    float value = info->min + fraction * (info->max - info->min);

    paramSet(id, value);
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
    for (uint8_t potIndex = 0; potIndex < POT_COUNT; potIndex++) {
        setPotParam(page, potIndex, readings[potIndex]);
    }
}
