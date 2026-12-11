#include "sequencer.h"
#include "buttons.h"
#include "audio_out.h"
#include "adc_in.h"
#include "params.h"
#include "pitch.h"
#include "synth.h"
#include "stm32l4xx_hal.h"

typedef enum {
    IDLE,
    MODE_SINGLE,
    MODE_SONG,
    MODE_RECORD,
    MODE_PARROT,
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

#define RELEASE_MS 30U
#define MAX_TUPLES 128U

static birdTuple parrotTuples[MAX_TUPLES];
static uint32_t lastHeldTick;

static sequencerState currState = IDLE;

bool sequencerIsPlayingSong(void) {
    return currState == MODE_SONG;
}

bool sequencerIsRecording(void) {
    return currState == MODE_RECORD;
}

bool sequencerIsParroting(void) {
    return currState == MODE_PARROT;
}

static uint16_t silentSample(void) {
    return 2048;
}

static void startRecording(void) {
    stopAudio();
    pitchReset();
    startListen();
    startAudio(silentSample);
    lastHeldTick = HAL_GetTick();
    currState = MODE_RECORD;
}

static void recordStep(void) {
    uint16_t *block;
    while ((block = getHalf()) != NULL) {
        pitchProcessBlock(block, MIC_BLOCK_LEN);
    }

    uint32_t now = HAL_GetTick();
    if (buttonHeld(THREE)) {
        lastHeldTick = now;
    }
    if (now - lastHeldTick < RELEASE_MS && !pitchFull()) {
        return;
    }

    stopListen();
    stopAudio();
    uint16_t count = pitchFinish(parrotTuples, MAX_TUPLES);
    if (count == 0) {
        currState = IDLE;
        return;
    }
    synthStartTuples(parrotTuples, count);
    startAudio(synthTupleSample);
    currState = MODE_PARROT;
}

void sequencerStep() {

    if (currState == MODE_RECORD) {
        recordStep();
        return;
    }
    if (currState == MODE_PARROT) {
        buttonReturned button = getButton();
        if (button == NONE) {
            return;
        }
        stopAudio();
        currState = IDLE;
        if (button == THREE) {
            startRecording();
        }
        return;
    }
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
    if (button == THREE) {
        startRecording();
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
