#include "splash_demo.h"
#include "ui/gfx/gfx_text.h"
#include "ui/gfx/fonts/ui_fonts.h"
#include "components/lcd/st7735P3.h"
#include "components/lcd/lcd_panel_config.h"

#define SPLASH_TITLE_BASELINE   (68)
#define SPLASH_BACKGROUND       (0x0000U)
#define SPLASH_TITLE_COLOR      (0xFFFFU)
#define SPLASH_SUBTITLE_COLOR   (0xFFFFU)
#define SPLASH_REVEAL_STEP_MS   (35U)
#define SPLASH_BOUNCE_STEP_MS   (45U)
#define SPLASH_HOLD_MS          (1800U)

static const char s_title[] = "Wendell";
static const char s_subtitle[] = "USB Pocket Console";
/* Rise from below, overshoot target y=93, then settle with one small bounce. */
static const int16_t s_subtitle_baselines[] =
{
    160, 152, 142, 130, 118, 108, 100, 94, 90, 87, 88, 90, 92, 93
};

typedef enum {SPLASH_REVEAL, SPLASH_PAUSE, SPLASH_BOUNCE, SPLASH_HOLD, SPLASH_DONE} splash_state_t;
typedef struct
{
    splash_state_t state;
    uint32_t last_ms;
    ui_text_bounds_t title;
    ui_text_bounds_t subtitle;
    int16_t title_x;
    int16_t subtitle_x;
    uint16_t visible;
    uint8_t bounce_frame;
} splash_t;

static splash_t s_splash;

fsp_err_t splash_demo_start(uint32_t now_ms)
{
    s_splash = (splash_t) {.state = SPLASH_REVEAL, .last_ms = now_ms};
    if (!ui_text_measure(ui_font_28(), s_title, &s_splash.title) ||
        !ui_text_measure(ui_font_12(), s_subtitle, &s_splash.subtitle))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }
    int32_t title_width = s_splash.title.right - s_splash.title.left;
    int32_t subtitle_width = s_splash.subtitle.right - s_splash.subtitle.left;
    if ((title_width > (int32_t) LCD_PANEL_WIDTH) || (subtitle_width > (int32_t) LCD_PANEL_WIDTH))
    {
        return FSP_ERR_INVALID_SIZE;
    }
    s_splash.title_x = (int16_t) (((int32_t) LCD_PANEL_WIDTH - title_width) / 2 - s_splash.title.left);
    s_splash.subtitle_x = (int16_t) (((int32_t) LCD_PANEL_WIDTH - subtitle_width) / 2 - s_splash.subtitle.left);
    return st7735_fill_rect(0U, 0U, LCD_PANEL_WIDTH, LCD_PANEL_HEIGHT, SPLASH_BACKGROUND);
}

bool splash_demo_finished(void)
{
    return s_splash.state == SPLASH_DONE;
}

fsp_err_t splash_demo_update(uint32_t now_ms)
{
    uint32_t elapsed = now_ms - s_splash.last_ms;
    if (s_splash.state == SPLASH_REVEAL)
    {
        if (elapsed < SPLASH_REVEAL_STEP_MS) { return FSP_SUCCESS; }
        uint16_t total = (uint16_t) (s_splash.title.right - s_splash.title.left);
        uint16_t count = (uint16_t) (total - s_splash.visible);
        if (count > 2U) { count = 2U; }
        fsp_err_t err = gfx_text_draw_region(ui_font_28(), s_title,
            s_splash.title_x, SPLASH_TITLE_BASELINE,
            (int16_t) (s_splash.title_x + s_splash.title.left + s_splash.visible),
            (int16_t) (SPLASH_TITLE_BASELINE + s_splash.title.top), count,
            (uint16_t) (s_splash.title.bottom - s_splash.title.top),
            SPLASH_TITLE_COLOR, SPLASH_BACKGROUND);
        if (err != FSP_SUCCESS) { return err; }
        s_splash.visible = (uint16_t) (s_splash.visible + count);
        s_splash.last_ms = now_ms;
        if (s_splash.visible == total) { s_splash.state = SPLASH_PAUSE; }
    }
    else if (s_splash.state == SPLASH_PAUSE)
    {
        if (elapsed >= 250U)
        {
            s_splash.state = SPLASH_BOUNCE;
            s_splash.last_ms = now_ms;
        }
    }
    else if (s_splash.state == SPLASH_BOUNCE)
    {
        if (elapsed < SPLASH_BOUNCE_STEP_MS) { return FSP_SUCCESS; }
        int16_t old_y = s_subtitle_baselines[s_splash.bounce_frame];
        ++s_splash.bounce_frame;
        int16_t new_y = s_subtitle_baselines[s_splash.bounce_frame];
        int16_t top = (int16_t) ((old_y < new_y ? old_y : new_y) + s_splash.subtitle.top);
        int16_t bottom = (int16_t) ((old_y > new_y ? old_y : new_y) + s_splash.subtitle.bottom);
        fsp_err_t err = gfx_text_draw_region(ui_font_12(), s_subtitle,
            s_splash.subtitle_x, new_y,
            (int16_t) (s_splash.subtitle_x + s_splash.subtitle.left), top,
            (uint16_t) (s_splash.subtitle.right - s_splash.subtitle.left), (uint16_t) (bottom - top),
            SPLASH_SUBTITLE_COLOR, SPLASH_BACKGROUND);
        if (err != FSP_SUCCESS) { return err; }
        s_splash.last_ms = now_ms;
        if (s_splash.bounce_frame == (sizeof(s_subtitle_baselines) / sizeof(s_subtitle_baselines[0]) - 1U))
        {
            s_splash.state = SPLASH_HOLD;
        }
    }
    else if ((s_splash.state == SPLASH_HOLD) && (elapsed >= SPLASH_HOLD_MS))
    {
        s_splash.state = SPLASH_DONE;
    }
    return FSP_SUCCESS;
}
