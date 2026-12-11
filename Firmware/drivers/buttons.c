#include "buttons.h"
#include "stm32l4xx_hal.h"
#include <stdint.h>
#define QUEUE_SIZE 7

typedef enum {
    IDLE,
    WAITING,
    PRESSED
} ButtonState;

typedef struct {
    ButtonState state;
    uint32_t timeSince;
    uint32_t line;
    GPIO_TypeDef *port;
} Button;

volatile Button allButtons[6] = {
    {IDLE, 0, 8,  GPIOC},   // ONE   = button 1 (PC8)
    {IDLE, 0, 9,  GPIOC},   // TWO   = button 2 (PC9)
    {IDLE, 0, 10, GPIOC},   // THREE = button 3 (PC10)
    {IDLE, 0, 11, GPIOC},   // FOUR  = button 4 (PC11)
    {IDLE, 0, 12, GPIOC},   // FIVE  = button 5 (PC12)
    {IDLE, 0, 2,  GPIOD}    // SIX   = button 6 (PD2)
};

static volatile buttonReturned buffer[QUEUE_SIZE];
static volatile uint8_t head = 0;
static volatile uint8_t tail = 0;


void buttonRequestHelper(volatile Button *button) {
    if ((EXTI->PR1 & (1UL << (*button).line)) != 0) {
        uint32_t extiLineMask = 1UL << ((*button).line);
        EXTI->PR1 = extiLineMask;
        EXTI->IMR1 &= ~(extiLineMask);
        (*button).state = WAITING;
    }
}

void setToIdleHelper(volatile Button *button) {
    (*button).state = IDLE;
    uint32_t extiLineMask = 1UL << ((*button).line);
    EXTI->PR1 = extiLineMask;
    EXTI->IMR1 |= extiLineMask;
}

void addToBuffer(uint8_t position, buttonReturned i) {
    uint8_t nextHead = (position + 1) % QUEUE_SIZE;
    if (nextHead == tail) {
        return;
    }
    buffer[position] = i;
    head = nextHead;
}

void EXTI2_IRQHandler() {               // PD2
    buttonRequestHelper(&allButtons[5]);
}

void EXTI9_5_IRQHandler() {             // PC8, PC9
    buttonRequestHelper(&allButtons[0]);
    buttonRequestHelper(&allButtons[1]);
}

void EXTI15_10_IRQHandler() {           // PC10, PC11, PC12
    buttonRequestHelper(&allButtons[2]);
    buttonRequestHelper(&allButtons[3]);
    buttonRequestHelper(&allButtons[4]);
}

void HAL_SYSTICK_Callback() {
    for (size_t i = 0; i < 6; i++) {
        if (allButtons[i].state == WAITING) {
            allButtons[i].timeSince++;
            if (allButtons[i].timeSince >= 5) {
                if ((allButtons[i].port->IDR & (1UL << allButtons[i].line)) == 0) {
                    allButtons[i].state = PRESSED;
                    addToBuffer(head, i); 
                } else {
                    setToIdleHelper(&allButtons[i]);
                }
                allButtons[i].timeSince = 0;
            }
        } else if (allButtons[i].state == PRESSED) {
            if ((allButtons[i].port->IDR & (1UL << allButtons[i].line)) != 0) {
                setToIdleHelper(&allButtons[i]); 
            }
        }
    }
}

void activateButtons() {
    NVIC_EnableIRQ(EXTI2_IRQn);
    NVIC_EnableIRQ(EXTI9_5_IRQn);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

bool buttonHeld(buttonReturned b) {
    if (b >= NONE) {
        return false;
    }
    return allButtons[b].state == PRESSED;
}

buttonReturned getButton() {
    if (head == tail) {
        return NONE;
    }
    buttonReturned returnValue = buffer[tail];
    tail = (tail + 1) % QUEUE_SIZE;
    return returnValue; 
}