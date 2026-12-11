#ifndef __SYNTH_H
#define __SYNTH_H

#include <stdint.h>
#include "params.h"

void     synthInit(void);
void     synthStart(soundProduced s);
uint16_t synthNextSample(void);
uint8_t  synthBusy(void);

#endif /* __SYNTH_H */