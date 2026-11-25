#ifndef UI_MENU_H_
#define UI_MENU_H_
#include "bsp_api.h"
#include "ui/core/ui_manager.h"
fsp_err_t ui_menu_draw_row(const ui_manager_t * manager, uint8_t index);
fsp_err_t ui_menu_draw_header(const ui_manager_t * manager);
fsp_err_t ui_menu_draw_footer(void);
#endif
