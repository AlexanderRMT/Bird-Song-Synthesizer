#ifndef __ADC_IN_H
#define __ADC_IN_H
#include <stdint.h>
#include "main.h"
#include <stdbool.h>

#define MIC_BUFFER_LEN 1024
#define MIC_BLOCK_LEN  (MIC_BUFFER_LEN / 2)

void adcInit();
void startPots();
bool potsReady();
void readPots(uint16_t *potOne, uint16_t *potTwo);

void startListen();
void stopListen();
uint16_t *getHalf();

#endif /* __ADC_IN_H */
