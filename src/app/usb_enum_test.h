#ifndef POCKET_USB_ENUM_TEST_H_
#define POCKET_USB_ENUM_TEST_H_
/* Temporary boot isolation. Set to 0 and rebuild to restore the complete UI.
 * This mode never opens or writes Flash and does not initialize LCD or keys. */
#define POCKET_USB_ENUM_TEST_ONLY (0)
void usb_enum_test_run(void);
#endif
