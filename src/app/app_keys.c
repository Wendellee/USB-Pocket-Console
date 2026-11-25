#include "app_keys.h"
#include "board/keys/key_port.h"
#include <stddef.h>

#define APP_KEYS_QUEUE_SIZE (16U)

typedef struct
{
    button_event_t events[APP_KEYS_QUEUE_SIZE];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
} app_keys_queue_t;

static button_t s_buttons[KEY_PORT_COUNT];
static app_keys_queue_t s_queue;
static app_keys_stats_t s_stats;
static bool s_initialized;
static const key_port_id_t s_ids[KEY_PORT_COUNT] =
{
    KEY_PORT_UP, KEY_PORT_DOWN, KEY_PORT_LEFT, KEY_PORT_RIGHT, KEY_PORT_CENTER
};

static bool app_keys_read(const void * context, bool * pressed)
{
    fsp_err_t err = key_port_read(*(const key_port_id_t *) context, pressed);
    if (err != FSP_SUCCESS)
    {
        s_stats.status = err;
    }
    return err == FSP_SUCCESS;
}

static void app_keys_emit(void * context, const button_event_t * event)
{
    app_keys_queue_t * queue = context;
    switch (event->type)
    {
        case BUTTON_EVENT_PRESS:
            ++s_stats.presses;
            if (event->id < KEY_PORT_COUNT) { ++s_stats.key_presses[event->id]; }
            break;
        case BUTTON_EVENT_RELEASE: ++s_stats.releases; break;
        case BUTTON_EVENT_CLICK: ++s_stats.clicks; break;
        case BUTTON_EVENT_LONG_PRESS: ++s_stats.long_presses; break;
        case BUTTON_EVENT_REPEAT: ++s_stats.repeats; break;
        default: break;
    }
    /* Short critical section: never leave a partly published event visible. */
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if (queue->count < APP_KEYS_QUEUE_SIZE)
    {
        queue->events[queue->head] = *event;
        queue->head = (uint8_t) ((queue->head + 1U) % APP_KEYS_QUEUE_SIZE);
        ++queue->count;
    }
    else
    {
        ++s_stats.queue_overflows; /* Drop newest, never corrupt older events. */
    }
    __set_PRIMASK(primask);
}

#define KEY_CONFIG(key, repeat_interval) \
    {.id = (key), .debounce_ms = 20U, .long_press_ms = 800U, \
     .repeat_delay_ms = 500U, .repeat_ms = (repeat_interval), \
     .read_pressed = app_keys_read, .read_context = &s_ids[key], \
     .on_event = app_keys_emit, .event_context = &s_queue}
static const button_config_t s_configs[KEY_PORT_COUNT] =
{
    KEY_CONFIG(KEY_PORT_UP, 120U), KEY_CONFIG(KEY_PORT_DOWN, 120U),
    KEY_CONFIG(KEY_PORT_LEFT, 0U), KEY_CONFIG(KEY_PORT_RIGHT, 0U), KEY_CONFIG(KEY_PORT_CENTER, 0U)
};
#undef KEY_CONFIG

static void app_keys_service(uint32_t now_ms, uint32_t irq_mask)
{
    if (s_stats.status != FSP_SUCCESS)
    {
        return;
    }
    for (uint32_t i = 0U; i < KEY_PORT_COUNT; ++i)
    {
        if (((irq_mask & (1UL << i)) != 0U) || button_needs_service(&s_buttons[i]))
        {
            (void) button_process(&s_buttons[i], now_ms);
            s_stats.states[i] = s_buttons[i].state;
        }
    }
    s_stats.center_state = s_buttons[KEY_PORT_CENTER].state;
}

fsp_err_t app_keys_init(void)
{
    if (s_initialized)
    {
        return FSP_ERR_ALREADY_OPEN;
    }
    s_queue = (app_keys_queue_t) {0};
    s_stats = (app_keys_stats_t) {0};
    for (uint32_t i = 0U; i < KEY_PORT_COUNT; ++i)
    {
        if (!button_init(&s_buttons[i], &s_configs[i], 0U))
        {
            return (s_stats.status == FSP_SUCCESS) ? FSP_ERR_INVALID_ARGUMENT : s_stats.status;
        }
    }
    fsp_err_t err = key_port_init(app_keys_service);
    if (err != FSP_SUCCESS)
    {
        s_stats.status = err;
    }
    s_initialized = (err == FSP_SUCCESS);
    return err;
}

bool app_keys_get_event(button_event_t * event)
{
    if (event == NULL)
    {
        return false;
    }
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    bool available = (s_queue.count != 0U);
    if (available)
    {
        *event = s_queue.events[s_queue.tail];
        s_queue.tail = (uint8_t) ((s_queue.tail + 1U) % APP_KEYS_QUEUE_SIZE);
        --s_queue.count;
    }
    __set_PRIMASK(primask);
    return available;
}

uint32_t app_keys_now_ms(void)
{
    return key_port_now_ms();
}

void app_keys_get_stats(app_keys_stats_t * stats)
{
    if (stats != NULL)
    {
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        *stats = s_stats;
        stats->irq_edges = key_port_irq_count();
        __set_PRIMASK(primask);
    }
}
