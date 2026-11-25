#ifndef KEY_DEMO_H_
#define KEY_DEMO_H_

#include "bsp_api.h"
#include "components/button/button.h"

/* Call after the initial LCD demo. All functions run in the main loop only.
 * Click Center: cycle 3 wallpapers. Hold >=800ms: toggle test/wallpaper.
 * LED2 follows debounced PRESS/RELEASE. Long press never also causes CLICK.
 */
void key_demo_init(void);
fsp_err_t key_demo_handle_event(const button_event_t * event);
fsp_err_t key_demo_update(uint32_t now_ms);

#endif /* KEY_DEMO_H_ */
