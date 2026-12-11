#include "adc_in.h"
#include "stm32l4xx_hal_adc.h"
#include <stdint.h>
#include <stm32l4xx.h>
#include <stdbool.h>
#include <stddef.h>
#define bufferLen 1024
static volatile bool FIRST_HALF = false;
static volatile bool SECOND_HALF = false;
static uint16_t DMABuffer[bufferLen];
extern ADC_HandleTypeDef hadc1;


void adcInit() {
    ADC1->CR = (1UL << 31);
    ADC1->CR |= 1;
}

void startPots() {
    ADC1->CR |= 8;
}

bool potsReady() {
    return (ADC1->ISR & (1UL << 6)) == (1UL << 6);
}

void readPots(uint16_t *potOne, uint16_t *potTwo) {
    *potOne = ADC1->JDR1;
    *potTwo = ADC1->JDR2;
    ADC1->ISR = (1UL << 6);
}

void startListen() {
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)DMABuffer, bufferLen);
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc) {
    FIRST_HALF = true;
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
    SECOND_HALF = true;
}

uint16_t *getHalf() {
    uint16_t *half = NULL;
    if (FIRST_HALF) {
        FIRST_HALF = false;
        half = DMABuffer;
    } 
    if (SECOND_HALF) {
        SECOND_HALF = false;
        half = DMABuffer + (bufferLen / 2);
    }
    return half;
}

