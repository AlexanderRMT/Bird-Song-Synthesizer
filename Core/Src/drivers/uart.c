#include "uart.h"
#include "stm32l4r5xx.h"
#include "stm32l4xx_hal_cortex.h"
#include <stdint.h>
#define QUEUE_SIZE 254

static volatile uint8_t receive[QUEUE_SIZE];
static volatile uint8_t transmit[QUEUE_SIZE];
static volatile uint8_t receiveHead = 0;
static volatile uint8_t receiveTail = 0;
static volatile uint8_t transmitHead = 0;
static volatile uint8_t transmitTail = 0;

void LPUART1_IRQHandler() {
    uint32_t savedCopy = LPUART1->ISR;
    if ((savedCopy & USART_ISR_ORE) != 0) {
        LPUART1->ICR = USART_ICR_ORECF;
    }
    if ((savedCopy & USART_ISR_RXNE_RXFNE) != 0) {
        uint8_t byte = (uint8_t)(LPUART1->RDR);
        uint8_t next = (receiveHead + 1) % QUEUE_SIZE;
        if (next != receiveTail) {
            receive[receiveHead] = byte;
            receiveHead = next;
        }
    }
    if (((savedCopy & USART_ISR_TXE_TXFNF) != 0) &&
        ((LPUART1->CR1 & USART_CR1_TXEIE_TXFNFIE) != 0)) {
        if (transmitHead != transmitTail) {
            LPUART1->TDR = transmit[transmitTail];
            transmitTail = (transmitTail + 1) % QUEUE_SIZE;
        } else {
            LPUART1->CR1 &= ~USART_CR1_TXEIE_TXFNFIE;
        }
    }
}

void uartInit() {
    NVIC_EnableIRQ(LPUART1_IRQn);
    LPUART1->CR1 |= USART_CR1_RXNEIE_RXFNEIE;
}

uint16_t getAByte() {
    if (receiveHead == receiveTail) {
        return 256;
    }
    uint8_t returnByte = receive[receiveTail];
    receiveTail = (receiveTail + 1) % QUEUE_SIZE;
    return returnByte;
}

size_t sendText(char *buffer, size_t len) {
    size_t returnNumBytesSent = 0;
    for (size_t i = 0; i < len; i++) {
        uint8_t next = (transmitHead + 1) % QUEUE_SIZE;
        if (next != transmitTail) {
            returnNumBytesSent++;
            transmit[transmitHead] = buffer[i];
            transmitHead = next;
        }
    }
    LPUART1->CR1 |= USART_CR1_TXEIE_TXFNFIE;
    return returnNumBytesSent;
}