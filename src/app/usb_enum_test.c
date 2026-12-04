#include "usb_enum_test.h"
#include "app_hid.h"
#include "board/debug/debug_port.h"
#include "bsp_api.h"

void usb_enum_test_run(void)
{
    debug_port_printf("[USB-ONLY] Enumeration isolation: USB + RTT only; LCD/keys/Flash skipped.\r\n");
    (void)app_hid_init();
    /* Deliberately independent of the key driver's SysTick. This is a coarse
     * diagnostic timebase (work adds to each millisecond), not a precision timer. */
    uint32_t tick = 0U;
    for (;;)
    {
        app_hid_update(tick);
        for (uint32_t i = 0U; i < 8U; ++i)
        {
            int key = debug_port_get_key();
            if (key < 0) { break; }
            (void)app_hid_command(key);
        }
        if (tick == 2000U) { (void)app_hid_command('h'); }
        R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MILLISECONDS);
        ++tick;
    }
}
