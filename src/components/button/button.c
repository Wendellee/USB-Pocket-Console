#include "button.h"
#include <stddef.h>

static void button_emit(button_t * button, button_event_type_t type, uint32_t now_ms)
{
    button_event_t event = {button->config->id, type, now_ms};
    button->config->on_event(button->config->event_context, &event);
}

bool button_init(button_t * button, const button_config_t * config, uint32_t now_ms)
{
    if ((button == NULL) || (config == NULL))
    {
        return false;
    }
    *button = (button_t) {0};
    if ((config->read_pressed == NULL) || (config->on_event == NULL) || (config->debounce_ms == 0U))
    {
        return false;
    }
    bool pressed;
    if (!config->read_pressed(config->read_context, &pressed))
    {
        return false;
    }
    button->config = config;
    button->raw_pressed = pressed;
    button->changed_at_ms = now_ms;
    button->state = pressed ? BUTTON_DEBOUNCE_PRESS : BUTTON_RELEASED;
    button->initialized = true;
    return true;
}

bool button_needs_service(const button_t * button)
{
    return (button != NULL) && button->initialized &&
           (button->stable_pressed || button->raw_pressed);
}

bool button_process(button_t * button, uint32_t now_ms)
{
    if ((button == NULL) || !button->initialized)
    {
        return false;
    }
    bool pressed;
    if (!button->config->read_pressed(button->config->read_context, &pressed))
    {
        return false; /* A failed read must never be interpreted as a release. */
    }
    if (pressed != button->raw_pressed)
    {
        button->raw_pressed = pressed;
        button->changed_at_ms = now_ms;
    }
    if ((pressed != button->stable_pressed) &&
        ((uint32_t) (now_ms - button->changed_at_ms) >= button->config->debounce_ms))
    {
        button->stable_pressed = pressed;
        if (pressed)
        {
            button->pressed_at_ms = now_ms;
            button->long_reported = false;
            button->repeat_started = false;
            button_emit(button, BUTTON_EVENT_PRESS, now_ms);
        }
        else
        {
            button_emit(button, BUTTON_EVENT_RELEASE, now_ms);
            if (!button->long_reported)
            {
                button_emit(button, BUTTON_EVENT_CLICK, now_ms);
            }
        }
    }

    if (button->stable_pressed && pressed)
    {
        uint32_t held_ms = now_ms - button->pressed_at_ms;
        if (!button->long_reported && (button->config->long_press_ms != 0U) &&
            (held_ms >= button->config->long_press_ms))
        {
            button->long_reported = true;
            button_emit(button, BUTTON_EVENT_LONG_PRESS, now_ms);
        }
        if ((button->config->repeat_ms != 0U) && (held_ms >= button->config->repeat_delay_ms) &&
            (!button->repeat_started ||
             ((uint32_t) (now_ms - button->repeated_at_ms) >= button->config->repeat_ms)))
        {
            /* At most one repeat per service call: never flood on a delayed tick. */
            button->repeat_started = true;
            button->repeated_at_ms = now_ms;
            button_emit(button, BUTTON_EVENT_REPEAT, now_ms);
        }
    }
    if (button->stable_pressed)
    {
        button->state = pressed ? BUTTON_PRESSED : BUTTON_DEBOUNCE_RELEASE;
    }
    else
    {
        button->state = pressed ? BUTTON_DEBOUNCE_PRESS : BUTTON_RELEASED;
    }
    return true;
}
