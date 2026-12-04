/* Run the real animation and LCD text renderer against an emulated LCD RAM. */
#include "app/demos/splash_demo.h"
#include "ui/gfx/gfx_text.h"
#include "app/app_ui.h"
#include "board/keys/key_port.h"
#include "ui/widgets/ui_menu.h"
#include "app/demos/lcd_demo.h"
#include "app/demos/flash_demo.h"
#include "app/demos/flash_write_demo.h"
#include "app/app_storage.h"
#include "app/app_hid.h"
#include "components/lcd/st7735P3.h"
#include <stddef.h>

#define CHECK(expr) do { if (!(expr)) { return (uint32_t) __LINE__; } } while (0)

uint8_t test_frame[128U * 150U * 2U];
uint32_t test_finished_ms;
static uint16_t s_x, s_y, s_width, s_height;
static uint32_t s_written;
static bool s_fail;

uint32_t ui_tests_run(void);
uint8_t home_frame[128U * 150U * 2U];
uint8_t settings_frame[128U * 150U * 2U];
void * memset(void * dest, int value, size_t count);
void * memcpy(void * dest, const void * source, size_t count);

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

fsp_err_t st7735_set_window(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
    if (s_fail) { s_fail = false; return FSP_ERR_WRITE_FAILED; }
    if ((width == 0U) || (height == 0U) || (x + width > 128U) || (y + height > 150U))
    { return FSP_ERR_INVALID_ARGUMENT; }
    s_x = x; s_y = y; s_width = width; s_height = height; s_written = 0U;
    return FSP_SUCCESS;
}

fsp_err_t st7735_write_command(uint8_t command)
{
    return command == ST7735_CMD_RAMWR ? FSP_SUCCESS : FSP_ERR_INVALID_ARGUMENT;
}

fsp_err_t st7735_write_data(const uint8_t * data, uint32_t length)
{
    if ((length & 1U) != 0U) { return FSP_ERR_INVALID_SIZE; }
    for (uint32_t i = 0U; i < length; i += 2U)
    {
        if (s_written >= (uint32_t) s_width * s_height) { return FSP_ERR_OVERFLOW; }
        uint32_t x = s_x + s_written % s_width;
        uint32_t y = s_y + s_written / s_width;
        uint32_t target = (y * 128U + x) * 2U;
        test_frame[target] = data[i]; test_frame[target + 1U] = data[i + 1U];
        ++s_written;
    }
    return FSP_SUCCESS;
}

fsp_err_t st7735_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
    fsp_err_t err = st7735_set_window(x, y, width, height);
    if (err != FSP_SUCCESS) { return err; }
    for (uint32_t row = y; row < (uint32_t) y + height; ++row)
    {
        for (uint32_t column = x; column < (uint32_t) x + width; ++column)
        {
            uint32_t target = (row * 128U + column) * 2U;
            test_frame[target] = (uint8_t) (color >> 8);
            test_frame[target + 1U] = (uint8_t) color;
        }
    }
    return FSP_SUCCESS;
}


static flash_write_result_t s_write_result;
static app_storage_status_t s_storage_status = {.operation="Not mounted"};
static app_hid_status_t s_hid_status;
const app_hid_status_t * app_hid_status(void) { return &s_hid_status; }
bool app_hid_handle_event(const button_event_t * e) { (void)e; return false; }
bool app_hid_set_enabled(bool enabled) { s_hid_status.enabled=enabled; return true; }
bool app_hid_test_move(void) { return true; }
bool app_hid_command(int key) { (void)key; return false; }
fsp_err_t app_hid_draw(bool controls) { (void)controls; return FSP_SUCCESS; }
const app_storage_status_t * app_storage_status(void) { return &s_storage_status; }
bool app_storage_command(int key, uint32_t now) { (void)key; (void)now; return false; }
fsp_err_t app_storage_draw(void) { return FSP_SUCCESS; }
const flash_write_result_t * flash_write_result(void) { return &s_write_result; }
bool flash_write_active(void) { return false; }
const char * flash_write_stage_name(void) { return "Not run"; }
void flash_write_start(uint32_t now) { (void)now; }
void flash_write_start_nonvolatile(uint32_t now) { (void)now; }
void flash_write_update(uint32_t now) { (void)now; }
void debug_port_printf(const char * format, ...) { (void)format; }
int debug_port_get_key(void) { return -1; }
fsp_err_t w25q64_init(void) { return FSP_SUCCESS; }
fsp_err_t w25q64_check_write_enable(uint8_t * before, uint8_t * enabled, uint8_t * disabled)
{ *before=0x9CU; *enabled=0x9EU; *disabled=0x9CU; return FSP_SUCCESS; }
fsp_err_t w25q64_read_info(w25q64_info_t * info)
{ *info=(w25q64_info_t){.jedec={0xEFU,0x40U,0x17U}, .expected_id=true, .sr2=2U, .quad_enabled=true}; return FSP_SUCCESS; }
size_t strlen(const char * text) { size_t n = 0U; while (text[n]) { ++n; } return n; }
fsp_err_t lcd_demo_run(void) { return st7735_fill_rect(0, 0, 128, 150, 0xF800); }
fsp_err_t lcd_demo_show_profile(void) { return st7735_fill_rect(0, 0, 128, 150, 0x001F); }
fsp_err_t lcd_demo_show_photo(void) { return st7735_fill_rect(0, 0, 128, 150, 0x07E0); }
fsp_err_t lcd_demo_show_profile_wire(void) { return st7735_fill_rect(0, 0, 128, 150, 0xFFFF); }
static fsp_err_t send(uint8_t id, button_event_type_t type)
{
    button_event_t event = {.id = id, .type = type};
    fsp_err_t err = app_ui_handle_event(&event, 0U);
    return err == FSP_SUCCESS ? app_ui_update(0U) : err;
}
static bool equal(const uint8_t * a, const uint8_t * b, uint32_t n)
{ for (uint32_t i = 0U; i < n; ++i) { if (a[i] != b[i]) { return false; } } return true; }
uint32_t ui_tests_run(void)
{
    ui_manager_t m;
    ui_manager_init(&m, 1U, true);
    CHECK(ui_page_get(UI_PAGE_COUNT) == NULL);
    CHECK(!ui_manager_open(&m, UI_PAGE_COUNT));
    for (unsigned i=0; i<UI_RETURN_DEPTH; ++i) { CHECK(ui_manager_open(&m, UI_PAGE_HELP)); }
    CHECK(!ui_manager_open(&m, UI_PAGE_HELP));
    CHECK(ui_manager_input(&m, UI_INPUT_HOME) == UI_EFFECT_REDRAW && m.depth == 0U);
    CHECK(ui_manager_open(&m, UI_PAGE_SETTINGS));
    for (unsigned i=0; i<8; ++i) { (void)ui_manager_input(&m, UI_INPUT_DOWN); }
    CHECK(m.location.selected == 5U && m.location.first == 1U);
    CHECK(ui_manager_input(&m, UI_INPUT_ENTER) == UI_EFFECT_REDRAW && m.location.page == UI_PAGE_RESET);
    (void)ui_manager_input(&m, UI_INPUT_BACK);
    CHECK(m.location.selected == 5U && m.location.first == 1U);
    (void)ui_manager_input(&m, UI_INPUT_HOME);
    CHECK(ui_manager_open(&m, UI_PAGE_LAYOUT));
    (void)ui_manager_input(&m, UI_INPUT_DOWN);
    (void)ui_manager_input(&m, UI_INPUT_ENTER);
    CHECK(m.location.page == UI_PAGE_NOTICE && m.notice == UI_NOTICE_ICONS && m.settings.style == UI_MENU_LIST);
    (void)ui_manager_input(&m, UI_INPUT_HOME);
    CHECK(ui_manager_open(&m, UI_PAGE_BOOT));
    (void)ui_manager_input(&m, UI_INPUT_DOWN); (void)ui_manager_input(&m, UI_INPUT_ENTER);
    CHECK(!m.settings.intro_enabled);
    (void)ui_manager_input(&m, UI_INPUT_HOME);
    CHECK(ui_manager_open(&m, UI_PAGE_SETTINGS));
    for (unsigned i=0;i<3;++i) { (void)ui_manager_input(&m, UI_INPUT_DOWN); }
    (void)ui_manager_input(&m, UI_INPUT_ENTER);
    CHECK(m.notice == UI_NOTICE_INTRO_OFF);
    (void)ui_manager_input(&m, UI_INPUT_HOME);
    CHECK(ui_manager_open(&m, UI_PAGE_WALLPAPER));
    CHECK(ui_manager_input(&m, UI_INPUT_ENTER) == UI_EFFECT_WALLPAPER);
    (void)ui_manager_input(&m, UI_INPUT_UP); CHECK(m.settings.wallpaper == 3U);
    (void)ui_manager_input(&m, UI_INPUT_DOWN); CHECK(m.settings.wallpaper == 1U);
    (void)ui_manager_input(&m, UI_INPUT_BACK); CHECK(m.overlay == UI_OVERLAY_NONE);
    CHECK(ui_manager_open(&m, UI_PAGE_RESET));
    (void)ui_manager_input(&m, UI_INPUT_DOWN); (void)ui_manager_input(&m, UI_INPUT_ENTER);
    CHECK(m.settings.intro_enabled && m.settings.wallpaper == 1U && m.notice == UI_NOTICE_RESTORED);

    app_ui_init(); s_fail=true;
    CHECK(app_ui_update(0U) == FSP_ERR_WRITE_FAILED);
    CHECK(app_ui_update(0U) == FSP_SUCCESS);
    memcpy(home_frame, test_frame, sizeof(test_frame));
    CHECK(send(KEY_PORT_DOWN, BUTTON_EVENT_PRESS) == FSP_SUCCESS);
    CHECK(send(KEY_PORT_UP, BUTTON_EVENT_PRESS) == FSP_SUCCESS);
    CHECK(equal(home_frame, test_frame, sizeof(test_frame)));
    CHECK(send(KEY_PORT_DOWN, BUTTON_EVENT_PRESS) == FSP_SUCCESS);
    CHECK(send(KEY_PORT_CENTER, BUTTON_EVENT_PRESS) == FSP_SUCCESS);
    CHECK(app_ui_state()->location.page == UI_PAGE_HOME);
    CHECK(send(KEY_PORT_CENTER, BUTTON_EVENT_CLICK) == FSP_SUCCESS);
    CHECK(app_ui_state()->location.page == UI_PAGE_SETTINGS);
    memcpy(settings_frame, test_frame, sizeof(test_frame));
    CHECK(send(KEY_PORT_DOWN, BUTTON_EVENT_PRESS) == FSP_SUCCESS);
    CHECK(send(KEY_PORT_RIGHT, BUTTON_EVENT_PRESS) == FSP_SUCCESS);
    CHECK(app_ui_state()->location.page == UI_PAGE_WALLPAPER);
    CHECK(send(KEY_PORT_CENTER, BUTTON_EVENT_CLICK) == FSP_SUCCESS);
    CHECK(app_ui_state()->overlay == UI_OVERLAY_WALLPAPER);
    CHECK(send(KEY_PORT_DOWN, BUTTON_EVENT_REPEAT) == FSP_SUCCESS);
    CHECK(app_ui_state()->settings.wallpaper == 2U && test_frame[0] == 0x07U);
    CHECK(send(KEY_PORT_LEFT, BUTTON_EVENT_PRESS) == FSP_SUCCESS);
    CHECK(app_ui_state()->overlay == UI_OVERLAY_NONE && test_frame[0] == 0U);
    CHECK(send(KEY_PORT_CENTER, BUTTON_EVENT_LONG_PRESS) == FSP_SUCCESS);
    CHECK(equal(home_frame, test_frame, sizeof(test_frame)));
    /* Every page and last scrolling row must render inside the LCD bounds. */
    for (unsigned page=0; page<UI_PAGE_COUNT; ++page)
    {
        app_ui_init();
        ui_manager_t * state = (ui_manager_t *)app_ui_state();
        CHECK(ui_manager_open(state, (ui_page_id_t)page));
        for (unsigned i=0;i<8;++i) { (void)ui_manager_input(state,UI_INPUT_DOWN); }
        CHECK(app_ui_update(0U) == FSP_SUCCESS);
    }
    app_ui_init();
    CHECK(ui_manager_open((ui_manager_t *)app_ui_state(),UI_PAGE_SETTINGS));
    for (unsigned i=0;i<3;++i) { CHECK(send(KEY_PORT_DOWN,BUTTON_EVENT_PRESS) == FSP_SUCCESS); }
    CHECK(send(KEY_PORT_CENTER,BUTTON_EVENT_CLICK) == FSP_SUCCESS);
    CHECK(app_ui_update(6000U) == FSP_SUCCESS);
    CHECK(send(KEY_PORT_LEFT,BUTTON_EVENT_PRESS) == FSP_SUCCESS);
    CHECK(app_ui_state()->location.page == UI_PAGE_SETTINGS);
    app_ui_init();
    CHECK(ui_manager_open((ui_manager_t *)app_ui_state(),UI_PAGE_HID));
    CHECK(send(KEY_PORT_CENTER,BUTTON_EVENT_CLICK)==FSP_SUCCESS);
    CHECK(app_ui_state()->location.page==UI_PAGE_HID_MOUSE && app_hid_status()->enabled);
    CHECK(send(KEY_PORT_CENTER,BUTTON_EVENT_LONG_PRESS)==FSP_SUCCESS);
    CHECK(app_ui_state()->location.page==UI_PAGE_HOME && !app_hid_status()->enabled);
    return 0U;
}
