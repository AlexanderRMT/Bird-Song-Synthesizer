#include "sequencer.h"
#include "buttons.h"
#include "audio_out.h"
#include "params.h"
#include "stm32l4xx_hal.h"

typedef enum {
    IDLE,
    PLAYING,
} sequencerState;

static const soundProduced buttonMapping[6] = {
    [ONE] = CHIRP1, [TWO] = CHIRP2, [THREE] = SWOOP1,
    [FOUR] = SWOOP2, [FIVE] = SWOOP3, [SIX] = SILENCE,
};

static sequencerState currState = IDLE;
static uint32_t copyTick = 0;

static uint16_t stubSample(void) {
    static uint16_t n = 0;
    n = (n + 1) % 44;            // 44016 / 44 ≈ 1 kHz
    return (n < 22) ? 2600 : 1500;
}


void sequencerStep() {
    if (currState == PLAYING) {
        if (HAL_GetTick() - copyTick < MAX_BUTTON_TIME) {
            return;
        } else {
            stopAudio();
            currState = IDLE;
        }
    }
    buttonReturned button = getButton();
    if (button == NONE) {
        return;
    }
    startAudio(stubSample);
    currState = PLAYING;
    copyTick = HAL_GetTick();
    // placeholder goes here for when DDS function is done to request from soundProduced
}
