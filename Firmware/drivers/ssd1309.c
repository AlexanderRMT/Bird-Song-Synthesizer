#include "ssd1309.h"
#include "stm32l4xx_hal.h"

extern SPI_HandleTypeDef hspi1;

static uint8_t framebuffer[OLED_WIDTH * OLED_HEIGHT / 8];   // 1 bit per pixel: 8 pages x 128 columns


static const uint8_t initCommands[] = {
    0xAE,         // display off while configuring
    0xD5, 0x80,   // display clock divide / oscillator frequency
    0xA8, 0x3F,   // multiplex ratio: 64 rows (0x3F = 63)
    0xD3, 0x00,   // vertical display offset: none
    0x40,         // display start line = 0
    0x20, 0x00,   // memory addressing mode: horizontal (auto-advance across pages)
    0xA1,         // segment remap: flip columns (column 127 is SEG0)
    0xC8,         // COM scan direction: flip rows
    0xDA, 0x12,   // COM pin layout for a 64-row panel
    0x81, 0x7F,   // contrast (0x00–0xFF)
    0xD9, 0x22,   // pre-charge period
    0xDB, 0x34,   // VCOMH deselect level
    0xA4,         // display follows RAM (0xA5 would force all pixels on)
    0xA6,         // normal, not inverted (0xA7 = inverted)
    0x2E,         // scrolling off
    0xAF,         // display on
};

void ssd1309Init(void) {
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, GPIO_PIN_SET);
    HAL_Delay(50);

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_12, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, initCommands, sizeof(initCommands), 100);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
}

void ssd1309Clear(void) {
    for (int i = 0; i < sizeof(framebuffer); i++){
        framebuffer[i] = 0;
    }
}

void ssd1309SetPixel(uint8_t x, uint8_t y, uint8_t on){
    if (x >= OLED_WIDTH || y >= OLED_HEIGHT) {
        return;
    }
    uint8_t bit = y % 8;
    uint16_t byte = x + (y/8)*128;
    if (on){
        framebuffer[byte] |= (1 << bit);
    }
    else {
        framebuffer[byte] &= ~(1 << bit);
    }
}

void ssd1309Flush(void){
    // reset the RAM write window to the full screen so every flush starts at (0,0)
    static const uint8_t windowCommands[] = {
        0x21, 0x00, OLED_WIDTH - 1,         // column address 0..127
        0x22, 0x00, (OLED_HEIGHT / 8) - 1,  // page address 0..7
    };
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_12, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, (uint8_t *)windowCommands, sizeof(windowCommands), 100);
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_12, GPIO_PIN_SET);
    HAL_SPI_Transmit(&hspi1, framebuffer, sizeof(framebuffer), 100);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET);
}