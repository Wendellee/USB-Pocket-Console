/*
 * st7735P3.h
 *
 *  Created on: 2026年11月18日
 *      Author: Wendell
 */

#ifndef ST7735P3_H_
#define ST7735P3_H_

#include <stdint.h>
#include "bsp_api.h"

/* Command bytes: compare with the controller command table. */
#define ST7735_CMD_SWRESET    (0x01U)
#define ST7735_CMD_SLPOUT     (0x11U)
#define ST7735_CMD_NORON      (0x13U)
#define ST7735_CMD_INVOFF     (0x20U)
#define ST7735_CMD_INVON      (0x21U)
#define ST7735_CMD_DISPOFF    (0x28U)
#define ST7735_CMD_DISPON     (0x29U)
#define ST7735_CMD_CASET      (0x2AU)
#define ST7735_CMD_RASET      (0x2BU)
#define ST7735_CMD_RAMWR      (0x2CU)
#define ST7735_CMD_MADCTL     (0x36U)
#define ST7735_CMD_COLMOD     (0x3AU)
#define ST7735_COLMOD_RGB565  (0x05U)

/* Logical RGB565 colors; panel RGB/BGR selection belongs to MADCTL. */
#define ST7735_COLOR_BLACK    (0x0000U)
#define ST7735_COLOR_WHITE    (0xFFFFU)
#define ST7735_COLOR_RED      (0xF800U)
#define ST7735_COLOR_GREEN    (0x07E0U)
#define ST7735_COLOR_BLUE     (0x001FU)

/*
 * Blocking, single-caller interfaces: do not call from an ISR.
 * The port must finish (or abort on error) SPI before returning and must meet
 * CS/DC setup/hold timing. Initialize the port and panel before drawing.
 * These functions do not configure orientation, pixel format or backlight.
 */
fsp_err_t st7735_write_command(uint8_t command);

/* length == 0 is a no-op; otherwise data must not be NULL. */
fsp_err_t st7735_write_data(const uint8_t * data, uint32_t length);

/* Send the command once, followed by length parameter bytes under one CS. */
fsp_err_t st7735_write_register(uint8_t command, const uint8_t * data, uint32_t length);

/*
 * Logical portrait coordinates. Reject zero sizes or rectangles outside the
 * panel; no clipping. Apply panel offsets once. Sends CASET/RASET, not RAMWR.
 */
fsp_err_t st7735_set_window(uint16_t x, uint16_t y, uint16_t width, uint16_t height);

/* Require COLMOD=RGB565. Colors are sent high byte first. */
fsp_err_t st7735_draw_pixel(uint16_t x, uint16_t y, uint16_t color);
fsp_err_t st7735_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);

#endif /* ST7735P3_H_ */

