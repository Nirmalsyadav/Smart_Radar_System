
#ifndef ST7735_H
#define ST7735_H

#include "main.h"
#include <stdint.h>

/* Display resolution */
#define ST7735_WIDTH     128
#define ST7735_HEIGHT    160

/* GPIO configuration */
#define ST7735_CS_PORT   GPIOB
#define ST7735_CS_PIN    GPIO_PIN_6

#define ST7735_DC_PORT   GPIOB
#define ST7735_DC_PIN    GPIO_PIN_7

#define ST7735_RST_PORT  GPIOB
#define ST7735_RST_PIN   GPIO_PIN_8

/* RGB565 color definitions */
#define ST7735_BLACK     0x0000
#define ST7735_WHITE     0xFFFF
#define ST7735_RED       0xF800
#define ST7735_GREEN     0x07E0
#define ST7735_BLUE      0x001F

/* Function declarations */
void ST7735_Init(void);
void ST7735_Reset(void);

void ST7735_WriteCommand(uint8_t command);
void ST7735_WriteData(const uint8_t *data, uint16_t size);

void ST7735_SetAddressWindow(uint16_t x0, uint16_t y0,
                            uint16_t x1, uint16_t y1);

void ST7735_FillScreen(uint16_t color);

#endif
