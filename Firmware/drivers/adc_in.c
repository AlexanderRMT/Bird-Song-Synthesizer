#include "adc_in.h"
#include "stm32l4xx_hal_adc.h"
#include <stdint.h>
#include <stm32l4xx.h>
#include <stdbool.h>
#include <stddef.h>

static volatile bool FIRST_HALF = false;
static volatile bool SECOND_HALF = false;
static uint16_t DMABuffer[MIC_BUFFER_LEN];
extern ADC_HandleTypeDef hadc1;
extern DMA_HandleTypeDef hdma_adc1;


void adcInit() {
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
    FIRST_HALF = false;
    SECOND_HALF = false;

    LL_ADC_REG_SetTriggerSource(ADC1, LL_ADC_REG_TRIG_EXT_TIM6_TRGO);

    hdma_adc1.Instance->CCR |= DMA_CCR_MINC;

    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)DMABuffer, MIC_BUFFER_LEN);
}

void stopListen() {
    if (LL_ADC_REG_IsConversionOngoing(ADC1)) {
        LL_ADC_REG_StopConversion(ADC1);
        while (LL_ADC_REG_IsStopConversionOngoing(ADC1)) {
        }
    }
    LL_ADC_REG_SetDMATransfer(ADC1, LL_ADC_REG_DMA_TRANSFER_NONE);
    HAL_DMA_Abort(&hdma_adc1);
    LL_ADC_REG_SetDMATransfer(ADC1, LL_ADC_REG_DMA_TRANSFER_UNLIMITED);
    hadc1.State = HAL_ADC_STATE_READY;

    FIRST_HALF = false;
    SECOND_HALF = false;
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc) {
    FIRST_HALF = true;
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
    SECOND_HALF = true;
}

uint16_t *getHalf() {
    if (FIRST_HALF) {
        FIRST_HALF = false;
        return DMABuffer;
    }
    if (SECOND_HALF) {
        SECOND_HALF = false;
        return DMABuffer + MIC_BLOCK_LEN;
    }
    return NULL;
}
