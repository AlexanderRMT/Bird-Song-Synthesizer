#ifndef __UART_H
#define __UART_H

#include <stdint.h>
#include <stdio.h>

void uartInit();
uint16_t getAByte();
size_t sendText(char *buffer, size_t len);


#endif /* __UART_H */