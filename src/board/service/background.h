#ifndef POCKET_BACKGROUND_H_
#define POCKET_BACKGROUND_H_
typedef void (*background_service_t)(void);
/* Main context only. The registered service must NOT call LCD, Flash or UI:
 * it runs inside those drivers' cooperative wait points. No allocation. */
void background_service_set(background_service_t service);
void background_service_poll(void);
#endif
