#ifndef APP_UI_H_
#define APP_UI_H_
#include "bsp_api.h"
#include "components/button/button.h"
#include "ui/core/ui_manager.h"
void app_ui_init(void);
fsp_err_t app_ui_handle_event(const button_event_t * event, uint32_t now_ms);
fsp_err_t app_ui_update(uint32_t now_ms);
const ui_manager_t * app_ui_state(void);
#endif
