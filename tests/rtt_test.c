/* Real SEGGER transport: verify the complete boot/diagnostic burst fits even
 * before the host drains it, and a full buffer still does not block the CPU. */
#include "board/debug/debug_port.h"
#include "vendor/SEGGER_RTT/SEGGER_RTT.h"
#include <stdint.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { return __LINE__; } } while (0)
uint32_t rtt_tests_run(void);
static char s_burst[3001];
static char s_fill[8190];
uint32_t rtt_tests_run(void)
{
    debug_port_init();
    CHECK(_SEGGER_RTT.aUp[0].SizeOfBuffer == 8192U);
    CHECK(_SEGGER_RTT.aUp[0].Flags == SEGGER_RTT_MODE_NO_BLOCK_SKIP);
    memset(s_burst, 'A', 3000U); s_burst[3000] = '\0';
    debug_port_printf("%s", s_burst);
    CHECK(_SEGGER_RTT.aUp[0].WrOff == 3000U);
    CHECK(memcmp(_SEGGER_RTT.aUp[0].pBuffer, s_burst, 3000U) == 0);
    /* Emulate the host consuming the burst, then fill the ring nearly fully. */
    _SEGGER_RTT.aUp[0].RdOff = _SEGGER_RTT.aUp[0].WrOff;
    CHECK(SEGGER_RTT_Write(0U, s_fill, sizeof(s_fill)) == sizeof(s_fill));
    CHECK(SEGGER_RTT_Write(0U, "XX", 2U) == 0U);
    return 0U;
}
