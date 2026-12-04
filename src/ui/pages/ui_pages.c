#include "ui/core/ui_page.h"
#include <stddef.h>

#define OPEN(label, target) {label, NULL, target, UI_ACTION_OPEN, true}
#define ACTION(label, action) {label, NULL, UI_PAGE_HOME, action, true}
static const ui_menu_item_t s_home[] =
{ OPEN("USB Functions", UI_PAGE_USB), OPEN("Settings", UI_PAGE_SETTINGS), OPEN("Help", UI_PAGE_HELP) };
static const ui_menu_item_t s_usb[] =
{ OPEN("CDC Serial", UI_PAGE_CDC), OPEN("HID", UI_PAGE_HID), OPEN("SD Card Reader", UI_PAGE_SD) };
static const ui_menu_item_t s_cdc[] =
{ ACTION("Connection", UI_ACTION_NOT_READY), ACTION("RX / TX counters", UI_ACTION_NOT_READY), ACTION("Clear counters", UI_ACTION_NOT_READY) };
static const ui_menu_item_t s_hid[] =
{ ACTION("Start mouse", UI_ACTION_HID_START), OPEN("Connection", UI_PAGE_HID_STATUS), ACTION("Test move", UI_ACTION_HID_TEST) };
static const ui_menu_item_t s_sd[] =
{ ACTION("Card status", UI_ACTION_NOT_READY), ACTION("Capacity", UI_ACTION_NOT_READY),
  ACTION("Start reader", UI_ACTION_NOT_READY), ACTION("Stop reader", UI_ACTION_NOT_READY) };
static const ui_menu_item_t s_settings[] =
{ OPEN("Menu style", UI_PAGE_LAYOUT), OPEN("Wallpaper", UI_PAGE_WALLPAPER), OPEN("Boot intro", UI_PAGE_BOOT),
  ACTION("Preview intro", UI_ACTION_PREVIEW_INTRO), ACTION("Display test", UI_ACTION_TEST), OPEN("Restore defaults", UI_PAGE_RESET) };
static const ui_menu_item_t s_layout[] =
{ ACTION("List", UI_ACTION_LIST), {"Icon carousel", NULL, UI_PAGE_HOME, UI_ACTION_ICONS, false} };
static const ui_menu_item_t s_wallpaper[] =
{ ACTION("Profile", UI_ACTION_PHOTO1), ACTION("Photo", UI_ACTION_PHOTO2), ACTION("Profile wire", UI_ACTION_PHOTO3) };
static const ui_menu_item_t s_boot[] =
{ ACTION("On", UI_ACTION_INTRO_ON), ACTION("Off", UI_ACTION_INTRO_OFF) };
static const ui_menu_item_t s_reset[] =
{ ACTION("Cancel", UI_ACTION_BACK), ACTION("Restore", UI_ACTION_RESET) };
static const ui_menu_item_t s_help[] =
{ OPEN("Controls", UI_PAGE_CONTROLS), OPEN("Firmware", UI_PAGE_VERSION), OPEN("About", UI_PAGE_ABOUT), OPEN("Flash probe", UI_PAGE_FLASH), OPEN("Storage", UI_PAGE_STORAGE) };
static const char * const s_controls[] =
{ "Up/Down: select", "Right/OK: enter", "Left: back", "Hold OK: home", "Hold Up/Down:", "repeat selection" };
static const char * const s_version[] =
{ "Firmware 0.3.0-dev", "RA6M5 / FSP 6.6", "HID mouse + littlefs", "Settings in RAM", "CDC/SD: not ready" };

#define MENU(id, title, items) {id, title, items, (uint8_t)(sizeof(items)/sizeof(items[0])), NULL, 0U}
static const ui_page_t s_pages[UI_PAGE_COUNT] =
{
    MENU(UI_PAGE_HOME, "Pocket Console", s_home), MENU(UI_PAGE_USB, "USB Functions", s_usb),
    MENU(UI_PAGE_CDC, "CDC Serial", s_cdc), MENU(UI_PAGE_HID, "HID", s_hid), MENU(UI_PAGE_SD, "SD Reader", s_sd),
    MENU(UI_PAGE_SETTINGS, "Settings", s_settings), MENU(UI_PAGE_LAYOUT, "Menu style", s_layout),
    MENU(UI_PAGE_WALLPAPER, "Wallpaper", s_wallpaper), MENU(UI_PAGE_BOOT, "Boot intro", s_boot),
    MENU(UI_PAGE_RESET, "Restore?", s_reset), MENU(UI_PAGE_HELP, "Help", s_help),
    {UI_PAGE_CONTROLS, "Controls", NULL, 0U, s_controls, 6U},
    {UI_PAGE_VERSION, "Firmware", NULL, 0U, s_version, 5U},
    {UI_PAGE_ABOUT, "About", NULL, 0U, NULL, 0U},
    {UI_PAGE_NOTICE, "Notice", NULL, 0U, NULL, 0U},
    {UI_PAGE_FLASH, "Flash probe", NULL, 0U, NULL, 0U},
    {UI_PAGE_STORAGE, "Storage", NULL, 0U, NULL, 0U},
    {UI_PAGE_HID_STATUS, "USB HID status", NULL, 0U, NULL, 0U},
    {UI_PAGE_HID_MOUSE, "Mouse control", NULL, 0U, NULL, 0U}
};

const ui_page_t * ui_page_get(ui_page_id_t id)
{
    return ((uint32_t) id < UI_PAGE_COUNT) ? &s_pages[id] : NULL;
}
