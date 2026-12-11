#ifndef __SEQUENCER_H
#define __SEQUENCER_H
#define MAX_BUTTON_TIME 130

#include <stdbool.h>

void sequencerStep();
bool sequencerIsPlayingSong(void);

#endif /* __SEQUENCER_H */
