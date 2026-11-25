#include "ui_menu.h"
#include "ui_label.h"
#include "ui/gfx/fonts/ui_fonts.h"
#include "components/lcd/st7735P3.h"
#include <string.h>

fsp_err_t ui_menu_draw_row(const ui_manager_t * manager, uint8_t index)
{
    const ui_page_t * page = ui_page_get(manager->location.page);
    if ((index >= page->count) || (index < manager->location.first) ||
        (index >= manager->location.first + UI_VISIBLE_ROWS)) { return FSP_SUCCESS; }
    uint16_t top = (uint16_t)(28U + (index - manager->location.first) * 19U);
    uint16_t bg = index == manager->location.selected ? 0x032FU : 0U;
    uint16_t fg = page->items[index].enabled ? 0xFFFFU : 0x8410U;
    fsp_err_t err = st7735_fill_rect(2U, top, 123U, 19U, bg);
    if (err != FSP_SUCCESS) { return err; }
    const char * value = ui_manager_item_value(manager, index);
    ui_text_bounds_t bounds;
    (void)ui_text_measure(ui_font_11(), value, &bounds);
    uint16_t value_width = (uint16_t)(bounds.right - bounds.left);
    uint16_t label_width = (uint16_t)(108U - (value_width != 0U ? value_width + 5U : 0U));
    err = ui_label_draw(ui_font_12(), page->items[index].label, 14, (int16_t)(top + 14U), label_width, fg, bg);
    if (err != FSP_SUCCESS) { return err; }
    if (index == manager->location.selected)
    {
        err = ui_label_draw(ui_font_11(), ">", 4, (int16_t)(top + 14U), 8U, 0x07FFU, bg);
        if (err != FSP_SUCCESS) { return err; }
    }
    if (strlen(value) != 0U)
    {
        err = ui_label_draw(ui_font_11(), value, (int16_t)(121U - value_width), (int16_t)(top + 14U),
                            (uint16_t)(value_width + 2U), 0x07FFU, bg);
    }
    return err;
}

fsp_err_t ui_menu_draw_header(const ui_manager_t * manager)
{
    const ui_page_t * page = ui_page_get(manager->location.page);
    fsp_err_t err = ui_label_draw(ui_font_12(), page->title, 5, 17, page->count ? 93U : 121U, 0xFFFFU, 0U);
    if (err != FSP_SUCCESS) { return err; }
    if (page->count != 0U)
    {
        /* This compact menu has at most nine entries per page. */
        char count[4] = {(char)('1' + manager->location.selected), '/', (char)('0' + page->count), '\0'};
        err = ui_label_draw(ui_font_11(), count, 101, 17, 27U, 0x07FFU, 0U);
        if (err != FSP_SUCCESS) { return err; }
    }
    return st7735_fill_rect(4U, 23U, 120U, 1U, 0x03EFU);
}

fsp_err_t ui_menu_draw_footer(void)
{
    fsp_err_t err = st7735_fill_rect(4U, 131U, 120U, 1U, 0x03EFU);
    if (err != FSP_SUCCESS) { return err; }
    err = ui_label_draw(ui_font_11(), "Left:Back", 4, 145, 67U, 0xBDF7U, 0U);
    if (err != FSP_SUCCESS) { return err; }
    return ui_label_draw(ui_font_11(), "OK:Enter", 75, 145, 53U, 0xBDF7U, 0U);
}
