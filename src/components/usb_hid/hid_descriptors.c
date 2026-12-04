#include "hid_descriptors.h"
#include "usb_identity.h"
#include <stddef.h>

#define LO(x) ((uint8_t)((x) & 0xFFU))
#define HI(x) ((uint8_t)(((x) >> 8) & 0xFFU))
/* FSP's register/FIFO path supports word accesses. Make every table explicitly
 * aligned instead of relying on the compiler's incidental placement. */
#if defined(__GNUC__)
#define USB_TABLE_ALIGN __attribute__((aligned(4)))
#else
#define USB_TABLE_ALIGN
#endif
#if POCKET_USB_MAX_POWER_MA > 500U || (POCKET_USB_MAX_POWER_MA % 2U) != 0U
#error "USB 2.0 bMaxPower uses 2 mA units and must not exceed 500 mA."
#endif
#if POCKET_USB_POLL_MS < 1U || POCKET_USB_POLL_MS > 255U
#error "Full-speed interrupt bInterval must be 1..255 ms."
#endif

/* The FSP descriptor API takes writable pointers, so these small tables live in
 * static RAM. Their lifetime spans every asynchronous control transfer. */
static uint8_t s_device[] USB_TABLE_ALIGN =
{
    HID_DEVICE_DESCRIPTOR_BYTES, 0x01U, 0x00U, 0x02U, /* USB 2.00, little-endian. */
    0U, 0U, 0U, 64U,          /* Class is defined per interface; EP0=64 bytes. */
    LO(POCKET_USB_VID), HI(POCKET_USB_VID), LO(POCKET_USB_PID), HI(POCKET_USB_PID),
    LO(POCKET_USB_BCD_DEVICE), HI(POCKET_USB_BCD_DEVICE),
    1U, 2U, 3U, 1U,           /* Manufacturer, product, serial string indexes; one configuration. */
};
static uint8_t s_configuration[] USB_TABLE_ALIGN =
{
    9U, 0x02U, LO(HID_CONFIGURATION_BYTES), HI(HID_CONFIGURATION_BYTES),
    1U, 1U, 0U, 0x80U, POCKET_USB_MAX_POWER_MA / 2U,
    9U, 0x04U, 0U, 0U, 1U, 0x03U, 0x01U, 0x02U, 0U, /* HID, Boot subclass, Mouse protocol. */
    9U, 0x21U, 0x11U, 0x01U, 0U, 1U, 0x22U, HID_REPORT_DESCRIPTOR_BYTES, 0U,
    7U, 0x05U, 0x81U, 0x03U, HID_MOUSE_REPORT_BYTES, 0U, POCKET_USB_POLL_MS,
};
static const uint8_t s_report[] USB_TABLE_ALIGN =
{
    0x05,0x01, /* Usage Page: Generic Desktop. */
    0x09,0x02, /* Usage: Mouse. */
    0xA1,0x01, /* Collection: Application. */
    0x09,0x01, 0xA1,0x00, /* Pointer / Physical collection. */
    0x05,0x09, 0x19,0x01, 0x29,0x03, /* Buttons 1..3. */
    0x15,0x00, 0x25,0x01, 0x95,0x03, 0x75,0x01, 0x81,0x02, /* 3 one-bit absolute buttons. */
    0x95,0x01, 0x75,0x05, 0x81,0x03, /* 5 constant padding bits. */
    0x05,0x01, 0x09,0x30, 0x09,0x31, /* Generic Desktop: X, Y. */
    0x15,0x81, 0x25,0x7F, 0x75,0x08, 0x95,0x02, 0x81,0x06, /* signed -127..127, relative. */
    0xC0,0xC0,
};
/* C99 compile-time checks: infer initializer lengths, then check the advertised
 * lengths. An explicitly sized array would silently zero-fill a missing byte. */
typedef char device_size_check[sizeof(s_device) == HID_DEVICE_DESCRIPTOR_BYTES ? 1 : -1];
typedef char configuration_size_check[sizeof(s_configuration) == HID_CONFIGURATION_BYTES ? 1 : -1];
typedef char report_size_check[sizeof(s_report) == HID_REPORT_DESCRIPTOR_BYTES ? 1 : -1];
static uint8_t s_lang[] USB_TABLE_ALIGN = {4U, 3U, 0x09U, 0x04U};
static uint8_t s_manufacturer[64] USB_TABLE_ALIGN;
static uint8_t s_product[64] USB_TABLE_ALIGN;
static uint8_t s_serial[64] USB_TABLE_ALIGN;
static uint8_t * s_strings[] = {s_lang, s_manufacturer, s_product, s_serial};
static const hid_descriptor_set_t s_set =
{s_device, s_configuration, s_strings, sizeof(s_strings) / sizeof(s_strings[0]), s_report, sizeof(s_report)};

static bool make_string(uint8_t * dest, const char * ascii)
{
    size_t n = 0U;
    while (ascii[n] != '\0')
    {
        if (n >= 31U || (uint8_t)ascii[n] > 0x7FU) { return false; }
        dest[2U + 2U*n] = (uint8_t)ascii[n]; dest[3U + 2U*n] = 0U; ++n;
    }
    dest[0] = (uint8_t)(2U + 2U*n); dest[1] = 3U; return true;
}
bool hid_descriptors_init(void)
{
    return make_string(s_manufacturer, POCKET_USB_MANUFACTURER) &&
           make_string(s_product, POCKET_USB_PRODUCT) && make_string(s_serial, POCKET_USB_SERIAL);
}
const hid_descriptor_set_t * hid_descriptors(void) { return &s_set; }
