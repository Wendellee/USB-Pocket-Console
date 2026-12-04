/* Real descriptors, control parser, application and board port. The physical
 * FSP USB endpoints are mocked; this is not a Windows enumeration result. */
#include "app/app_hid.h"
#include "board/usb/usb_port.h"
#include "board/usb/usb_trace.h"
#include "board/service/background.h"
#include "components/usb_hid/hid_mouse.h"
#include "components/usb_hid/usb_identity.h"
#include "board/keys/key_port.h"
#include "hal_data.h"
#include "ui/widgets/ui_label.h"
#include "ui/gfx/fonts/ui_fonts.h"
#include <string.h>
#include <stdarg.h>
#define CHECK(x) do { if (!(x)) { return __LINE__; } } while (0)

uint32_t hid_tests_run(void);
extern usb_descriptor_t g_usb_hid_descriptor;
usb_instance_ctrl_t g_usb_device_ctrl;
/* Vendor standard-request state, linked by the read-only diagnostic snapshot. */
uint16_t g_usb_pstd_req_type, g_usb_pstd_req_value, g_usb_pstd_req_index, g_usb_pstd_req_length;
void __real_usbfs_interrupt_handler(void);
static unsigned s_real_irqs;
void __real_usbfs_interrupt_handler(void)
{ ++s_real_irqs; R_USB_FS0->INTSTS0 = 0U; R_USB_FS0->USBREQ = 0U; }
const usb_cfg_t g_usb_device_cfg = {.type=USB_CLASS_PHID,.usb_mode=USB_MODE_PERI,.usb_speed=USB_SPEED_FS,
                                  .p_usb_reg=&g_usb_hid_descriptor};
static usb_event_info_t s_events[32];
static unsigned s_read, s_count, s_opens, s_writes, s_stops;
static unsigned s_pullups, s_delay_ms;
static uint8_t s_pullup_states[8];
static usb_ctrl_t * s_open_ctrl;
static fsp_err_t s_open_error, s_write_error;
static const uint8_t * s_tx_pointer, * s_control_pointer;
static uint8_t s_last_tx[3];
static uint32_t s_control_length, s_now;
static bool s_inflight, s_event_alias, s_bad_write;
static usb_setup_status_t s_ack;
static unsigned s_background_calls;
static void background_probe(void) { ++s_background_calls;background_service_poll(); }

static unsigned long s_trace_counts[6];
static unsigned s_saved_request;
void debug_port_printf(const char * format, ...)
{
    va_list args; va_start(args, format);
    if (strncmp(format, "[USB-IRQ] total=", 16U) == 0)
    { for (unsigned i=0U;i<6U;++i) { s_trace_counts[i]=va_arg(args,unsigned long); } }
    else if (strncmp(format, "[USB-IRQ] #", 11U) == 0)
    {
        (void)va_arg(args,unsigned long); (void)va_arg(args,unsigned);
        s_saved_request=va_arg(args,unsigned);
    }
    va_end(args);
}
fsp_err_t ui_label_draw(const ui_font_t * f, const char * t, int16_t x, int16_t y, uint16_t w, uint16_t fg, uint16_t bg)
{ (void)f;(void)t;(void)x;(void)y;(void)w;(void)fg;(void)bg;return FSP_SUCCESS; }
const ui_font_t * ui_font_11(void) { return NULL; }
fsp_err_t R_USB_Open(usb_ctrl_t * const ctrl, usb_cfg_t const * const cfg)
{ (void)cfg; s_open_ctrl=ctrl; ++s_opens; return s_open_error; }
fsp_err_t R_USB_PullUp(usb_ctrl_t * const ctrl, uint8_t state)
{
    if (ctrl != s_open_ctrl || s_pullups >= 8U) { return FSP_ERR_USB_PARAMETER; }
    s_pullup_states[s_pullups++] = state;
    return FSP_SUCCESS;
}
void R_BSP_SoftwareDelay(uint32_t delay, bsp_delay_units_t units)
{ if (units == BSP_DELAY_UNITS_MILLISECONDS) { s_delay_ms += delay; } }
fsp_err_t R_USB_EventGet(usb_ctrl_t * const ctrl, usb_status_t * event)
{
    if (ctrl==s_open_ctrl) { s_event_alias=true; }
    *event=USB_STATUS_NONE;
    if (s_count!=0U)
    { *(usb_event_info_t *)ctrl=s_events[s_read]; *event=s_events[s_read].event; s_read=(s_read+1U)%32U; --s_count; }
    return FSP_SUCCESS;
}
fsp_err_t R_USB_Write(usb_ctrl_t * const ctrl, uint8_t const * const p, uint32_t n, uint8_t destination)
{
    if (ctrl!=s_open_ctrl || n!=3U || destination!=USB_CLASS_PHID || s_inflight) { s_bad_write=true; return FSP_ERR_USB_FAILED; }
    if (s_write_error!=FSP_SUCCESS) { fsp_err_t err=s_write_error;s_write_error=FSP_SUCCESS;return err; }
    ++s_writes; memcpy(s_last_tx,p,3U); s_tx_pointer=p; s_inflight=true; return FSP_SUCCESS;
}
fsp_err_t R_USB_PeriControlDataSet(usb_ctrl_t * const ctrl, uint8_t * p, uint32_t n)
{
    if (ctrl==s_open_ctrl) { s_event_alias=true; }
    s_control_pointer=p;s_control_length=n;return FSP_SUCCESS;
}
fsp_err_t R_USB_PeriControlStatusSet(usb_ctrl_t * const ctrl, usb_setup_status_t ack)
{ if (ctrl==s_open_ctrl) { s_event_alias=true; } s_ack=ack;return FSP_SUCCESS; }
fsp_err_t R_USB_Stop(usb_ctrl_t * const ctrl, usb_transfer_t direction, uint8_t destination)
{ (void)ctrl;(void)direction;(void)destination;++s_stops;s_inflight=false;return FSP_SUCCESS; }

static void push(usb_event_info_t event)
{ s_events[(s_read+s_count)%32U]=event; ++s_count; }
static void event(usb_status_t kind)
{ push((usb_event_info_t){.event=kind,.type=USB_CLASS_PHID,.data_size=0xDEADBEEFUL}); }
static void tick(uint32_t delta) { s_now+=delta;app_hid_update(s_now); }
static void complete(void)
{ s_inflight=false;event(USB_STATUS_WRITE_COMPLETE);tick(1U); }
static void drain(void)
{ tick(1U);for(unsigned i=0U;i<16U && app_hid_status()->tx_pending;++i) { complete(); } }
static void request(uint8_t bm, uint8_t req, uint16_t value, uint16_t index, uint16_t length)
{
    push((usb_event_info_t){.event=USB_STATUS_REQUEST,
        .setup={.request_type=(uint16_t)(((uint16_t)req<<8)|bm),.request_value=value,.request_index=index,.request_length=length}});
    tick(1U);
}
static void key(uint8_t id, button_event_type_t type)
{ button_event_t e={.id=id,.type=type};(void)app_hid_handle_event(&e); }

uint32_t hid_tests_run(void)
{
    R_USB_FS0->INTSTS0 = 0x0819U; /* CTRT, VALID, Default, control-read stage. */
    R_USB_FS0->USBREQ = 0x0680U; R_USB_FS0->USBVAL = 0x0100U;
    R_USB_FS0->USBLENG = 18U;
    __wrap_usbfs_interrupt_handler();
    CHECK(s_real_irqs==1U && R_USB_FS0->INTSTS0==0U);
    usb_trace_dump();
    CHECK(s_trace_counts[0]==1U && s_trace_counts[1]==0U && s_trace_counts[2]==1U);
    CHECK(s_trace_counts[3]==1U && s_trace_counts[5]==1U && s_saved_request==0x0680U);
    /* A later reset cannot erase the captured first control request. */
    R_USB_FS0->INTSTS0 = 0x1010U; __wrap_usbfs_interrupt_handler();
    usb_trace_dump();
    CHECK(s_real_irqs==2U && s_trace_counts[1]==1U && s_saved_request==0x0680U);
    background_service_poll();background_service_set(background_probe);background_service_poll();
    CHECK(s_background_calls==1U);background_service_set(NULL);background_service_poll();CHECK(s_background_calls==1U);
    hid_mouse_t mouse;hid_mouse_reset(&mouse);
    CHECK(mouse.protocol==1U && mouse.idle_rate==0U);
    uint8_t encoded[3];hid_mouse_encode(encoded,0xFFU,-300,300);
    CHECK(encoded[0]==7U && encoded[1]==0x81U && encoded[2]==0x7FU);
    CHECK(hid_descriptors_init());const hid_descriptor_set_t * d=hid_descriptors();
    CHECK(d->device[0]==18U && d->device[7]==64U && d->device[8]==0x09U && d->device[9]==0x12U);
    CHECK(d->configuration[2]==34U && d->configuration[13]==1U && d->configuration[14]==3U);
    CHECK(d->configuration[15]==1U && d->configuration[16]==2U && d->configuration[29]==0x81U);
    CHECK(d->configuration[31]==3U && d->configuration[25]==d->report_length && d->configuration[26]==0U);
    CHECK(d->string_count==4U && d->strings[2][0]==2U+2U*strlen(POCKET_USB_PRODUCT));
    CHECK(((uintptr_t)d->device & 3U)==0U && ((uintptr_t)d->configuration & 3U)==0U);
    CHECK(((uintptr_t)d->report & 3U)==0U);
    unsigned descriptor_offset=0U, descriptor_count=0U;
    while(descriptor_offset<HID_CONFIGURATION_BYTES)
    {
        unsigned length=d->configuration[descriptor_offset];
        CHECK(length>=2U && descriptor_offset+length<=HID_CONFIGURATION_BYTES);
        descriptor_offset+=length; ++descriptor_count;
    }
    CHECK(descriptor_offset==HID_CONFIGURATION_BYTES && descriptor_count==4U);
    for(unsigned i=0U;i<strlen(POCKET_USB_PRODUCT);++i)
    { CHECK(d->strings[2][2U+2U*i]==(uint8_t)POCKET_USB_PRODUCT[i] && d->strings[2][3U+2U*i]==0U); }
    /* Decode HID short items to count the actual Input bits, not just a macro. */
    unsigned report_bits=0U,size=0U,count=0U;
    for(unsigned i=0U;i<d->report_length;)
    {
        uint8_t prefix=d->report[i++];unsigned n=prefix&3U;if(n==3U){n=4U;}
        CHECK(i+n<=d->report_length);unsigned value=n?d->report[i]:0U;
        if(prefix==0x75U){size=value;}if(prefix==0x95U){count=value;}
        if((prefix&0xFCU)==0x80U){report_bits+=size*count;}
        CHECK(prefix!=0x85U);i+=n;
    }
    CHECK(report_bits==24U);
    hid_control_reply_t reply;hid_setup_t setup={0x81U,6U,0x2200U,0U,255U};
    hid_mouse_control(&mouse,&setup,&reply);CHECK(reply.action==HID_CONTROL_DATA && reply.length==50U);
    CHECK(memcmp(reply.data,d->report,50U)==0);
    setup.length=9U;hid_mouse_control(&mouse,&setup,&reply);CHECK(reply.length==9U);
    setup.index=1U;hid_mouse_control(&mouse,&setup,&reply);CHECK(reply.action==HID_CONTROL_STALL);
    setup=(hid_setup_t){0x21U,0x0AU,0x0500U,0U,0U};hid_mouse_control(&mouse,&setup,&reply);
    CHECK(reply.action==HID_CONTROL_ACK && mouse.idle_rate==5U);
    setup=(hid_setup_t){0xA1U,2U,0U,0U,1U};hid_mouse_control(&mouse,&setup,&reply);CHECK(reply.data[0]==5U);
    setup=(hid_setup_t){0x21U,0x0BU,0U,0U,0U};hid_mouse_control(&mouse,&setup,&reply);CHECK(mouse.protocol==0U);
    setup=(hid_setup_t){0xA1U,3U,0U,0U,1U};hid_mouse_control(&mouse,&setup,&reply);CHECK(reply.data[0]==0U);
    setup=(hid_setup_t){0x21U,0x0BU,2U,0U,0U};hid_mouse_control(&mouse,&setup,&reply);CHECK(reply.action==HID_CONTROL_STALL);
    mouse.buttons=1U;setup=(hid_setup_t){0xA1U,1U,0x0100U,0U,3U};hid_mouse_control(&mouse,&setup,&reply);
    CHECK(reply.length==3U && reply.data[0]==1U && reply.data[1]==0U && reply.data[2]==0U);
    setup.value=0x0101U;hid_mouse_control(&mouse,&setup,&reply);CHECK(reply.action==HID_CONTROL_STALL);
    setup=(hid_setup_t){0x21U,9U,0x0200U,0U,1U};hid_mouse_control(&mouse,&setup,&reply);CHECK(reply.action==HID_CONTROL_STALL);

    usb_port_event_t port_event;CHECK(usb_port_poll(&port_event)==FSP_ERR_NOT_OPEN);
    s_open_error=FSP_ERR_USB_BUSY;CHECK(app_hid_init()==FSP_ERR_USB_BUSY);
    R_USB_FS0->INTSTS0=R_USB_FS0_INTSTS0_VBSTS_Msk;
    s_open_error=FSP_SUCCESS;CHECK(app_hid_init()==FSP_SUCCESS && s_opens==2U);
    CHECK(s_pullups==2U && s_pullup_states[0]==USB_OFF && s_pullup_states[1]==USB_ON && s_delay_ms==250U);
    R_USB_FS0->INTSTS0=0U;CHECK(usb_port_fresh_connect()==FSP_SUCCESS);
    CHECK(s_pullups==3U && s_pullup_states[2]==USB_OFF); /* No VBUS: never pull up. */
    R_USB_FS0->INTSTS0=R_USB_FS0_INTSTS0_VBSTS_Msk;
    CHECK(g_usb_hid_descriptor.p_device==d->device && g_usb_hid_descriptor.p_config_f==d->configuration);
    CHECK(!app_hid_set_enabled(true) && !app_hid_test_move());
    event(USB_STATUS_SUSPEND);tick(1U);event(USB_STATUS_RESUME);tick(1U);
    CHECK(app_hid_status()->link==APP_HID_OFFLINE); /* Ignore attach transients before configuration. */
    event(USB_STATUS_CONFIGURED);tick(1U);
    CHECK(app_hid_status()->link==APP_HID_CONFIGURED && !app_hid_status()->enabled);
    CHECK(s_last_tx[0]==0U && s_last_tx[1]==0U && s_last_tx[2]==0U);
    tick(1500U);CHECK(app_hid_status()->link==APP_HID_CONFIGURED); /* First host binding may be slow. */
    complete();
    CHECK(((uintptr_t)s_tx_pointer & 3U)==0U);
    unsigned writes=s_writes;tick(100U);CHECK(s_writes==writes); /* no unsolicited motion */
    request(0x81U,6U,0x2200U,0U,255U);
    CHECK(s_control_length==50U && memcmp(s_control_pointer,d->report,50U)==0);
    CHECK(((uintptr_t)s_control_pointer & 3U)==0U);
    request(0x81U,6U,0x2100U,0U,9U);CHECK(s_control_length==9U && s_control_pointer[1]==0x21U);
    request(0xA1U,1U,0x0101U,0U,3U);CHECK(s_ack==USB_SETUP_STATUS_STALL && app_hid_status()->stalls==1U);
    request(0x21U,0x0AU,0x0100U,0U,0U);CHECK(s_ack==USB_SETUP_STATUS_ACK);tick(10U);
    CHECK(s_inflight && s_last_tx[0]==0U && s_last_tx[1]==0U);complete();
    request(0x21U,0x0AU,0U,0U,0U);drain();
    CHECK(app_hid_set_enabled(true));drain();
    key(KEY_PORT_RIGHT,BUTTON_EVENT_PRESS);tick(20U);CHECK(s_last_tx[1]==3U && s_last_tx[2]==0U);
    key(KEY_PORT_RIGHT,BUTTON_EVENT_RELEASE);complete();
    key(KEY_PORT_LEFT,BUTTON_EVENT_PRESS);key(KEY_PORT_UP,BUTTON_EVENT_PRESS);tick(20U);
    CHECK(s_last_tx[1]==0xFDU && s_last_tx[2]==0xFDU);
    key(KEY_PORT_LEFT,BUTTON_EVENT_RELEASE);key(KEY_PORT_UP,BUTTON_EVENT_RELEASE);complete();
    key(KEY_PORT_CENTER,BUTTON_EVENT_CLICK);tick(1U);CHECK(s_last_tx[0]==1U);
    writes=s_writes;uint8_t active[3];memcpy(active,s_tx_pointer,3U);tick(1U);
    CHECK(s_writes==writes && memcmp(active,s_tx_pointer,3U)==0); /* no in-flight overwrite */
    complete();CHECK(s_last_tx[0]==0U && s_writes==writes+1U);complete();
    for(unsigned i=0U;i<6U;++i){key(KEY_PORT_CENTER,BUTTON_EVENT_CLICK);}
    CHECK(app_hid_status()->queue_overflows>0U);tick(1U);drain();CHECK(s_last_tx[0]==0U);
    button_event_t exit_event={.id=KEY_PORT_CENTER,.type=BUTTON_EVENT_LONG_PRESS};
    CHECK(!app_hid_handle_event(&exit_event) && !app_hid_status()->enabled);tick(1U);drain();
    s_write_error=FSP_ERR_USB_BUSY;CHECK(app_hid_test_move());writes=s_writes;tick(1U);
    CHECK(s_writes==writes && !app_hid_status()->tx_pending);tick(1U);
    CHECK(s_writes==writes+1U && s_last_tx[1]==24U);complete();
    CHECK(app_hid_set_enabled(true));tick(1U);event(USB_STATUS_SUSPEND);tick(5000U);
    CHECK(app_hid_status()->link==APP_HID_SUSPENDED && !app_hid_status()->enabled);
    event(USB_STATUS_RESUME);tick(1U);CHECK(app_hid_status()->link==APP_HID_CONFIGURED);
    complete();drain();CHECK(!app_hid_status()->enabled && s_last_tx[0]==0U);
    event(USB_STATUS_DETACH);s_inflight=false;tick(1U);writes=s_writes;tick(100U);
    CHECK(app_hid_status()->link==APP_HID_OFFLINE && s_writes==writes);
    event(USB_STATUS_CONFIGURED);tick(1U);complete();
    s_write_error=FSP_ERR_USB_FAILED;CHECK(app_hid_test_move());tick(1U);
    CHECK(app_hid_status()->link==APP_HID_ERROR && !app_hid_status()->enabled);
    event(USB_STATUS_CONFIGURED);tick(1U);complete();CHECK(app_hid_test_move());tick(1U);tick(1001U);
    CHECK(s_stops==1U && app_hid_status()->last_error==FSP_ERR_TIMEOUT);
    __set_PRIMASK(1U);CHECK(usb_port_write(encoded)==FSP_ERR_INVALID_CALL);__set_PRIMASK(0U);
    CHECK(!s_bad_write && !s_event_alias);
    return 0U;
}
