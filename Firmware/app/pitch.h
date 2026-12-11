#ifndef __PITCH_H
#define __PITCH_H

#include <stdint.h>
#include <stdbool.h>
#include "params.h"

#define PITCH_MAX_SECONDS 4

void     pitchReset(void);
void     pitchProcessBlock(const uint16_t *samples, uint32_t n);
bool     pitchFull(void);
uint16_t pitchFinish(birdTuple *out, uint16_t maxTuples);

#endif
