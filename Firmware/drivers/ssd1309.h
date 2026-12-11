#ifndef __SSD1309_H
#define __SSD1309_H

#include <stdint.h>

#define OLED_WIDTH  128
#define OLED_HEIGHT 64

void ssd1309Init(void);
void ssd1309Clear(void);
void ssd1309SetPixel(uint8_t x, uint8_t y, uint8_t on);
void ssd1309Flush(void);

#endif