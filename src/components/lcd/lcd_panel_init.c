/*
 * lcd_panel_init.c
 *
 *  Created on: 2026年11月18日
 *      Author: Wendell
 */

#include "lcd_panel_init.h"
#include "lcd_panel_config.h"
#include "board/lcd/lcd_port.h"
#include "st7735P3.h"

/*
 * Parameter source: LCD supplier's active LCD_Init() in
 * ST7735S_BOE_80x160_4W-SPI_R200_OK/lcd/lcd.c.
 * That project's main.h actually selects COL=128, ROW=150; BlockWrite uses Y+5.
 * Ignore the alternative initialization blocks inside comments in that file.
 * The supplied module specification says ST7735P3; controller identity and
 * these analog/gamma parameters remain subject to physical panel validation.
 */
typedef struct st_lcd_panel_init_command
{
    uint8_t command;
    uint8_t length;
    uint8_t data[16];
} lcd_panel_init_command_t;

static const lcd_panel_init_command_t s_panel_init_commands[] =
{
    /* FRMCTR1: normal-mode frame rate. */
    {0xB1U, 3U, {0x05U, 0x3AU, 0x3AU}},
    /* FRMCTR2: idle-mode frame rate. */
    {0xB2U, 3U, {0x05U, 0x3AU, 0x3AU}},
    /* FRMCTR3: partial-mode frame rate, two parameter groups. */
    {0xB3U, 6U, {0x05U, 0x3AU, 0x3AU, 0x05U, 0x3AU, 0x3AU}},
    /* INVCTR: panel inversion driving method; distinct from INVON/INVOFF. */
    {0xB4U, 1U, {0x03U}},
    /* PWCTR1..5: panel supply/drive settings. Keep supplier values together. */
    {0xC0U, 3U, {0x62U, 0x02U, 0x04U}},
    {0xC1U, 1U, {0xC0U}},
    {0xC2U, 2U, {0x0DU, 0x00U}},
    {0xC3U, 2U, {0x8DU, 0x6AU}},
    {0xC4U, 2U, {0x8DU, 0xEEU}},
    /* VMCTR1: VCOM voltage setting. */
    {0xC5U, 1U, {0x0EU}},
    /* GMCTRP1 / GMCTRN1: positive / negative gamma characteristics. */
    {0xE0U, 16U, {0x10U, 0x0EU, 0x02U, 0x03U, 0x0EU, 0x07U, 0x02U, 0x07U,
                  0x0AU, 0x12U, 0x27U, 0x37U, 0x00U, 0x0DU, 0x0EU, 0x10U}},
    {0xE1U, 16U, {0x10U, 0x0EU, 0x03U, 0x03U, 0x0FU, 0x06U, 0x02U, 0x08U,
                  0x0AU, 0x13U, 0x26U, 0x36U, 0x00U, 0x0DU, 0x0EU, 0x10U}}
};

static fsp_err_t lcd_panel_apply_parameters(void)
{
    uint32_t count = (uint32_t) (sizeof(s_panel_init_commands) / sizeof(s_panel_init_commands[0]));
    for (uint32_t i = 0U; i < count; ++i)
    {
        const lcd_panel_init_command_t * entry = &s_panel_init_commands[i];
        fsp_err_t err = st7735_write_register(entry->command, entry->data, entry->length);
        if (err != FSP_SUCCESS)
        {
            return err;
        }
    }
    return FSP_SUCCESS;
}

fsp_err_t lcd_panel_init(void)
{
    fsp_err_t err = lcd_port_init();
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    /* Active-low hardware reset, with CS inactive. No redundant SWRESET. */
    lcd_port_cs(true);
    lcd_port_dc(true);
    lcd_port_reset(true);
    lcd_port_delay_ms(LCD_PANEL_POWER_SETTLE_MS);
    lcd_port_reset(false);
    lcd_port_delay_ms(LCD_PANEL_RESET_LOW_MS);
    lcd_port_reset(true);
    lcd_port_delay_ms(LCD_PANEL_RESET_RECOVERY_MS);

    /* No parameter bytes for SLPOUT; allow internal power/clock stabilization. */
    err = st7735_write_command(ST7735_CMD_SLPOUT);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    lcd_port_delay_ms(LCD_PANEL_SLEEP_OUT_DELAY_MS);

    err = lcd_panel_apply_parameters();
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    uint8_t value = ST7735_COLMOD_RGB565;
    err = st7735_write_register(ST7735_CMD_COLMOD, &value, 1U);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    value = LCD_PANEL_MADCTL;
    err = st7735_write_register(ST7735_CMD_MADCTL, &value, 1U);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    err = st7735_write_command(LCD_PANEL_INVERSION_ENABLED ? ST7735_CMD_INVON : ST7735_CMD_INVOFF);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    err = st7735_write_command(ST7735_CMD_NORON);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    /* Define the visible window, but leave pixel writes to the drawing layer. */
    err = st7735_set_window(0U, 0U, LCD_PANEL_WIDTH, LCD_PANEL_HEIGHT);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    err = st7735_write_command(ST7735_CMD_DISPON);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    lcd_port_delay_ms(LCD_PANEL_DISPLAY_ON_DELAY_MS);
    return FSP_SUCCESS;
}

