/*
 * lcd_port.c
 *
 *  Created on: 2026年11月18日
 *      Author: Wendell
 */

#include "lcd_port.h"
#include "board/service/background.h"
#include <stddef.h>

/* At the configured 1 MHz, 4096 bytes need about 33 ms on the wire.
 * Allow 100 ms of polling delay per chunk, plus ISR/background-service overhead.
 * This polling budget is not a hard wall-clock deadline.
 * Revisit these limits if the bitrate or transfer implementation changes.
 */
#define LCD_SPI_CHUNK_BYTES      (4096U)
#define LCD_SPI_POLL_DELAY_US    (10U)
#define LCD_SPI_POLL_LIMIT       (10000U)

typedef enum e_lcd_spi_state
{
    LCD_SPI_IDLE,
    LCD_SPI_PENDING,
    LCD_SPI_COMPLETE,
    LCD_SPI_FAILED
} lcd_spi_state_t;

/* Shared between main code and the SPI interrupt callback. */
static volatile lcd_spi_state_t s_spi_state = LCD_SPI_IDLE;
static volatile fsp_err_t s_spi_result = FSP_SUCCESS;
static bool s_spi_open = false;
static bool s_write_active = false;
static fsp_err_t s_gpio_result = FSP_SUCCESS;

static bool lcd_port_context_valid(void)
{
    return (__get_IPSR() == 0U) && (__get_PRIMASK() == 0U) &&
           (__get_BASEPRI() == 0U) && (__get_FAULTMASK() == 0U);
}

static void lcd_port_pin_write(bsp_io_port_pin_t pin, bool high)
{
    bsp_io_level_t level = high ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW;
    fsp_err_t err = R_IOPORT_PinWrite(&g_ioport_ctrl, pin, level);
    if ((s_gpio_result == FSP_SUCCESS) && (err != FSP_SUCCESS))
    {
        s_gpio_result = err;
    }

    /* Conservative CS/DC setup, hold and CS-high pulse time margin.
     * Delay before AND after an edge protects the preceding transfer too.
     */
    R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MICROSECONDS);
}

static fsp_err_t lcd_port_stop_spi(fsp_err_t cause)
{
    /* Stop hardware and IRQ access before the caller's buffer goes out of scope. */
    fsp_err_t err = R_SPI_Close(&g_spi_lcd_ctrl);
    s_spi_open = false;
    s_spi_state = LCD_SPI_IDLE;
    return (err == FSP_SUCCESS) ? cause : err;
}

fsp_err_t lcd_port_init(void)
{
    if (!lcd_port_context_valid())//检测lcd_port上下文是否合法 但不知道为什么会有
    {
        return FSP_ERR_INVALID_CALL;
    }
    if (s_write_active)//记录spi是否活跃
    {
        return FSP_ERR_IN_USE;
    }
    if (s_spi_open)//记录是否打开 前面的s_  证明是一个static
    {
        return s_gpio_result;
    }

    s_gpio_result = FSP_SUCCESS;
    lcd_port_cs(true);//三个引脚全部拉高
    lcd_port_dc(true);
    lcd_port_reset(true);
    if (s_gpio_result != FSP_SUCCESS)
    {
        return s_gpio_result;//不成功提前返回
    }
    //成功继续操作
    s_spi_state = LCD_SPI_IDLE;
    s_spi_result = FSP_SUCCESS;
    fsp_err_t err = R_SPI_Open(&g_spi_lcd_ctrl, &g_spi_lcd_cfg);//打开SPI 外设
    if (err == FSP_SUCCESS)
    {
        s_spi_open = true;
    }
    return err;
}

fsp_err_t lcd_port_spi_write(const uint8_t * data, uint32_t length)
{
    if (length == 0U)
    {
        return FSP_SUCCESS;
    }
    if (data == NULL)
    {
        return FSP_ERR_INVALID_POINTER;
    }
    if (!lcd_port_context_valid())
    {
        return FSP_ERR_INVALID_CALL;
    }
    if (!s_spi_open)
    {
        return FSP_ERR_NOT_OPEN;
    }
    if (s_write_active)
    {
        return FSP_ERR_IN_USE;
    }
    if (s_gpio_result != FSP_SUCCESS)
    {
        return s_gpio_result;
    }

    s_write_active = true;
    fsp_err_t err = FSP_SUCCESS;
    while (length != 0U)
    {
        uint32_t count = (length > LCD_SPI_CHUNK_BYTES) ? LCD_SPI_CHUNK_BYTES : length;
        s_spi_result = FSP_SUCCESS;
        s_spi_state = LCD_SPI_PENDING;  /* Set BEFORE starting: IRQ may fire early. */
        err = R_SPI_Write(&g_spi_lcd_ctrl, data, count, SPI_BIT_WIDTH_8_BITS);
        if (err != FSP_SUCCESS)
        {
            /* This instance is exclusively owned by this port; abort on failure. */
            err = lcd_port_stop_spi(err);
            break;
        }

        uint32_t polls = 0U;
        while ((s_spi_state == LCD_SPI_PENDING) && (polls < LCD_SPI_POLL_LIMIT))
        {
            background_service_poll();
            R_BSP_SoftwareDelay(LCD_SPI_POLL_DELAY_US, BSP_DELAY_UNITS_MICROSECONDS);
            ++polls;
        }

        if (s_spi_state == LCD_SPI_PENDING)
        {
            err = lcd_port_stop_spi(FSP_ERR_TIMEOUT);
            break;
        }
        if (s_spi_state == LCD_SPI_FAILED)
        {
            err = lcd_port_stop_spi(s_spi_result);
            break;
        }

        s_spi_state = LCD_SPI_IDLE;
        data += count;
        length -= count;
    }
    s_write_active = false;
    return err;
}

void lcd_port_cs(bool high)
{
    R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MICROSECONDS);
    lcd_port_pin_write(LCD_CS, high);
}

void lcd_port_dc(bool high)
{
    R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MICROSECONDS);
    lcd_port_pin_write(LCD_DC, high);
}

void lcd_port_reset(bool high)
{
    lcd_port_pin_write(LCD_RST, high);
}

void lcd_port_delay_ms(uint32_t milliseconds)
{
    while (milliseconds != 0U)
    {
        background_service_poll();
        R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MILLISECONDS); --milliseconds;
    }
}

void lcd_spi_callback(spi_callback_args_t * p_args)
{
    if ((p_args == NULL) || (p_args->channel != g_spi_lcd_cfg.channel) ||
        (s_spi_state != LCD_SPI_PENDING))
    {
        return;
    }

    switch (p_args->event)
    {
        case SPI_EVENT_TRANSFER_COMPLETE:
            /* FSP TEI reports that the last frame has left the shift register. */
            s_spi_state = LCD_SPI_COMPLETE;
            break;

        case SPI_EVENT_TRANSFER_ABORTED:
            s_spi_result = FSP_ERR_ABORTED;
            s_spi_state = LCD_SPI_FAILED;
            break;

        default:
            s_spi_result = FSP_ERR_WRITE_FAILED;
            s_spi_state = LCD_SPI_FAILED;
            break;
    }
}

