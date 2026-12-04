#ifndef HID_MOUSE_H_
#define HID_MOUSE_H_
#include "hid_descriptors.h"
typedef struct { uint8_t idle_rate, protocol, buttons; } hid_mouse_t;
typedef struct
{
    uint8_t request_type, request;
    uint16_t value, index, length;
} hid_setup_t;
typedef enum { HID_CONTROL_STALL, HID_CONTROL_ACK, HID_CONTROL_DATA } hid_control_action_t;
typedef struct
{
    hid_control_action_t action;
    uint16_t length;
    uint8_t data[64];
} hid_control_reply_t;
void hid_mouse_reset(hid_mouse_t * mouse);
void hid_mouse_encode(uint8_t output[3], uint8_t buttons, int x, int y);
void hid_mouse_control(hid_mouse_t * mouse, const hid_setup_t * setup, hid_control_reply_t * reply);
#endif
