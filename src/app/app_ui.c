#include "app_ui.h"
#include "app/app_storage.h"
#include "app/app_hid.h"
#include "app/demos/flash_demo.h"
#include "app/demos/flash_write_demo.h"
#include "board/keys/key_port.h"
#include "app/demos/lcd_demo.h"
#include "app/demos/splash_demo.h"
#include "components/lcd/st7735P3.h"
#include "ui/widgets/ui_menu.h"
#include "ui/widgets/ui_label.h"
#include "ui/gfx/fonts/ui_fonts.h"

static ui_manager_t s_ui;
static uint32_t s_drawn_revision;
static ui_location_t s_drawn_location;
static bool s_preview;

void app_ui_init(void)
{
    ui_manager_init(&s_ui, LCD_DEMO_WALLPAPER, SPLASH_DEMO_ENABLED != 0U);
    s_drawn_revision = 0U;
    s_preview = false;
}

const ui_manager_t * app_ui_state(void) { return &s_ui; }

fsp_err_t app_ui_handle_event(const button_event_t * event, uint32_t now_ms)
{
    if (app_hid_handle_event(event)) { return FSP_SUCCESS; }
    if (s_ui.location.page == UI_PAGE_HID_MOUSE && event->id == KEY_PORT_CENTER &&
        event->type == BUTTON_EVENT_CLICK)
    { (void)app_hid_set_enabled(true); return FSP_SUCCESS; }
    ui_input_t input;
    if ((event->id == KEY_PORT_CENTER) && (event->type == BUTTON_EVENT_LONG_PRESS)) { input = UI_INPUT_HOME; }
    else if ((event->id == KEY_PORT_CENTER) && (event->type == BUTTON_EVENT_CLICK)) { input = UI_INPUT_ENTER; }
    else if ((event->type == BUTTON_EVENT_PRESS) || (event->type == BUTTON_EVENT_REPEAT))
    {
        switch (event->id)
        {
            case KEY_PORT_UP: input = UI_INPUT_UP; break;
            case KEY_PORT_DOWN: input = UI_INPUT_DOWN; break;
            case KEY_PORT_LEFT: input = UI_INPUT_BACK; break;
            case KEY_PORT_RIGHT: input = UI_INPUT_ENTER; break;
            default: return FSP_SUCCESS;
        }
    }
    else { return FSP_SUCCESS; }
    if (s_preview)
    {
        if ((input != UI_INPUT_HOME) && (input != UI_INPUT_BACK) && (input != UI_INPUT_ENTER)) { return FSP_SUCCESS; }
        s_preview = false;
        s_drawn_revision = 0U;
        if (input != UI_INPUT_HOME) { return FSP_SUCCESS; }
    }
    ui_overlay_t previous_overlay = s_ui.overlay;
    ui_effect_t effect = ui_manager_input(&s_ui, input);
    if (previous_overlay != UI_OVERLAY_NONE && s_ui.overlay == UI_OVERLAY_NONE) { s_drawn_revision = 0U; }
    fsp_err_t err = FSP_SUCCESS;
    if (effect == UI_EFFECT_HID_START) { (void)app_hid_set_enabled(true); }
    if (effect == UI_EFFECT_HID_TEST) { (void)app_hid_test_move(); }
    if (s_ui.location.page != UI_PAGE_HID_MOUSE) { (void)app_hid_set_enabled(false); }
    if (effect == UI_EFFECT_WALLPAPER)
    {
        err = s_ui.settings.wallpaper == 1U ? lcd_demo_show_profile() :
              s_ui.settings.wallpaper == 2U ? lcd_demo_show_photo() : lcd_demo_show_profile_wire();
    }
    else if (effect == UI_EFFECT_TEST) { err = lcd_demo_run(); }
    else if (effect == UI_EFFECT_INTRO)
    {
        err = splash_demo_start(now_ms);
        s_preview = err == FSP_SUCCESS;
    }
    if ((err == FSP_SUCCESS) && (s_ui.overlay != UI_OVERLAY_NONE)) { s_drawn_revision = s_ui.revision; }
    return err;
}

static fsp_err_t app_ui_information(const ui_page_t * page)
{
    if (page->id == UI_PAGE_HID_STATUS || page->id == UI_PAGE_HID_MOUSE)
    { return app_hid_draw(page->id == UI_PAGE_HID_MOUSE); }
    if (page->id == UI_PAGE_STORAGE) { return app_storage_draw(); }
    if (page->id == UI_PAGE_FLASH) { return flash_demo_draw(); }
    static const char * const notices[][4] =
    {
        {"UI page is ready.", "USB/SD drivers", "are not connected.", "Left: return"},
        {"Icon carousel", "is coming later.", "List stays active.", "Left: return"},
        {"Defaults restored.", "Settings use RAM.", "Restart also resets.", "Left: return"},
        {"Boot intro is Off.", "Enable it first", "to preview it.", "Left: return"}
    };
    fsp_err_t err = FSP_SUCCESS;
    if (page->id == UI_PAGE_ABOUT)
    {
        err = ui_label_draw(ui_font_28(), "Wendell", 5, 65, 123U, 0xFFFFU, 0U);
        if (err == FSP_SUCCESS) { err = ui_label_draw(ui_font_12(), "USB Pocket Console", 6, 90, 122U, 0x07FFU, 0U); }
        if (err == FSP_SUCCESS) { err = ui_label_draw(ui_font_11(), "Built to learn.", 25, 113, 100U, 0xFFFFU, 0U); }
        return err;
    }
    uint8_t count = page->id == UI_PAGE_NOTICE ? 4U : page->line_count;
    for (uint8_t i = 0U; (i < count) && (err == FSP_SUCCESS); ++i)
    {
        const char * line = page->id == UI_PAGE_NOTICE ? notices[s_ui.notice][i] : page->lines[i];
        err = ui_label_draw(ui_font_11(), line, 5, (int16_t)(40 + 16 * i), 123U, 0xFFFFU, 0U);
    }
    return err;
}

fsp_err_t app_ui_update(uint32_t now_ms)
{
    static uint32_t hid_revision;
    if (s_ui.location.page != UI_PAGE_HID_MOUSE) { (void)app_hid_set_enabled(false); }
    if ((s_ui.location.page == UI_PAGE_HID_STATUS || s_ui.location.page == UI_PAGE_HID_MOUSE) &&
        hid_revision != app_hid_status()->revision)
    { hid_revision = app_hid_status()->revision; s_drawn_revision = 0U; }
    static uint32_t storage_revision;
    if (s_ui.location.page == UI_PAGE_STORAGE && storage_revision != app_storage_status()->revision)
    {
        storage_revision = app_storage_status()->revision;
        s_drawn_revision = 0U;
    }
    static uint32_t flash_revision;
    if ((s_ui.location.page == UI_PAGE_FLASH) && (flash_revision != flash_write_result()->revision))
    {
        flash_revision = flash_write_result()->revision;
        s_drawn_revision = 0U;
    }
    if (s_preview)
    {
        fsp_err_t err = splash_demo_update(now_ms);
        if ((err != FSP_SUCCESS) || !splash_demo_finished()) { return err; }
        s_preview = false;
        s_drawn_revision = 0U;
    }
    if ((s_drawn_revision == s_ui.revision) || (s_ui.overlay != UI_OVERLAY_NONE)) { return FSP_SUCCESS; }
    const ui_page_t * page = ui_page_get(s_ui.location.page);
    if (page == NULL) { return FSP_ERR_INVALID_ARGUMENT; }
    bool partial = (s_drawn_revision != 0U) && (s_drawn_location.page == s_ui.location.page) &&
                   (s_drawn_location.first == s_ui.location.first) &&
                   (s_drawn_location.selected != s_ui.location.selected);
    fsp_err_t err = FSP_SUCCESS;
    if (partial)
    {
        err = ui_menu_draw_row(&s_ui, s_drawn_location.selected);
        if (err == FSP_SUCCESS) { err = ui_menu_draw_row(&s_ui, s_ui.location.selected); }
    }
    else
    {
        err = st7735_fill_rect(0U, 0U, 128U, 150U, 0U);
        for (uint8_t i = s_ui.location.first; (i < page->count) && (i < s_ui.location.first + UI_VISIBLE_ROWS) && (err == FSP_SUCCESS); ++i)
        { err = ui_menu_draw_row(&s_ui, i); }
        if ((err == FSP_SUCCESS) && (page->count == 0U)) { err = app_ui_information(page); }
        if (err == FSP_SUCCESS) { err = ui_menu_draw_footer(); }
        if (err == FSP_SUCCESS && page->id == UI_PAGE_HID_MOUSE && app_hid_status()->enabled)
        {
            err = st7735_fill_rect(0U, 133U, 128U, 17U, 0U);
            if (err == FSP_SUCCESS) { err = ui_label_draw(ui_font_11(), "Hold OK: Home", 15, 145, 113U, 0xBDF7U, 0U); }
        }
    }
    if (err == FSP_SUCCESS) { err = ui_menu_draw_header(&s_ui); }
    if (err == FSP_SUCCESS)
    {
        s_drawn_revision = s_ui.revision;
        s_drawn_location = s_ui.location;
    }
    return err;
}
