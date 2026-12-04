#include "usb_port.h"
#include "hal_data.h"
#include "board/debug/debug_port.h"
#include "usb_trace.h"
#include <string.h>

/* Registration table referenced by the generated g_usb_device_cfg. */
usb_descriptor_t g_usb_hid_descriptor;
static bool s_open, s_tx_active;
/* FSP explicitly requires a DIFFERENT object for EventGet than for Open.
 * Keep the complete event object until its control request has been serviced. */
static usb_instance_ctrl_t s_event;
static uint8_t s_tx[3] BSP_ALIGN_VARIABLE(4);
static uint8_t s_control[64] BSP_ALIGN_VARIABLE(4);
static bool context_valid(void)
{ return __get_IPSR() == 0U && __get_PRIMASK() == 0U && __get_BASEPRI() == 0U && __get_FAULTMASK() == 0U; }
fsp_err_t usb_port_open(const usb_port_descriptors_t * d)
{
    if (!context_valid()) { return FSP_ERR_INVALID_CALL; }
    if (d == NULL || d->device == NULL || d->configuration == NULL || d->strings == NULL || d->string_count == 0U)
    { return FSP_ERR_INVALID_ARGUMENT; }
    if (s_open) { return FSP_SUCCESS; }
    g_usb_hid_descriptor = (usb_descriptor_t){.p_device = d->device, .p_config_f = d->configuration,
        .p_config_h = NULL, .p_qualifier = NULL, .p_string = d->strings, .num_string = d->string_count};
    fsp_err_t err = R_USB_Open(&g_usb_device_ctrl, &g_usb_device_cfg);
    s_open = err == FSP_SUCCESS; return err;
}
fsp_err_t usb_port_poll(usb_port_event_t * e)
{
    if (!context_valid()) { return FSP_ERR_INVALID_CALL; }
    if (e == NULL) { return FSP_ERR_INVALID_POINTER; }
    *e = (usb_port_event_t){0};
    if (!s_open) { return FSP_ERR_NOT_OPEN; }
    usb_status_t event;
    fsp_err_t err = R_USB_EventGet(&s_event, &event);
    if (err != FSP_SUCCESS) { return err; }
    /* Only fields defined for a given FSP event may be inspected. */
    if (event == USB_STATUS_WRITE_COMPLETE) { e->status = s_event.status; }
    switch (event)
    {
        case USB_STATUS_DEFAULT: e->kind = USB_PORT_RESET; s_tx_active = false; break;
        case USB_STATUS_ADDRESS: e->kind = USB_PORT_ADDRESS; s_tx_active = false; break;
        case USB_STATUS_CONFIGURED: e->kind = USB_PORT_CONFIGURED; s_tx_active = false; break;
        case USB_STATUS_DETACH: e->kind = USB_PORT_DETACHED; s_tx_active = false; break;
        case USB_STATUS_SUSPEND: e->kind = USB_PORT_SUSPENDED; break;
        case USB_STATUS_RESUME: e->kind = USB_PORT_RESUMED; break;
        case USB_STATUS_REQUEST: e->kind = USB_PORT_REQUEST; break;
        case USB_STATUS_REQUEST_COMPLETE: e->kind = USB_PORT_REQUEST_COMPLETE; break;
        case USB_STATUS_WRITE_COMPLETE: e->kind = USB_PORT_WRITE_COMPLETE; s_tx_active = false; break;
        default: break;
    }
    if (event == USB_STATUS_REQUEST)
    {
        e->request_type = (uint8_t)s_event.setup.request_type;
        e->request = (uint8_t)(s_event.setup.request_type >> 8);
        e->value = s_event.setup.request_value; e->index = s_event.setup.request_index; e->length = s_event.setup.request_length;
    }
    return FSP_SUCCESS;
}
fsp_err_t usb_port_fresh_connect(void)
{
    if (!context_valid()) { return FSP_ERR_INVALID_CALL; }
    if (!s_open) { return FSP_ERR_NOT_OPEN; }
    if (s_tx_active) { return FSP_ERR_IN_USE; }
    /* Debug-download resets can leave the host retrying the old connection.
     * Give it a visible disconnect before our first enumeration attempt.
     * This is a recovery measure, not a claimed fix for zero SETUP reception. */
    fsp_err_t err = R_USB_PullUp(&g_usb_device_ctrl, USB_OFF);
    if (err != FSP_SUCCESS) { return err; }
    R_BSP_SoftwareDelay(250U, BSP_DELAY_UNITS_MILLISECONDS);
    /* Never advertise attachment without VBUS. FSP handles a future VBUS edge,
     * including the reference's enabled battery-charging detection sequence. */
    if ((R_USB_FS0->INTSTS0 & R_USB_FS0_INTSTS0_VBSTS_Msk) != 0U)
    { err = R_USB_PullUp(&g_usb_device_ctrl, USB_ON); }
    return err;
}
fsp_err_t usb_port_write(const uint8_t report[3])
{
    if (!context_valid()) { return FSP_ERR_INVALID_CALL; }
    if (!s_open) { return FSP_ERR_NOT_OPEN; }
    if (report == NULL) { return FSP_ERR_INVALID_POINTER; }
    if (s_tx_active) { return FSP_ERR_USB_BUSY; }
    memcpy(s_tx, report, sizeof(s_tx));
    fsp_err_t err = R_USB_Write(&g_usb_device_ctrl, s_tx, sizeof(s_tx), USB_CLASS_PHID);
    s_tx_active = err == FSP_SUCCESS; return err;
}
fsp_err_t usb_port_control_data(const uint8_t * data, uint16_t length)
{
    if (!context_valid()) { return FSP_ERR_INVALID_CALL; }
    if (!s_open) { return FSP_ERR_NOT_OPEN; }
    if (data == NULL || length == 0U || length > sizeof(s_control)) { return FSP_ERR_INVALID_ARGUMENT; }
    memcpy(s_control, data, length);
    return R_USB_PeriControlDataSet(&s_event, s_control, length);
}
fsp_err_t usb_port_control_status(bool ack)
{
    if (!context_valid()) { return FSP_ERR_INVALID_CALL; }
    if (!s_open) { return FSP_ERR_NOT_OPEN; }
    return R_USB_PeriControlStatusSet(&s_event, ack ? USB_SETUP_STATUS_ACK : USB_SETUP_STATUS_STALL);
}
fsp_err_t usb_port_abort_write(void)
{
    if (!context_valid()) { return FSP_ERR_INVALID_CALL; }
    if (!s_open) { return FSP_ERR_NOT_OPEN; }
    fsp_err_t err = R_USB_Stop(&g_usb_device_ctrl, USB_TRANSFER_WRITE, USB_CLASS_PHID);
    if (err == FSP_SUCCESS) { s_tx_active = false; }
    return err;
}

/* FSP 6.6 standard requests are handled internally and do not increment the
 * application's HID request counter. Read its last decoded SETUP for diagnosis.
 * These vendor-owned symbols are declared in r_usb_extern.h; never write them.
 * A snapshot is not a packet trace: a later SETUP can replace these values. */
extern uint16_t g_usb_pstd_req_type, g_usb_pstd_req_value;
extern uint16_t g_usb_pstd_req_index, g_usb_pstd_req_length;
void usb_port_debug_dump(void)
{
    if (!s_open || !context_valid()) { return; }
    /* Print retained IRQ evidence before the longer register snapshot. */
    usb_trace_dump();
    debug_port_printf("[USB-DIAG] CKCR=%02X DIV=%02X PLL2CR=%02X OSCSF=%02X\r\n",
        (unsigned)R_SYSTEM->USBCKCR, (unsigned)R_SYSTEM->USBCKDIVCR,
        (unsigned)R_SYSTEM->PLL2CR, (unsigned)R_SYSTEM->OSCSF);
    debug_port_printf("[USB-DIAG] PLL2CCR=%04X; build XTAL=%luHz PLL2DIV=%u PLL2MUL=%u\r\n",
        (unsigned)R_SYSTEM->PLL2CCR, (unsigned long)BSP_CFG_XTAL_HZ,
        (unsigned)BSP_CFG_PLL2_DIV, (unsigned)BSP_CFG_PLL2_MUL);
    /* Read status/control registers only; do not read FIFO data or clear flags. */
    debug_port_printf("[USB-DIAG] SYSCFG=%04X SYSSTS=%04X INTENB0=%04X INTSTS0=%04X\r\n",
        (unsigned)R_USB_FS0->SYSCFG, (unsigned)R_USB_FS0->SYSSTS0,
        (unsigned)R_USB_FS0->INTENB0, (unsigned)R_USB_FS0->INTSTS0);
    debug_port_printf("[USB-DIAG] DCPCTR=%04X DCPMAXP=%04X CFIFOSEL=%04X CFIFOCTR=%04X\r\n",
        (unsigned)R_USB_FS0->DCPCTR, (unsigned)R_USB_FS0->DCPMAXP,
        (unsigned)R_USB_FS0->CFIFOSEL, (unsigned)R_USB_FS0->CFIFOCTR);
    debug_port_printf("[USB-DIAG] Last decoded SETUP bm=%02X req=%02X value=%04X index=%04X len=%u\r\n",
        (unsigned)(g_usb_pstd_req_type & 0xFFU), (unsigned)(g_usb_pstd_req_type >> 8),
        (unsigned)g_usb_pstd_req_value, (unsigned)g_usb_pstd_req_index, (unsigned)g_usb_pstd_req_length);
    debug_port_printf("[USB-DIAG] HW SETUP type=%04X value=%04X index=%04X len=%u\r\n",
        (unsigned)R_USB_FS0->USBREQ, (unsigned)R_USB_FS0->USBVAL,
        (unsigned)R_USB_FS0->USBINDX, (unsigned)R_USB_FS0->USBLENG);
}
