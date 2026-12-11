#include "sequencer.h"
#include "buttons.h"
#include "audio_out.h"
#include "params.h"
#include "synth.h"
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
    synthStart(SILENCE);
    startAudio(synthNextSample);
    currState = PLAYING;
    copyTick = HAL_GetTick();
    // placeholder goes here for when DDS function is done to request from soundProduced
}
