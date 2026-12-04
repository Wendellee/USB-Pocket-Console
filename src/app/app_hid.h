#ifndef APP_HID_H_
#define APP_HID_H_
#include "bsp_api.h"
#include "components/button/button.h"
typedef enum { APP_HID_OFFLINE, APP_HID_CONFIGURED, APP_HID_SUSPENDED, APP_HID_ERROR } app_hid_link_t;
typedef struct
{
    app_hid_link_t link;
    bool enabled, tx_pending;
    fsp_err_t last_error;
    uint32_t revision, requests, stalls, submitted, completed, queue_overflows;
} app_hid_status_t;
fsp_err_t app_hid_init(void);
void app_hid_update(uint32_t now_ms);
bool app_hid_set_enabled(bool enabled);
bool app_hid_handle_event(const button_event_t * event);
bool app_hid_command(int key);
bool app_hid_test_move(void);
const app_hid_status_t * app_hid_status(void);
fsp_err_t app_hid_draw(bool controls);
#endif
