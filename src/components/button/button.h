#ifndef BUTTON_H_
#define BUTTON_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    BUTTON_RELEASED,
    BUTTON_DEBOUNCE_PRESS,
    BUTTON_PRESSED,
    BUTTON_DEBOUNCE_RELEASE
} button_state_t;

typedef enum
{
    BUTTON_EVENT_PRESS,
    BUTTON_EVENT_RELEASE,
    BUTTON_EVENT_CLICK,
    BUTTON_EVENT_LONG_PRESS,
    BUTTON_EVENT_REPEAT
} button_event_type_t;

typedef struct
{
    uint8_t id;
    button_event_type_t type;
    uint32_t timestamp_ms;
} button_event_t;

/* Return false on read failure; report logical pressed=true independently of
 * the physical active level. Event callbacks must be short and nonblocking.
 */
typedef bool (*button_read_fn_t)(const void * context, bool * pressed);
typedef void (*button_event_fn_t)(void * context, const button_event_t * event);

/* Immutable configuration. The caller owns this structure for the full life
 * of the object. 0 disables long press/repeat. Time intervals must be <2^31 ms.
 */
typedef struct
{
    uint8_t id;
    uint16_t debounce_ms;
    uint16_t long_press_ms;
    uint16_t repeat_delay_ms;
    uint16_t repeat_ms;
    button_read_fn_t read_pressed;
    const void * read_context;
    button_event_fn_t on_event;
    void * event_context;
} button_config_t;

/* Mutable runtime object; only one execution context may process an object.
 * Do not modify these fields from the main loop while its ISR is processing.
 */
typedef struct
{
    const button_config_t * config;
    button_state_t state;
    uint32_t changed_at_ms;
    uint32_t pressed_at_ms;
    uint32_t repeated_at_ms;
    bool stable_pressed;
    bool raw_pressed;
    bool long_reported;
    bool repeat_started;
    bool initialized;
} button_t;

bool button_init(button_t * button, const button_config_t * config, uint32_t now_ms);
bool button_process(button_t * button, uint32_t now_ms);
bool button_needs_service(const button_t * button);

#endif /* BUTTON_H_ */
