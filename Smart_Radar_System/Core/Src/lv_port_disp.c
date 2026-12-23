
#include "lv_port_disp.h"

/* Partial display buffer: 20 rows */
static uint16_t draw_buffer[ST7735_WIDTH * 20];

/* Display flush callback */
static void display_flush_cb(lv_display_t *disp,
                             const lv_area_t *area,
                             uint8_t *px_map)
{
    uint32_t width;
    uint32_t height;
    uint32_t pixel_count;

    width  = area->x2 - area->x1 + 1;
    height = area->y2 - area->y1 + 1;

    pixel_count = width * height;

    /* Select display drawing area */
    ST7735_SetAddressWindow(area->x1,
                            area->y1,
                            area->x2,
                            area->y2);

    /* Convert RGB565 to high-byte-first order */
    lv_draw_sw_rgb565_swap(px_map, pixel_count);

    /* Send pixel data through SPI */
    ST7735_WriteData(px_map, pixel_count * 2);

    /* Notify LVGL that transmission is complete */
    lv_display_flush_ready(disp);
}

/* Register display with LVGL */
void lv_port_disp_init(void)
{
    ST7735_Init();

    lv_display_t *disp;

    disp = lv_display_create(ST7735_WIDTH,
                             ST7735_HEIGHT);

    lv_display_set_color_format(disp,
                                LV_COLOR_FORMAT_RGB565);

    lv_display_set_buffers(disp,
                           draw_buffer,
                           NULL,
                           sizeof(draw_buffer),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);

    lv_display_set_flush_cb(disp, display_flush_cb);
}
