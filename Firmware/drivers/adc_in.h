#ifndef __ADC_IN_H
#define __ADC_IN_H
#include <stdint.h>
#include "main.h"
#include <stdbool.h>

void adcInit();
void startPots();
bool potsReady();
void readPots(uint16_t *potOne, uint16_t *potTwo);
void startListen();
uint16_t *getHalf();

#endif /* __ADC_IN_H */