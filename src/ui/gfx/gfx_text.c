#include "gfx_text.h"
#include "components/lcd/st7735P3.h"
#include "components/lcd/lcd_panel_config.h"
#include <stddef.h>

/* Main-loop-only renderer: share one scanline to protect the 1 KB MCU stack. */
static uint8_t s_row[LCD_PANEL_WIDTH * 2U];

fsp_err_t gfx_text_draw_region(const ui_font_t * font, const char * text,
                               int16_t text_x, int16_t baseline_y,
                               int16_t x, int16_t y, uint16_t width, uint16_t height,
                               uint16_t foreground, uint16_t background)
{
    if ((font == NULL) || (text == NULL)) { return FSP_ERR_INVALID_POINTER; }
    int32_t left = x, top = y;
    int32_t right = left + width, bottom = top + height;
    if (left < 0) { left = 0; }
    if (top < 0) { top = 0; }
    if (right > (int32_t) LCD_PANEL_WIDTH) { right = LCD_PANEL_WIDTH; }
    if (bottom > (int32_t) LCD_PANEL_HEIGHT) { bottom = LCD_PANEL_HEIGHT; }
    if ((left >= right) || (top >= bottom)) { return FSP_SUCCESS; }

    uint16_t clipped_width = (uint16_t) (right - left);
    fsp_err_t err = st7735_set_window((uint16_t) left, (uint16_t) top, clipped_width,
                                     (uint16_t) (bottom - top));
    if (err != FSP_SUCCESS) { return err; }
    err = st7735_write_command(ST7735_CMD_RAMWR);
    if (err != FSP_SUCCESS) { return err; }

    /* One RGB565 scanline only (256 bytes on the current panel). */
    for (int32_t line = top; line < bottom; ++line)
    {
        ui_text_render_row(font, text, text_x, baseline_y, (int16_t) left, (int16_t) line,
                           clipped_width, foreground, background, s_row);
        err = st7735_write_data(s_row, (uint32_t) clipped_width * 2U);
        if (err != FSP_SUCCESS) { return err; }
    }
    return FSP_SUCCESS;
}
