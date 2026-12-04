#include "ui_manager.h"
#include <stddef.h>

void ui_manager_init(ui_manager_t * manager, uint8_t wallpaper, bool intro_enabled)
{
    *manager = (ui_manager_t) {0};
    manager->location.page = UI_PAGE_HOME;
    manager->settings = (ui_settings_t) {UI_MENU_LIST, (wallpaper >= 1U && wallpaper <= 3U) ? wallpaper : 1U, intro_enabled};
    manager->defaults = manager->settings;
    manager->revision = 1U;
}

bool ui_manager_open(ui_manager_t * manager, ui_page_id_t page)
{
    if ((ui_page_get(page) == NULL) || (manager->depth >= UI_RETURN_DEPTH)) { return false; }
    manager->history[manager->depth++] = manager->location;
    manager->location = (ui_location_t) {.page = page};
    manager->overlay = UI_OVERLAY_NONE;
    ++manager->revision;
    return true;
}

static ui_effect_t ui_notice(ui_manager_t * manager, ui_notice_t notice)
{
    if (!ui_manager_open(manager, UI_PAGE_NOTICE)) { return UI_EFFECT_NONE; }
    manager->notice = notice;
    return UI_EFFECT_REDRAW;
}

static ui_effect_t ui_back(ui_manager_t * manager)
{
    if (manager->depth == 0U) { return UI_EFFECT_NONE; }
    manager->location = manager->history[--manager->depth];
    ++manager->revision;
    return UI_EFFECT_REDRAW;
}

ui_effect_t ui_manager_input(ui_manager_t * manager, ui_input_t input)
{
    if (input == UI_INPUT_HOME)
    {
        manager->location = (ui_location_t) {.page = UI_PAGE_HOME};
        manager->depth = 0U; manager->overlay = UI_OVERLAY_NONE;
        ++manager->revision;
        return UI_EFFECT_REDRAW;
    }
    if (manager->overlay != UI_OVERLAY_NONE)
    {
        if ((input == UI_INPUT_BACK) || (input == UI_INPUT_ENTER))
        {
            manager->overlay = UI_OVERLAY_NONE; ++manager->revision;
            return UI_EFFECT_REDRAW;
        }
        if ((manager->overlay == UI_OVERLAY_WALLPAPER) && ((input == UI_INPUT_UP) || (input == UI_INPUT_DOWN)))
        {
            uint8_t value = manager->settings.wallpaper;
            manager->settings.wallpaper = (input == UI_INPUT_DOWN) ? (uint8_t)(value % 3U + 1U) : (uint8_t)((value + 1U) % 3U + 1U);
            ++manager->revision;
            return UI_EFFECT_WALLPAPER;
        }
        return UI_EFFECT_NONE;
    }
    if (input == UI_INPUT_BACK) { return ui_back(manager); }
    const ui_page_t * page = ui_page_get(manager->location.page);
    if ((page == NULL) || (page->count == 0U)) { return UI_EFFECT_NONE; }
    if ((input == UI_INPUT_UP) || (input == UI_INPUT_DOWN))
    {
        uint8_t old = manager->location.selected;
        if ((input == UI_INPUT_UP) && (old != 0U)) { --manager->location.selected; }
        if ((input == UI_INPUT_DOWN) && (old + 1U < page->count)) { ++manager->location.selected; }
        if (old == manager->location.selected) { return UI_EFFECT_NONE; }
        if (manager->location.selected < manager->location.first) { manager->location.first = manager->location.selected; }
        if (manager->location.selected >= manager->location.first + UI_VISIBLE_ROWS)
        { manager->location.first = (uint8_t)(manager->location.selected - UI_VISIBLE_ROWS + 1U); }
        ++manager->revision;
        return UI_EFFECT_REDRAW;
    }
    if (input != UI_INPUT_ENTER) { return UI_EFFECT_NONE; }
    const ui_menu_item_t * item = &page->items[manager->location.selected];
    if (!item->enabled) { return ui_notice(manager, UI_NOTICE_ICONS); }
    switch (item->action)
    {
        case UI_ACTION_OPEN: return ui_manager_open(manager, item->target) ? UI_EFFECT_REDRAW : UI_EFFECT_NONE;
        case UI_ACTION_NOT_READY: return ui_notice(manager, UI_NOTICE_NOT_READY);
        case UI_ACTION_HID_START:
            return ui_manager_open(manager, UI_PAGE_HID_MOUSE) ? UI_EFFECT_HID_START : UI_EFFECT_NONE;
        case UI_ACTION_HID_TEST: return UI_EFFECT_HID_TEST;
        case UI_ACTION_ICONS: return ui_notice(manager, UI_NOTICE_ICONS);
        case UI_ACTION_LIST: manager->settings.style = UI_MENU_LIST; break;
        case UI_ACTION_PHOTO1: case UI_ACTION_PHOTO2: case UI_ACTION_PHOTO3:
            manager->settings.wallpaper = (uint8_t)(item->action - UI_ACTION_PHOTO1 + 1);
            manager->overlay = UI_OVERLAY_WALLPAPER; ++manager->revision;
            return UI_EFFECT_WALLPAPER;
        case UI_ACTION_INTRO_ON: manager->settings.intro_enabled = true; break;
        case UI_ACTION_INTRO_OFF: manager->settings.intro_enabled = false; break;
        case UI_ACTION_PREVIEW_INTRO:
            return manager->settings.intro_enabled ? UI_EFFECT_INTRO : ui_notice(manager, UI_NOTICE_INTRO_OFF);
        case UI_ACTION_TEST:
            manager->overlay = UI_OVERLAY_TEST; ++manager->revision; return UI_EFFECT_TEST;
        case UI_ACTION_BACK: return ui_back(manager);
        case UI_ACTION_RESET:
            manager->settings = manager->defaults;
            (void)ui_back(manager);
            return ui_notice(manager, UI_NOTICE_RESTORED);
        default: return UI_EFFECT_NONE;
    }
    ++manager->revision;
    return UI_EFFECT_REDRAW;
}

const char * ui_manager_item_value(const ui_manager_t * manager, uint8_t index)
{
    switch (manager->location.page)
    {
        case UI_PAGE_SETTINGS:
            if (index == 0U) { return "List"; }
            if (index == 1U) { return manager->settings.wallpaper == 1U ? "1/3" : manager->settings.wallpaper == 2U ? "2/3" : "3/3"; }
            if (index == 2U) { return manager->settings.intro_enabled ? "On" : "Off"; }
            break;
        case UI_PAGE_LAYOUT: return index == 0U ? "*" : "soon";
        case UI_PAGE_WALLPAPER: return index + 1U == manager->settings.wallpaper ? "*" : "";
        case UI_PAGE_BOOT: return ((index == 0U) == manager->settings.intro_enabled) ? "*" : "";
        default: break;
    }
    return "";
}
