#ifndef UI_MANAGER_H_
#define UI_MANAGER_H_

#include "ui_page.h"

#define UI_VISIBLE_ROWS (5U)
#define UI_RETURN_DEPTH (8U)

typedef enum {UI_INPUT_UP, UI_INPUT_DOWN, UI_INPUT_BACK, UI_INPUT_ENTER, UI_INPUT_HOME} ui_input_t;
typedef enum {UI_EFFECT_NONE, UI_EFFECT_REDRAW, UI_EFFECT_WALLPAPER, UI_EFFECT_TEST, UI_EFFECT_INTRO,
              UI_EFFECT_HID_START, UI_EFFECT_HID_TEST} ui_effect_t;
typedef enum {UI_OVERLAY_NONE, UI_OVERLAY_WALLPAPER, UI_OVERLAY_TEST} ui_overlay_t;
typedef enum {UI_NOTICE_NOT_READY, UI_NOTICE_ICONS, UI_NOTICE_RESTORED, UI_NOTICE_INTRO_OFF} ui_notice_t;
typedef enum {UI_MENU_LIST, UI_MENU_ICONS} ui_menu_style_t;

typedef struct
{
    ui_menu_style_t style;
    uint8_t wallpaper;
    bool intro_enabled;
} ui_settings_t;

typedef struct
{
    ui_page_id_t page;
    uint8_t selected;
    uint8_t first;
} ui_location_t;

typedef struct
{
    ui_location_t location;
    ui_location_t history[UI_RETURN_DEPTH];
    uint8_t depth;
    ui_overlay_t overlay;
    ui_notice_t notice;
    ui_settings_t settings;
    ui_settings_t defaults;
    uint32_t revision;
} ui_manager_t;

void ui_manager_init(ui_manager_t * manager, uint8_t wallpaper, bool intro_enabled);
bool ui_manager_open(ui_manager_t * manager, ui_page_id_t page);
ui_effect_t ui_manager_input(ui_manager_t * manager, ui_input_t input);
const char * ui_manager_item_value(const ui_manager_t * manager, uint8_t index);

#endif /* UI_MANAGER_H_ */
