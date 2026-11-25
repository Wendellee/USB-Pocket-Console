#ifndef SPLASH_DEMO_H_
#define SPLASH_DEMO_H_

#include "bsp_api.h"

#define SPLASH_DEMO_ENABLED (1U)

/* Nonblocking timeline. Each update sends only the changed LCD rectangle.
 * All functions run from the main loop. Completion includes a final hold.
 */
fsp_err_t splash_demo_start(uint32_t now_ms);
fsp_err_t splash_demo_update(uint32_t now_ms);
bool splash_demo_finished(void);

#endif /* SPLASH_DEMO_H_ */
