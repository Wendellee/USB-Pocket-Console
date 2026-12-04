#ifndef POCKET_USB_PORT_H_
#define POCKET_USB_PORT_H_
#include "bsp_api.h"
typedef struct
{
    uint8_t * device, * configuration;
    uint8_t ** strings;
    uint8_t string_count;
} usb_port_descriptors_t;
typedef enum
{
    USB_PORT_NONE, USB_PORT_RESET, USB_PORT_CONFIGURED, USB_PORT_DETACHED,
    USB_PORT_SUSPENDED, USB_PORT_RESUMED, USB_PORT_REQUEST, USB_PORT_REQUEST_COMPLETE, USB_PORT_WRITE_COMPLETE,
    USB_PORT_ADDRESS
} usb_port_event_kind_t;
typedef struct
{
    usb_port_event_kind_t kind;
    uint8_t request_type, request;
    uint16_t value, index, length, status;
} usb_port_event_t;
fsp_err_t usb_port_open(const usb_port_descriptors_t * descriptors);
fsp_err_t usb_port_fresh_connect(void);
fsp_err_t usb_port_poll(usb_port_event_t * event);
fsp_err_t usb_port_write(const uint8_t report[3]);
fsp_err_t usb_port_control_data(const uint8_t * data, uint16_t length);
fsp_err_t usb_port_control_status(bool ack);
fsp_err_t usb_port_abort_write(void);
void usb_port_debug_dump(void);
#endif
