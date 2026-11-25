#include "key_demo.h"
#include "lcd_demo.h"
#include "board/keys/key_port.h"
#include "components/lcd/st7735P3.h"
#include "components/lcd/lcd_panel_config.h"
#include "hal_data.h"
#include <stddef.h>

static uint8_t s_wallpaper;
static bool s_test_mode;
static bool s_blink;
static uint32_t s_last_blink_ms;

static fsp_err_t key_demo_show_wallpaper(void)
{
    switch (s_wallpaper)
    {
        case 1U: return lcd_demo_show_profile();
        case 2U: return lcd_demo_show_photo();
        default: return lcd_demo_show_profile_wire();
    }
}

void key_demo_init(void)
{
    s_wallpaper = LCD_DEMO_WALLPAPER;
    s_test_mode = (LCD_DEMO_SHOW_PROFILE == 0U);
    s_blink = false;
    s_last_blink_ms = 0U;
}

fsp_err_t key_demo_handle_event(const button_event_t * event)
{
    if (event == NULL)
    {
        return FSP_ERR_INVALID_POINTER;
    }
    if (event->id != KEY_PORT_CENTER)
    {
        return FSP_SUCCESS;
    }
    switch (event->type)
    {
        case BUTTON_EVENT_PRESS:
            return R_IOPORT_PinWrite(&g_ioport_ctrl, BSP_IO_PORT_08_PIN_01, BSP_IO_LEVEL_HIGH);
        case BUTTON_EVENT_RELEASE:
            return R_IOPORT_PinWrite(&g_ioport_ctrl, BSP_IO_PORT_08_PIN_01, BSP_IO_LEVEL_LOW);
        case BUTTON_EVENT_CLICK:
            s_wallpaper = (uint8_t) ((s_wallpaper % 3U) + 1U);
            s_test_mode = false;
            return key_demo_show_wallpaper();
        case BUTTON_EVENT_LONG_PRESS:
            s_test_mode = !s_test_mode;
            return s_test_mode ? lcd_demo_run() : key_demo_show_wallpaper();
        default:
            return FSP_SUCCESS;
    }
}

fsp_err_t key_demo_update(uint32_t now_ms)
{
    if (s_test_mode && ((uint32_t) (now_ms - s_last_blink_ms) >= 500U))
    {
        s_last_blink_ms = now_ms;
        s_blink = !s_blink;
        return st7735_fill_rect((LCD_PANEL_WIDTH - 16U) / 2U, LCD_PANEL_HEIGHT - 40U, 16U, 16U,
                               s_blink ? ST7735_COLOR_WHITE : ST7735_COLOR_BLACK);
    }
    return FSP_SUCCESS;
}
