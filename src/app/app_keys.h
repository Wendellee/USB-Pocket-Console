#ifndef APP_KEYS_H_
#define APP_KEYS_H_

#include "bsp_api.h"
#include "components/button/button.h"

typedef struct
{
    uint32_t presses;
    uint32_t releases;
    uint32_t clicks;
    uint32_t long_presses;
    uint32_t repeats;
    uint32_t queue_overflows;
    uint32_t irq_edges;
    button_state_t center_state;
    button_state_t states[5];
    uint32_t key_presses[5];
    fsp_err_t status;
} app_keys_stats_t;

fsp_err_t app_keys_init(void);
bool app_keys_get_event(button_event_t * event);
uint32_t app_keys_now_ms(void);
void app_keys_get_stats(app_keys_stats_t * stats);

#endif /* APP_KEYS_H_ */
