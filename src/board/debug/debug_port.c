#include "debug_port.h"
#include "vendor/SEGGER_RTT/SEGGER_RTT.h"
#include <stdarg.h>

void debug_port_init(void)
{
    SEGGER_RTT_Init();
    /* Never wait for a host: a disconnected RTT Viewer must not freeze Pocket. */
    (void)SEGGER_RTT_SetFlagsUpBuffer(0U, SEGGER_RTT_MODE_NO_BLOCK_SKIP);
}

void debug_port_printf(const char * format, ...)
{
    /* Single producer: call only from the main loop, never from an ISR. */
    va_list args;
    va_start(args, format);
    (void)SEGGER_RTT_vprintf(0U, format, &args);
    va_end(args);
}

int debug_port_get_key(void) { return SEGGER_RTT_GetKey(); }
