/*
 * lcd_demo.c
 *
 *  Created on: 2026年11月18日
 *      Author: Wendell
 */

#include "lcd_demo.h"
#include "components/lcd/lcd_panel_config.h"
#include "components/lcd/st7735P3.h"
#include "images/lcd_demo_profile.h"
#include "images/lcd_demo_photo.h"
#include "images/lcd_demo_profile_wire.h"

#if (LCD_PROFILE_WIDTH > LCD_PANEL_WIDTH) || (LCD_PROFILE_HEIGHT > LCD_PANEL_HEIGHT)
#error "The profile image must fit within the configured panel dimensions."
#endif

#if (LCD_PHOTO_WIDTH > LCD_PANEL_WIDTH) || (LCD_PHOTO_HEIGHT > LCD_PANEL_HEIGHT)
#error "The photo must fit within the configured panel dimensions."
#endif

#if (LCD_PROFILE_WIRE_WIDTH > LCD_PANEL_WIDTH) || (LCD_PROFILE_WIRE_HEIGHT > LCD_PANEL_HEIGHT)
#error "The profile_wire image must fit within the configured panel dimensions."
#endif

typedef struct st_lcd_demo_rect
{
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint16_t color;
} lcd_demo_rect_t;

static const lcd_demo_rect_t s_demo_rects[] =
{
    /* Clear GRAM first; reset does not guarantee black pixel contents. */
    {0U, 0U, LCD_PANEL_WIDTH, LCD_PANEL_HEIGHT, ST7735_COLOR_BLACK},

    /* One-pixel outer border makes missing rows/columns visible. */
    {0U, 0U, LCD_PANEL_WIDTH, 1U, ST7735_COLOR_WHITE},
    {0U, LCD_PANEL_HEIGHT - 1U, LCD_PANEL_WIDTH, 1U, ST7735_COLOR_WHITE},
    {0U, 0U, 1U, LCD_PANEL_HEIGHT, ST7735_COLOR_WHITE},
    {LCD_PANEL_WIDTH - 1U, 0U, 1U, LCD_PANEL_HEIGHT, ST7735_COLOR_WHITE},

    /* Three 16x16 blocks: left=red, middle=green, right=blue. */
    {10U, 20U, 16U, 16U, ST7735_COLOR_RED},
    {40U, 20U, 16U, 16U, ST7735_COLOR_GREEN},
    {70U, 20U, 16U, 16U, ST7735_COLOR_BLUE},

    /* White stripe and unequal corner marks help identify orientation. */
    {16U, 60U, 96U, 8U, ST7735_COLOR_WHITE},
    {3U, 3U, 6U, 6U, ST7735_COLOR_WHITE},
    {LCD_PANEL_WIDTH - 11U, LCD_PANEL_HEIGHT - 11U, 8U, 8U, 0xFFE0U}
};

fsp_err_t lcd_demo_run(void)
{
    uint32_t count = (uint32_t) (sizeof(s_demo_rects) / sizeof(s_demo_rects[0]));
    for (uint32_t i = 0U; i < count; ++i)
    {
        const lcd_demo_rect_t * rect = &s_demo_rects[i];
        fsp_err_t err = st7735_fill_rect(rect->x, rect->y, rect->width, rect->height, rect->color);
        if (err != FSP_SUCCESS)
        {
            return err;
        }
    }
    return FSP_SUCCESS;
}

static fsp_err_t lcd_demo_show_rgb565(const uint8_t * data, uint16_t width, uint16_t height, uint32_t length)
{
    fsp_err_t err = st7735_fill_rect(0U, 0U, LCD_PANEL_WIDTH, LCD_PANEL_HEIGHT, ST7735_COLOR_BLACK);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    /* Center the complete image without stretching or cropping. */
    uint16_t x = (uint16_t) ((LCD_PANEL_WIDTH - width) / 2U);
    uint16_t y = (uint16_t) ((LCD_PANEL_HEIGHT - height) / 2U);
    err = st7735_set_window(x, y, width, height);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    err = st7735_write_command(ST7735_CMD_RAMWR);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    /* Row-major RGB565, high byte first. The blocking port splits large writes
     * without changing CS/DC; Flash data stays valid throughout the transfer.
     */
    return st7735_write_data(data, length);
}

fsp_err_t lcd_demo_show_profile(void)
{
    return lcd_demo_show_rgb565(s_lcd_profile_rgb565, LCD_PROFILE_WIDTH, LCD_PROFILE_HEIGHT,
                               sizeof(s_lcd_profile_rgb565));
}

fsp_err_t lcd_demo_show_photo(void)
{
    return lcd_demo_show_rgb565(s_lcd_photo_rgb565, LCD_PHOTO_WIDTH, LCD_PHOTO_HEIGHT,
                               sizeof(s_lcd_photo_rgb565));
}

fsp_err_t lcd_demo_show_profile_wire(void)
{
    return lcd_demo_show_rgb565(s_lcd_profile_wire_rgb565, LCD_PROFILE_WIRE_WIDTH, LCD_PROFILE_WIRE_HEIGHT,
                               sizeof(s_lcd_profile_wire_rgb565));
}

fsp_err_t lcd_demo_show_wallpaper(void)
{
#if LCD_DEMO_WALLPAPER == 1U
    return lcd_demo_show_profile();
#elif LCD_DEMO_WALLPAPER == 2U
    return lcd_demo_show_photo();
#elif LCD_DEMO_WALLPAPER == 3U
    return lcd_demo_show_profile_wire();
#else
#error "LCD_DEMO_WALLPAPER must be 1 (profile), 2 (photo) or 3 (profile_wire)."
#endif
}

