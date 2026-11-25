/* Run the real animation and LCD text renderer against an emulated LCD RAM. */
#include "app/demos/splash_demo.h"
#include "ui/gfx/gfx_text.h"
#include "ui/gfx/fonts/arial_bold_italic.h"
#include "components/lcd/st7735P3.h"
#include <stddef.h>

#define CHECK(expr) do { if (!(expr)) { return (uint32_t) __LINE__; } } while (0)

uint8_t test_frame[128U * 150U * 2U];
uint32_t test_finished_ms;
static uint16_t s_x, s_y, s_width, s_height;
static uint32_t s_written;
static bool s_fail;

uint32_t splash_tests_run(void);
void * memset(void * dest, int value, size_t count);
void * memcpy(void * dest, const void * source, size_t count);

void * memset(void * dest, int value, size_t count)
{
    unsigned char * p = dest;
    while (count-- != 0U) { *p++ = (unsigned char) value; }
    return dest;
}

void * memcpy(void * dest, const void * source, size_t count)
{
    unsigned char * p = dest;
    const unsigned char * q = source;
    while (count-- != 0U) { *p++ = *q++; }
    return dest;
}

fsp_err_t st7735_set_window(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    if (s_fail) { s_fail = false; return FSP_ERR_WRITE_FAILED; }
    if ((width == 0U) || (height == 0U) || (x + width > 128U) || (y + height > 150U))
    { return FSP_ERR_INVALID_ARGUMENT; }
    s_x = x; s_y = y; s_width = width; s_height = height; s_written = 0U;
    return FSP_SUCCESS;
}

fsp_err_t st7735_write_command(uint8_t command)
{
    return command == ST7735_CMD_RAMWR ? FSP_SUCCESS : FSP_ERR_INVALID_ARGUMENT;
}

fsp_err_t st7735_write_data(const uint8_t * data, uint32_t length)
{
    if ((length & 1U) != 0U) { return FSP_ERR_INVALID_SIZE; }
    for (uint32_t i = 0U; i < length; i += 2U)
    {
        if (s_written >= (uint32_t) s_width * s_height) { return FSP_ERR_OVERFLOW; }
        uint32_t x = s_x + s_written % s_width;
        uint32_t y = s_y + s_written / s_width;
        uint32_t target = (y * 128U + x) * 2U;
        test_frame[target] = data[i]; test_frame[target + 1U] = data[i + 1U];
        ++s_written;
    }
    return FSP_SUCCESS;
}

fsp_err_t st7735_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
    fsp_err_t err = st7735_set_window(x, y, width, height);
    if (err != FSP_SUCCESS) { return err; }
    for (uint32_t row = y; row < (uint32_t) y + height; ++row)
    {
        for (uint32_t column = x; column < (uint32_t) x + width; ++column)
        {
            uint32_t target = (row * 128U + column) * 2U;
            test_frame[target] = (uint8_t) (color >> 8);
            test_frame[target + 1U] = (uint8_t) color;
        }
    }
    return FSP_SUCCESS;
}

uint32_t splash_tests_run(void)
{
    ui_text_bounds_t bounds;
    CHECK(!ui_text_measure(NULL, "Wendell", &bounds));
    CHECK(ui_text_measure(&s_font_arial_bi_28, "", &bounds));
    CHECK(bounds.left == 0 && bounds.right == 0);
    CHECK(ui_text_measure(&s_font_arial_bi_28, "Wendell", &bounds));
    CHECK(bounds.right - bounds.left <= 128);
    CHECK(ui_text_measure(&s_font_arial_bi_11, "USB Pocket Console", &bounds));
    int16_t small_width = (int16_t) (bounds.right - bounds.left);
    CHECK(ui_text_measure(&s_font_arial_bi_12, "USB Pocket Console", &bounds));
    CHECK(bounds.right - bounds.left > small_width);
    CHECK(bounds.right - bounds.left <= 128);
    CHECK(gfx_text_draw_region(&s_font_arial_bi_28, "Wendell", 0, 0,
                              -200, -200, 10U, 10U, 0xFFFFU, 0U) == FSP_SUCCESS);

    CHECK(splash_demo_start(0U) == FSP_SUCCESS);
    s_fail = true;
    CHECK(splash_demo_update(35U) == FSP_ERR_WRITE_FAILED);
    CHECK(splash_demo_start(0U) == FSP_SUCCESS);
    for (uint32_t time = 1U; time <= 6000U; ++time)
    {
        CHECK(splash_demo_update(time) == FSP_SUCCESS);
        if (splash_demo_finished()) { test_finished_ms = time; break; }
    }
    CHECK(test_finished_ms > 4000U && test_finished_ms < 6000U);

    /* The final dirty-region animation must exactly equal a fresh full render:
     * catches reveal gaps, bounce trails and inadvertent erasure of the title.
     */
    ui_text_bounds_t title, subtitle;
    CHECK(ui_text_measure(&s_font_arial_bi_28, "Wendell", &title));
    CHECK(ui_text_measure(&s_font_arial_bi_12, "USB Pocket Console", &subtitle));
    int16_t tx = (int16_t) ((128 - (title.right - title.left)) / 2 - title.left);
    int16_t sx = (int16_t) ((128 - (subtitle.right - subtitle.left)) / 2 - subtitle.left);
    uint8_t row[256];
    for (int16_t y = 0; y < 150; ++y)
    {
        if (y < 74)
        { ui_text_render_row(&s_font_arial_bi_28, "Wendell", tx, 68, 0, y, 128U, 0xFFFFU, 0U, row); }
        else
        { ui_text_render_row(&s_font_arial_bi_12, "USB Pocket Console", sx, 93, 0, y, 128U, 0xFFFFU, 0U, row); }
        for (uint32_t i = 0U; i < 256U; ++i)
        { CHECK(row[i] == test_frame[(uint32_t) y * 256U + i]); }
    }
    return 0U;
}
