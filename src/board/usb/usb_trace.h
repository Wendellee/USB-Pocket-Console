#ifndef POCKET_USB_TRACE_H_
#define POCKET_USB_TRACE_H_
void __wrap_usbfs_interrupt_handler(void);
void usb_trace_dump(void);
#endif
