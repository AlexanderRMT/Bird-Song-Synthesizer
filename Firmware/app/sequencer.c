#include "sequencer.h"
#include "buttons.h"
#include "audio_out.h"
#include "params.h"
#include "synth.h"
#include "stm32l4xx_hal.h"

typedef enum {
    IDLE,
    MODE_SINGLE,
    MODE_SONG,
} sequencerState;

static const soundProduced buttonMapping[6] = {
    [ONE] = SWOOP1, [TWO] = CHIRP1, [THREE] = CHIRP2,
    [FOUR] = SWOOP2, [FIVE] = SWOOP3, [SIX] = SILENCE,
};

static uint16_t songIndex;

static const soundProduced cardinalSong[] = {
    SWOOP1, CHIRP1, SILENCE,
    SWOOP1, CHIRP1, SILENCE,
    SWOOP1, CHIRP1, SILENCE,
    SWOOP1, CHIRP1, SILENCE,
    SWOOP1, CHIRP1, SILENCE,
    SWOOP1, CHIRP1, SILENCE,
};
#define SONG_LENGTH (sizeof(cardinalSong) / sizeof(cardinalSong[0]))

static sequencerState currState = IDLE;

bool sequencerIsPlayingSong(void) {
    return currState == MODE_SONG;
}

void sequencerStep() {

    if (currState == MODE_SONG) {
        if (synthBusy()) {
            return;
        }
        songIndex += 1;
        if (songIndex == SONG_LENGTH){
            stopAudio();
            currState = IDLE;
            return;
        }
        synthStart(cardinalSong[songIndex]);
        return;
    }
    if (currState == MODE_SINGLE) {
        if (synthBusy()) {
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
    if (button == FOUR) {
        songIndex = 0;
        currState = MODE_SONG;
        synthStart(cardinalSong[songIndex]);
        startAudio(synthNextSample);
        return;
    }
    if (button == FIVE) {
        loadPreset((currPreset + 1) % numPresets);
        return;
    }
    if (button == SIX) {
        currPage = (currPage + 1) % NUM_PAGES;
        return;
    }
    synthStart(buttonMapping[button]);
    startAudio(synthNextSample);
    currState = MODE_SINGLE;
}
