#include <stm32l4xx.h>
#include "audio_out.h"

volatile callbackFunction DDS_ENGINE_FUNCTION;

void TIM6_DAC_IRQHandler() {
    uint16_t input = DDS_ENGINE_FUNCTION();
    DAC->DHR12R1 = (input & 0xFFF);
    TIM6->SR &= ~(0x1UL);
}
void setupAudio() {
    TIM6->DIER |= 0x1UL;
    NVIC_EnableIRQ(TIM6_DAC_IRQn);
    NVIC_SetPriority(TIM6_DAC_IRQn, 0);
}

void startAudio(callbackFunction function) {
    DDS_ENGINE_FUNCTION = function;
    DAC->CR |= 0x1UL;
    TIM6->CR1 |= 0x1UL;
}

void stopAudio() {
    TIM6->CR1 &= ~(0x1UL);
}
