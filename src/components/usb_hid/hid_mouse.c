#include "hid_mouse.h"
#include <string.h>

void hid_mouse_reset(hid_mouse_t * mouse)
{ *mouse = (hid_mouse_t){.protocol = 1U}; /* USB starts in Report protocol, idle duration zero. */ }
static uint8_t axis(int value)
{
    if (value < -127) { value = -127; } if (value > 127) { value = 127; }
    return (uint8_t)(int8_t)value;
}
void hid_mouse_encode(uint8_t output[3], uint8_t buttons, int x, int y)
{ output[0] = buttons & 7U; output[1] = axis(x); output[2] = axis(y); }

void hid_mouse_control(hid_mouse_t * mouse, const hid_setup_t * s, hid_control_reply_t * r)
{
    *r = (hid_control_reply_t){.action = HID_CONTROL_STALL};
    /* One interface, no Report IDs, no Output/Feature reports. Reject malformed
     * requests explicitly rather than acknowledging requests we cannot honor. */
    if (s->index != 0U) { return; }
    const uint8_t * data = NULL;
    uint16_t length = 0U;
    if (s->request_type == 0x81U && s->request == 0x06U && s->length != 0U)
    {
        if (s->value == 0x2200U) { data = hid_descriptors()->report; length = hid_descriptors()->report_length; }
        else if (s->value == 0x2100U)
        { data = hid_descriptors()->configuration + HID_DESCRIPTOR_OFFSET; length = HID_DESCRIPTOR_BYTES; }
    }
    else if (s->request_type == 0xA1U)
    {
        if (s->request == 0x01U && s->value == 0x0100U && s->length != 0U)
        {
            /* Relative motion is a delta, not a persistent absolute position.
             * GET_REPORT returns current buttons and zero additional motion. */
            hid_mouse_encode(r->data, mouse->buttons, 0, 0); data = r->data; length = 3U;
        }
        else if (s->request == 0x02U && s->value == 0U && s->length == 1U)
        { r->data[0] = mouse->idle_rate; data = r->data; length = 1U; }
        else if (s->request == 0x03U && s->value == 0U && s->length == 1U)
        { r->data[0] = mouse->protocol; data = r->data; length = 1U; }
    }
    else if (s->request_type == 0x21U && s->length == 0U)
    {
        if (s->request == 0x0AU && (s->value & 0xFFU) == 0U)
        { mouse->idle_rate = (uint8_t)(s->value >> 8); r->action = HID_CONTROL_ACK; }
        else if (s->request == 0x0BU && s->value <= 1U)
        { mouse->protocol = (uint8_t)s->value; r->action = HID_CONTROL_ACK; }
    }
    if (data != NULL)
    {
        if (length > s->length) { length = s->length; }
        if (data != r->data) { memcpy(r->data, data, length); }
        r->length = length; r->action = HID_CONTROL_DATA;
    }
}
