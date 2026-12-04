#ifndef UI_PAGE_H_
#define UI_PAGE_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    UI_PAGE_HOME, UI_PAGE_USB, UI_PAGE_CDC, UI_PAGE_HID, UI_PAGE_SD,
    UI_PAGE_SETTINGS, UI_PAGE_LAYOUT, UI_PAGE_WALLPAPER, UI_PAGE_BOOT,
    UI_PAGE_RESET, UI_PAGE_HELP, UI_PAGE_CONTROLS, UI_PAGE_VERSION,
    UI_PAGE_ABOUT, UI_PAGE_NOTICE, UI_PAGE_FLASH, UI_PAGE_STORAGE,
    UI_PAGE_HID_STATUS, UI_PAGE_HID_MOUSE, UI_PAGE_COUNT
} ui_page_id_t;

typedef enum
{
    UI_ACTION_OPEN, UI_ACTION_NOT_READY, UI_ACTION_LIST, UI_ACTION_ICONS,
    UI_ACTION_PHOTO1, UI_ACTION_PHOTO2, UI_ACTION_PHOTO3,
    UI_ACTION_INTRO_ON, UI_ACTION_INTRO_OFF, UI_ACTION_PREVIEW_INTRO,
    UI_ACTION_TEST, UI_ACTION_BACK, UI_ACTION_RESET, UI_ACTION_HID_START, UI_ACTION_HID_TEST
} ui_action_t;

typedef struct
{
    const char * label;
    const void * icon; /* Reserved: a future bitmap/icon renderer can use it. */
    ui_page_id_t target;
    ui_action_t action;
    bool enabled;
} ui_menu_item_t;

typedef struct
{
    ui_page_id_t id;
    const char * title;
    const ui_menu_item_t * items;
    uint8_t count;
    const char * const * lines;
    uint8_t line_count;
} ui_page_t;

const ui_page_t * ui_page_get(ui_page_id_t id);

#endif /* UI_PAGE_H_ */
