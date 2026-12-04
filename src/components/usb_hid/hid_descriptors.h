#ifndef HID_DESCRIPTORS_H_
#define HID_DESCRIPTORS_H_
#include <stdbool.h>
#include <stdint.h>
#define HID_MOUSE_REPORT_BYTES (3U)
#define HID_REPORT_DESCRIPTOR_BYTES (50U)
#define HID_DEVICE_DESCRIPTOR_BYTES (18U)
#define HID_CONFIGURATION_BYTES (34U)
#define HID_DESCRIPTOR_OFFSET (18U)
#define HID_DESCRIPTOR_BYTES (9U)
typedef struct
{
    uint8_t * device;
    uint8_t * configuration;
    uint8_t ** strings;
    uint8_t string_count;
    const uint8_t * report;
    uint16_t report_length;
} hid_descriptor_set_t;
bool hid_descriptors_init(void);
const hid_descriptor_set_t * hid_descriptors(void);
#endif
