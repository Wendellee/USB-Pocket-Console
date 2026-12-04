#include "app_hid.h"
#include "components/usb_hid/hid_mouse.h"
#include "components/usb_hid/usb_identity.h"
#include "board/usb/usb_port.h"
#include "board/keys/key_port.h"
#include "board/debug/debug_port.h"
#include "ui/widgets/ui_label.h"
#include "ui/gfx/fonts/ui_fonts.h"

#define REPORT_QUEUE_DEPTH (8U)
#define FIRST_REPORT_TIMEOUT_MS (10000U)
#define ACTIVE_REPORT_TIMEOUT_MS (1000U)
static app_hid_status_t s_status;
static hid_mouse_t s_mouse;
static uint8_t s_reports[REPORT_QUEUE_DEPTH][3];
static uint8_t s_head, s_count, s_directions;
static bool s_open, s_had_configuration, s_report_completed_on_link;
static uint32_t s_last_move, s_last_tx, s_tx_started, s_now;

const app_hid_status_t * app_hid_status(void) { return &s_status; }
static void neutral_queue(void)
{
    /* Preserve any in-flight buffer, but supersede queued motion with release.
     * A release is mandatory when leaving mouse mode or recovering a link. */
    s_head = 0U; s_count = 1U; hid_mouse_encode(s_reports[0], 0U, 0, 0);
}
static bool enqueue(uint8_t buttons, int x, int y)
{
    if (s_count >= REPORT_QUEUE_DEPTH)
    {
        ++s_status.queue_overflows; neutral_queue();
        debug_port_printf("[HID] Queue overflow; motion dropped, release retained.\r\n"); return false;
    }
    uint8_t tail = (uint8_t)((s_head + s_count) % REPORT_QUEUE_DEPTH);
    hid_mouse_encode(s_reports[tail], buttons, x, y); ++s_count; return true;
}
static void disarm(void)
{ s_status.enabled = false; s_directions = 0U; neutral_queue(); ++s_status.revision; }
static void failure(fsp_err_t err)
{
    s_status.last_error = err; s_status.link = APP_HID_ERROR; s_status.tx_pending = false; disarm();
    s_had_configuration = false;
    debug_port_printf("[HID] Error=%u; mouse disarmed. Check cable/RTT, reconnect to re-enumerate.\r\n", (unsigned)err);
}
fsp_err_t app_hid_init(void)
{
    if (s_open) { return FSP_SUCCESS; }
    hid_mouse_reset(&s_mouse);
    if (!hid_descriptors_init()) { failure(FSP_ERR_INVALID_ARGUMENT); return s_status.last_error; }
    const hid_descriptor_set_t * d = hid_descriptors();
    usb_port_descriptors_t port = {d->device, d->configuration, d->strings, d->string_count};
    fsp_err_t err = usb_port_open(&port);
    if (err == FSP_SUCCESS) { err = usb_port_fresh_connect(); }
    s_open = err == FSP_SUCCESS; s_status.last_error = err; ++s_status.revision;
    if (s_open) { s_status.link = APP_HID_OFFLINE; }
    debug_port_printf("[HID] Open=%u; USBFS0, USBCLK 48MHz, full-speed; VID:PID=%04X:%04X\r\n",
        (unsigned)err, (unsigned)POCKET_USB_VID, (unsigned)POCKET_USB_PID);
    debug_port_printf("[HID] Build: reference-rework-1; FSP6.6 bare-metal, BC attach, fresh-connect.\r\n");
    debug_port_printf("[HID] %s / %s / %s\r\n", POCKET_USB_MANUFACTURER, POCKET_USB_PRODUCT, POCKET_USB_SERIAL);
    debug_port_printf("[HID] 1209:0001 is shared PRIVATE TEST ONLY. Not for distributed/sold hardware.\r\n");
    debug_port_printf("[HID] h:status; j:test move right. UI: USB Functions > HID > Start mouse.\r\n");
    if (err != FSP_SUCCESS) { failure(err); }
    return err;
}
bool app_hid_set_enabled(bool enabled)
{
    if (enabled && s_status.link != APP_HID_CONFIGURED) { return false; }
    if (s_status.enabled != enabled)
    {
        disarm(); s_status.enabled = enabled; s_last_move = s_now;
        debug_port_printf("[HID] Mouse mode %s.\r\n", enabled ? "ON" : "OFF");
    }
    return true;
}
bool app_hid_test_move(void)
{
    if (s_status.link != APP_HID_CONFIGURED) { debug_port_printf("[HID] Not configured; connect USB-Device first.\r\n"); return false; }
    return enqueue(0U, 24, 0);
}
bool app_hid_handle_event(const button_event_t * e)
{
    if (!s_status.enabled) { return false; }
    if (e->id == KEY_PORT_CENTER)
    {
        if (e->type == BUTTON_EVENT_LONG_PRESS)
        { (void)app_hid_set_enabled(false); return false; /* Existing UI long-OK action returns home. */ }
        if (e->type == BUTTON_EVENT_CLICK)
        {
            /* Separate reports preserve click edges even when the main loop
             * consumes PRESS/RELEASE together after an LCD/Flash operation. */
            if (s_count > REPORT_QUEUE_DEPTH - 2U) { ++s_status.queue_overflows; neutral_queue(); }
            else { (void)enqueue(1U, 0, 0); (void)enqueue(0U, 0, 0); }
        }
        return true;
    }
    uint8_t bit;
    switch (e->id)
    {
        case KEY_PORT_UP: bit = 1U; break; case KEY_PORT_DOWN: bit = 2U; break;
        case KEY_PORT_LEFT: bit = 4U; break; case KEY_PORT_RIGHT: bit = 8U; break;
        default: return true;
    }
    if (e->type == BUTTON_EVENT_PRESS) { s_directions |= bit; }
    if (e->type == BUTTON_EVENT_RELEASE) { s_directions &= (uint8_t)~bit; }
    return true;
}
static void handle_event(const usb_port_event_t * e)
{
    switch (e->kind)
    {
        case USB_PORT_CONFIGURED:
            hid_mouse_reset(&s_mouse); s_status.link = APP_HID_CONFIGURED;
            s_status.last_error = FSP_SUCCESS; s_status.tx_pending = false; s_had_configuration = true;
            s_report_completed_on_link = false;
            disarm(); debug_port_printf("[HID] CONFIGURED; neutral report queued. Mouse mode remains OFF.\r\n"); break;
        case USB_PORT_RESET: case USB_PORT_ADDRESS: case USB_PORT_DETACHED:
            hid_mouse_reset(&s_mouse); s_status.link = APP_HID_OFFLINE; s_had_configuration = false;
            s_status.tx_pending = false; disarm();
            debug_port_printf("[HID] %s\r\n", e->kind == USB_PORT_RESET ? "RESET (DEFAULT)" :
                e->kind == USB_PORT_ADDRESS ? "ADDRESS" : "DETACHED"); break;
        case USB_PORT_SUSPENDED:
            if (!s_had_configuration) { break; } /* FSP can signal attach/detach transients. */
            s_status.link = APP_HID_SUSPENDED; disarm(); debug_port_printf("[HID] SUSPEND; no remote wake.\r\n"); break;
        case USB_PORT_RESUMED:
            if (!s_had_configuration) { break; }
            s_status.link = s_had_configuration ? APP_HID_CONFIGURED : APP_HID_OFFLINE;
            s_tx_started = s_now; /* Suspend time is not an active-transfer timeout. */
            disarm(); debug_port_printf("[HID] RESUME; re-enable mouse explicitly.\r\n"); break;
        case USB_PORT_REQUEST:
        {
            ++s_status.requests;
            hid_setup_t setup = {e->request_type, e->request, e->value, e->index, e->length};
            hid_control_reply_t reply;
            hid_mouse_control(&s_mouse, &setup, &reply);
            fsp_err_t err;
            if (reply.action == HID_CONTROL_DATA) { err = usb_port_control_data(reply.data, reply.length); }
            else { err = usb_port_control_status(reply.action == HID_CONTROL_ACK); }
            if (reply.action == HID_CONTROL_STALL) { ++s_status.stalls; }
            debug_port_printf("[HID] SETUP bm=%02X req=%02X value=%04X len=%u action=%u result=%u\r\n",
                (unsigned)e->request_type, (unsigned)e->request, (unsigned)e->value, (unsigned)e->length,
                (unsigned)reply.action, (unsigned)err);
            if (err != FSP_SUCCESS) { failure(err); }
            break;
        }
        case USB_PORT_WRITE_COMPLETE:
            if (!s_status.tx_pending) { break; }
            s_status.tx_pending = false;
            /* FSP 6.6 PHID's write-complete event sets status but does not set
             * data_size. Never interpret that uninitialized field as a length. */
            if (e->status != (uint16_t)FSP_SUCCESS)
            { failure(FSP_ERR_USB_FAILED); }
            else { ++s_status.completed; s_report_completed_on_link = true; }
            break;
        default: break;
    }
}
void app_hid_update(uint32_t now_ms)
{
    s_now = now_ms;
    if (!s_open) { return; }
    /* EventGet also runs FSP's bare-metal USB tasks. Poll even when mouse mode
     * is OFF and during the splash; enumeration must never depend on a page. */
    for (uint32_t i = 0U; i < 8U; ++i)
    {
        usb_port_event_t event;
        fsp_err_t err = usb_port_poll(&event);
        if (err != FSP_SUCCESS) { failure(err); return; }
        /* NONE means no public event, not that FSP's internal work queue is
         * empty. Pump all eight bounded iterations to advance queued stages. */
        handle_event(&event);
    }
    if (s_status.link != APP_HID_CONFIGURED) { return; }
    /* CONFIGURED can precede Windows HID driver binding. Give the first neutral
     * report time to be polled; these are application deadlines, not USB rules. */
    uint32_t timeout = s_report_completed_on_link ? ACTIVE_REPORT_TIMEOUT_MS : FIRST_REPORT_TIMEOUT_MS;
    if (s_status.tx_pending && (uint32_t)(now_ms - s_tx_started) >= timeout)
    { (void)usb_port_abort_write(); failure(FSP_ERR_TIMEOUT); return; }
    if (!s_status.tx_pending && s_count == 0U)
    {
        if (s_status.enabled && s_directions != 0U && (uint32_t)(now_ms - s_last_move) >= POCKET_HID_MOVE_PERIOD_MS)
        {
            int x = ((s_directions & 8U) ? POCKET_HID_MOVE_STEP : 0) - ((s_directions & 4U) ? POCKET_HID_MOVE_STEP : 0);
            int y = ((s_directions & 2U) ? POCKET_HID_MOVE_STEP : 0) - ((s_directions & 1U) ? POCKET_HID_MOVE_STEP : 0);
            if (x != 0 || y != 0) { (void)enqueue(0U, x, y); }
            s_last_move = now_ms;
        }
        else if (s_mouse.idle_rate != 0U && (uint32_t)(now_ms - s_last_tx) >= (uint32_t)s_mouse.idle_rate * 4U)
        { (void)enqueue(s_mouse.buttons, 0, 0); /* Repeat state, never repeat relative movement. */ }
    }
    if (!s_status.tx_pending && s_count != 0U)
    {
        fsp_err_t err = usb_port_write(s_reports[s_head]);
        if (err == FSP_SUCCESS)
        {
            s_mouse.buttons = s_reports[s_head][0]; s_head = (uint8_t)((s_head + 1U) % REPORT_QUEUE_DEPTH); --s_count;
            s_status.tx_pending = true; ++s_status.submitted; s_tx_started = now_ms; s_last_tx = now_ms;
        }
        else if (err != FSP_ERR_USB_BUSY) { failure(err); }
    }
}
bool app_hid_command(int key)
{
    if (key == 'j') { (void)app_hid_test_move(); return true; }
    if (key != 'h') { return false; }
    debug_port_printf("[HID] Link=%u mouse=%u pending=%u err=%u submitted=%u completed=%u requests=%u stalls=%u overflow=%u\r\n",
        (unsigned)s_status.link, (unsigned)s_status.enabled, (unsigned)s_status.tx_pending, (unsigned)s_status.last_error,
        (unsigned)s_status.submitted, (unsigned)s_status.completed, (unsigned)s_status.requests, (unsigned)s_status.stalls,
        (unsigned)s_status.queue_overflows);
    usb_port_debug_dump(); return true;
}
fsp_err_t app_hid_draw(bool controls)
{
    const char * link = s_status.link == APP_HID_CONFIGURED ? "USB: Configured" : s_status.link == APP_HID_SUSPENDED ?
        "USB: Suspended" : s_status.link == APP_HID_ERROR ? "USB: Error (RTT)" : "USB: Not configured";
    char id[] = "VID:0000 PID:0000";
    static const char hex[] = "0123456789ABCDEF";
    for (uint32_t i = 0U; i < 4U; ++i)
    { id[4U+i] = hex[(POCKET_USB_VID >> (12U-4U*i)) & 15U]; id[13U+i] = hex[(POCKET_USB_PID >> (12U-4U*i)) & 15U]; }
    const char * lines[] = {link, s_status.enabled ? "Mouse: ON" : "Mouse: OFF",
        controls ? "Directions: move" : id,
        controls ? (s_status.enabled ? "OK: left click" : "OK: enable mouse") : POCKET_USB_PRODUCT,
        controls ? "Hold OK: Home" : "RTT h: diagnostics"};
    fsp_err_t err = FSP_SUCCESS;
    for (uint32_t i = 0U; i < 5U && err == FSP_SUCCESS; ++i)
    { err = ui_label_draw(ui_font_11(), lines[i], 4, (int16_t)(39U+18U*i), 124U,
                         i == 0U && s_status.link == APP_HID_CONFIGURED ? 0x07E0U : 0xFFFFU, 0U); }
    return err;
}
