/* Pure C tests: compile the actual button.c and run on an ARM emulator. */
#include "components/button/button.h"
#include <stddef.h>

#define CHECK(expr) do { if (!(expr)) { return (uint32_t) __LINE__; } } while (0)

typedef struct
{
    bool pressed;
    bool read_ok;
    button_event_t events[32];
    uint32_t count;
} fixture_t;

void * memset(void * dest, int value, size_t count);
void * memcpy(void * dest, const void * source, size_t count);
uint32_t button_tests_run(void);

void * memset(void * dest, int value, size_t count)
{
    unsigned char * p = dest;
    while (count-- != 0U) { *p++ = (unsigned char) value; }
    return dest;
}

void * memcpy(void * dest, const void * source, size_t count)
{
    unsigned char * p = dest;
    const unsigned char * q = source;
    while (count-- != 0U) { *p++ = *q++; }
    return dest;
}

static bool read_input(const void * context, bool * pressed)
{
    const fixture_t * fixture = context;
    *pressed = fixture->pressed;
    return fixture->read_ok;
}

static void record_event(void * context, const button_event_t * event)
{
    fixture_t * fixture = context;
    if (fixture->count < 32U) { fixture->events[fixture->count++] = *event; }
}

static button_config_t make_config(fixture_t * fixture)
{
    button_config_t config =
    {
        .id = 4U, .debounce_ms = 20U, .long_press_ms = 0U,
        .repeat_delay_ms = 100U, .repeat_ms = 0U,
        .read_pressed = read_input, .read_context = fixture,
        .on_event = record_event, .event_context = fixture
    };
    return config;
}

uint32_t button_tests_run(void)
{
    fixture_t f = {.read_ok = true};
    button_t b;
    button_config_t cfg = make_config(&f);

    /* Reject invalid objects, zero debounce and failed initialization reads. */
    CHECK(!button_init(NULL, &cfg, 0U));
    CHECK(!button_init(&b, NULL, 0U));
    CHECK(!button_process(NULL, 0U));
    CHECK(!button_needs_service(NULL));
    cfg.debounce_ms = 0U;
    CHECK(!button_init(&b, &cfg, 0U));
    cfg.debounce_ms = 20U;
    f.read_ok = false;
    CHECK(!button_init(&b, &cfg, 0U));
    f.read_ok = true;
    CHECK(button_init(&b, &cfg, 0U));
    CHECK(!button_needs_service(&b));

    /* Both press and release bouncing must produce exactly one click. */
    f.pressed = true; CHECK(button_process(&b, 1U));
    CHECK(b.state == BUTTON_DEBOUNCE_PRESS);
    f.pressed = false; CHECK(button_process(&b, 4U));
    f.pressed = true; CHECK(button_process(&b, 7U));
    CHECK(button_process(&b, 26U)); CHECK(f.count == 0U);
    CHECK(button_process(&b, 27U)); CHECK(f.count == 1U);
    CHECK(f.events[0].type == BUTTON_EVENT_PRESS);
    CHECK(b.state == BUTTON_PRESSED);
    CHECK(button_process(&b, 100U)); CHECK(f.count == 1U);
    f.pressed = false; CHECK(button_process(&b, 101U));
    CHECK(b.state == BUTTON_DEBOUNCE_RELEASE);
    f.pressed = true; CHECK(button_process(&b, 105U));
    f.pressed = false; CHECK(button_process(&b, 110U));
    CHECK(button_process(&b, 129U)); CHECK(f.count == 1U);
    CHECK(button_process(&b, 130U)); CHECK(f.count == 3U);
    CHECK(f.events[1].type == BUTTON_EVENT_RELEASE);
    CHECK(f.events[2].type == BUTTON_EVENT_CLICK);
    CHECK(b.state == BUTTON_RELEASED);
    CHECK(!button_needs_service(&b));

    /* Long press exactly at threshold, once only, with no trailing click. */
    f = (fixture_t) {.read_ok = true};
    cfg = make_config(&f); cfg.long_press_ms = 800U;
    CHECK(button_init(&b, &cfg, 0U));
    f.pressed = true; CHECK(button_process(&b, 5U));
    CHECK(button_process(&b, 25U));
    CHECK(button_process(&b, 824U)); CHECK(f.count == 1U);
    CHECK(button_process(&b, 825U)); CHECK(f.count == 2U);
    CHECK(f.events[1].type == BUTTON_EVENT_LONG_PRESS);
    CHECK(button_process(&b, 2000U)); CHECK(f.count == 2U);
    f.pressed = false; CHECK(button_process(&b, 2001U));
    CHECK(button_process(&b, 2021U)); CHECK(f.count == 3U);
    CHECK(f.events[2].type == BUTTON_EVENT_RELEASE);

    /* Already held at startup: debounce without needing a falling IRQ. */
    f = (fixture_t) {.read_ok = true, .pressed = true};
    cfg = make_config(&f);
    CHECK(button_init(&b, &cfg, 40U));
    CHECK(button_needs_service(&b));
    CHECK(button_process(&b, 59U)); CHECK(f.count == 0U);
    CHECK(button_process(&b, 60U)); CHECK(f.count == 1U);

    /* Millisecond counter wrapping must not change interval behavior. */
    f = (fixture_t) {.read_ok = true}; cfg = make_config(&f);
    CHECK(button_init(&b, &cfg, UINT32_MAX - 10U));
    f.pressed = true; CHECK(button_process(&b, UINT32_MAX - 5U));
    CHECK(button_process(&b, 13U)); CHECK(f.count == 0U);
    CHECK(button_process(&b, 14U)); CHECK(f.count == 1U);
    f.pressed = false; CHECK(button_process(&b, 15U));
    CHECK(button_process(&b, 35U)); CHECK(f.count == 3U);

    /* Optional repeat timing; a delayed service must not cause a burst. */
    f = (fixture_t) {.read_ok = true, .pressed = true};
    cfg = make_config(&f); cfg.repeat_ms = 50U;
    CHECK(button_init(&b, &cfg, 0U));
    CHECK(button_process(&b, 20U));
    CHECK(button_process(&b, 119U)); CHECK(f.count == 1U);
    CHECK(button_process(&b, 120U)); CHECK(f.count == 2U);
    CHECK(button_process(&b, 169U)); CHECK(f.count == 2U);
    CHECK(button_process(&b, 170U)); CHECK(f.count == 3U);
    CHECK(button_process(&b, 1000U)); CHECK(f.count == 4U);
    CHECK(f.events[3].type == BUTTON_EVENT_REPEAT);

    /* Read failure while pressed must not synthesize release/click. */
    f.read_ok = false;
    CHECK(!button_process(&b, 2000U));
    CHECK(f.count == 4U); CHECK(b.stable_pressed);

    /* Distinct objects retain independent state and event IDs. */
    fixture_t other = {.read_ok = true};
    button_config_t other_cfg = make_config(&other); other_cfg.id = 1U;
    button_t other_button;
    CHECK(button_init(&other_button, &other_cfg, 0U));
    other.pressed = true; CHECK(button_process(&other_button, 1U));
    CHECK(button_process(&other_button, 21U));
    CHECK(other.count == 1U); CHECK(other.events[0].id == 1U);
    CHECK(f.count == 4U); CHECK(b.config->id == 4U);
    return 0U;
}
