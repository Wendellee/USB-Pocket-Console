#ifndef POCKET_USB_IDENTITY_H_
#define POCKET_USB_IDENTITY_H_
/* Private bench testing ONLY. This shared pair is not a unique Pocket identity.
 * pid.codes permits 1209:0001 for private tests, NOT redistributed/sold devices.
 * Obtain an assigned/authorized VID:PID before distributing hardware.
 * https://pid.codes/1209/0001/ */
#define POCKET_USB_VID             (0x1209U)
#define POCKET_USB_PID             (0x0001U)
#define POCKET_USB_BCD_DEVICE      (0x0100U) /* Device release 1.00, BCD encoding. */
/* ASCII, at most 31 characters each. Wire strings are converted to UTF-16LE.
 * Change the serial per physical unit; do not use a person's private details. */
#define POCKET_USB_MANUFACTURER    "Wendell"
#define POCKET_USB_PRODUCT         "Wendell Pocket Mouse"
#define POCKET_USB_SERIAL          "POCKET-0001"
#define POCKET_USB_MAX_POWER_MA    (100U) /* Bus-powered declaration; measure board current before product release. */
#define POCKET_USB_POLL_MS         (10U)  /* Full-speed interrupt IN polling interval. */
#define POCKET_HID_MOVE_STEP       (3)
#define POCKET_HID_MOVE_PERIOD_MS  (20U)
#endif
