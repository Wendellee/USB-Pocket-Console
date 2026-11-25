/*
 * st7735P3.c
 *
 *  Created on: 2026年11月18日
 *      Author: Wendell
 */

#include "st7735P3.h"
#include "board/lcd/lcd_port.h"
#include "lcd_panel_config.h"
#include <stddef.h>

/* Small stack buffer; no framebuffer or dynamic allocation is required. */
#define ST7735_FILL_CHUNK_PIXELS (64U)

fsp_err_t st7735_write_command(uint8_t command)
{
    return st7735_write_register(command, NULL, 0U);
}

fsp_err_t st7735_write_data(const uint8_t * data, uint32_t length)
{
    if (length == 0U)
    {
        return FSP_SUCCESS;
    }
    if (data == NULL)
    {
        return FSP_ERR_INVALID_POINTER;
    }

    lcd_port_dc(true);  /* Parameter bytes and pixel bytes both use DC=1. */
    lcd_port_cs(false);
    fsp_err_t err = lcd_port_spi_write(data, length);
    lcd_port_cs(true);
    return err;
}

fsp_err_t st7735_write_register(uint8_t command, const uint8_t * data, uint32_t length)
{
    if ((length != 0U) && (data == NULL))
    {
        return FSP_ERR_INVALID_POINTER;
    }

    lcd_port_dc(false);
    lcd_port_cs(false);
    fsp_err_t err = lcd_port_spi_write(&command, 1U);
    if ((err == FSP_SUCCESS) && (length != 0U))
    {
        /* The blocking port guarantees the command has finished shifting. */
        lcd_port_dc(true);
        err = lcd_port_spi_write(data, length);
    }
    lcd_port_cs(true);  /* Release the bus on both success and failure. */
    return err;
}

fsp_err_t st7735_set_window(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    /* Use 32-bit arithmetic so caller-supplied uint16_t values cannot wrap. */
    if ((width == 0U) || (height == 0U) ||
        (((uint32_t) x + width) > LCD_PANEL_WIDTH) ||
        (((uint32_t) y + height) > LCD_PANEL_HEIGHT))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    uint32_t x_start = (uint32_t) x + LCD_PANEL_X_OFFSET;
    uint32_t y_start = (uint32_t) y + LCD_PANEL_Y_OFFSET;
    uint32_t x_end = x_start + width - 1U;
    uint32_t y_end = y_start + height - 1U;
    if ((x_end > UINT16_MAX) || (y_end > UINT16_MAX))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* CASET/RASET each take start high, start low, end high, end low. */
    uint8_t columns[4] =
    {
        (uint8_t) (x_start >> 8), (uint8_t) x_start,
        (uint8_t) (x_end >> 8),   (uint8_t) x_end
    };
    uint8_t rows[4] =
    {
        (uint8_t) (y_start >> 8), (uint8_t) y_start,
        (uint8_t) (y_end >> 8),   (uint8_t) y_end
    };

    fsp_err_t err = st7735_write_register(ST7735_CMD_CASET, columns, sizeof(columns));
    if (err == FSP_SUCCESS)
    {
        err = st7735_write_register(ST7735_CMD_RASET, rows, sizeof(rows));
    }
    return err;
}

fsp_err_t st7735_draw_pixel(uint16_t x, uint16_t y, uint16_t color)
{
    return st7735_fill_rect(x, y, 1U, 1U, color);
}

fsp_err_t st7735_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
    fsp_err_t err = st7735_set_window(x, y, width, height);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    uint8_t pixels[ST7735_FILL_CHUNK_PIXELS * 2U];
    for (uint32_t i = 0U; i < ST7735_FILL_CHUNK_PIXELS; ++i)
    {
        pixels[2U * i] = (uint8_t) (color >> 8);
        pixels[2U * i + 1U] = (uint8_t) color;
    }

    /* RAMWR once; keep CS low while streaming all RGB565 pixel pairs. */
    uint8_t command = ST7735_CMD_RAMWR;
    lcd_port_dc(false);
    lcd_port_cs(false);
    err = lcd_port_spi_write(&command, 1U);
    if (err == FSP_SUCCESS)
    {
        lcd_port_dc(true);
        uint32_t remaining = (uint32_t) width * height;
        while ((remaining != 0U) && (err == FSP_SUCCESS))
        {
            uint32_t count = remaining;
            if (count > ST7735_FILL_CHUNK_PIXELS)
            {
                count = ST7735_FILL_CHUNK_PIXELS;
            }
            err = lcd_port_spi_write(pixels, count * 2U);
            remaining -= count;
        }
    }
    lcd_port_cs(true);
    return err;
}

