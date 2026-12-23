
#include "st7735.h"

/* SPI handle defined in main.c */
extern SPI_HandleTypeDef hspi1;

/* Hardware reset */
void ST7735_Reset(void)
{
    HAL_GPIO_WritePin(ST7735_RST_PORT,
                      ST7735_RST_PIN, GPIO_PIN_RESET);

    HAL_Delay(20);

    HAL_GPIO_WritePin(ST7735_RST_PORT,
                      ST7735_RST_PIN, GPIO_PIN_SET);

    HAL_Delay(120);
}

/* Send command */
void ST7735_WriteCommand(uint8_t command)
{
    HAL_GPIO_WritePin(ST7735_CS_PORT,
                      ST7735_CS_PIN, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(ST7735_DC_PORT,
                      ST7735_DC_PIN, GPIO_PIN_RESET);

    HAL_SPI_Transmit(&hspi1, &command, 1, HAL_MAX_DELAY);

    HAL_GPIO_WritePin(ST7735_CS_PORT,
                      ST7735_CS_PIN, GPIO_PIN_SET);
}

/* Send data */
void ST7735_WriteData(const uint8_t *data, uint16_t size)
{
    HAL_GPIO_WritePin(ST7735_CS_PORT,
                      ST7735_CS_PIN, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(ST7735_DC_PORT,
                      ST7735_DC_PIN, GPIO_PIN_SET);

    HAL_SPI_Transmit(&hspi1, data, size, HAL_MAX_DELAY);

    HAL_GPIO_WritePin(ST7735_CS_PORT,
                      ST7735_CS_PIN, GPIO_PIN_SET);
}

void ST7735_Init(void)
{
    uint8_t data;

    /* Set CS to idle state */
    HAL_GPIO_WritePin(ST7735_CS_PORT,
                      ST7735_CS_PIN, GPIO_PIN_SET);

    /* Hardware reset */
    ST7735_Reset();

    /* Software reset */
    ST7735_WriteCommand(0x01);
    HAL_Delay(150);

    /* Sleep out */
    ST7735_WriteCommand(0x11);
    HAL_Delay(120);

    /* Set color format to RGB565 */
    ST7735_WriteCommand(0x3A);
    data = 0x05;
    ST7735_WriteData(&data, 1);

    /* Memory access control */
    ST7735_WriteCommand(0x36);
    data = 0x00;
    ST7735_WriteData(&data, 1);

    /* Normal display mode */
    ST7735_WriteCommand(0x13);
    HAL_Delay(10);

    /* Display ON */
    ST7735_WriteCommand(0x29);
    HAL_Delay(100);
}



void ST7735_SetAddressWindow(uint16_t x0, uint16_t y0,
                            uint16_t x1, uint16_t y1)
{
    uint8_t data[4];

    /* Column address set */
    ST7735_WriteCommand(0x2A);

    data[0] = (uint8_t)(x0 >> 8);
    data[1] = (uint8_t)(x0 & 0xFF);
    data[2] = (uint8_t)(x1 >> 8);
    data[3] = (uint8_t)(x1 & 0xFF);

    ST7735_WriteData(data, 4);

    /* Row address set */
    ST7735_WriteCommand(0x2B);

    data[0] = (uint8_t)(y0 >> 8);
    data[1] = (uint8_t)(y0 & 0xFF);
    data[2] = (uint8_t)(y1 >> 8);
    data[3] = (uint8_t)(y1 & 0xFF);

    ST7735_WriteData(data, 4);

    /* Memory write */
    ST7735_WriteCommand(0x2C);
}



void ST7735_FillScreen(uint16_t color)
{
    uint8_t buffer[ST7735_WIDTH * 2];

    /* Prepare one row of pixels */
    for (uint16_t x = 0; x < ST7735_WIDTH; x++)
    {
        buffer[x * 2]     = (uint8_t)(color >> 8);
        buffer[x * 2 + 1] = (uint8_t)(color & 0xFF);
    }

    /* Select the entire display */
    ST7735_SetAddressWindow(0, 0,
                            ST7735_WIDTH - 1,
                            ST7735_HEIGHT - 1);

    /* Transmit all rows */
    for (uint16_t y = 0; y < ST7735_HEIGHT; y++)
    {
        ST7735_WriteData(buffer, sizeof(buffer));
    }
}
