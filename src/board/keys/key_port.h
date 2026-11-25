#ifndef KEY_PORT_H_
#define KEY_PORT_H_

#include "bsp_api.h"
#include "r_icu.h"

typedef enum
{
    KEY_PORT_UP,
    KEY_PORT_DOWN,
    KEY_PORT_LEFT,
    KEY_PORT_RIGHT,
    KEY_PORT_CENTER,
    KEY_PORT_COUNT
} key_port_id_t;

/* Called every 5 ms in SysTick ISR, never draw/wait here. irq_mask contains
 * the latched falling-edge notifications (1U << key_port_id_t).
 */
typedef void (*key_port_service_fn_t)(uint32_t now_ms, uint32_t irq_mask);

/* Owns SysTick in this bare-metal/no-RTOS build; refuses an already active
 * SysTick. Five external IRQs: up15, down10, left11, right4, center14.
 * GPIO must already be opened by WarmStart. Do not separately open g_* IRQs.
 */
fsp_err_t key_port_init(key_port_service_fn_t service);
void key_port_deinit(void);
fsp_err_t key_port_read(key_port_id_t id, bool * pressed);
uint32_t key_port_now_ms(void);
uint32_t key_port_irq_count(void);
void key_port_irq_callback(external_irq_callback_args_t * p_args);
void SysTick_Handler(void);

#endif /* KEY_PORT_H_ */
