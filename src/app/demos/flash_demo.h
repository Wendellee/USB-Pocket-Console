#ifndef FLASH_DEMO_H_
#define FLASH_DEMO_H_
#include "components/flash/w25q64.h"
typedef struct
{
    w25q64_info_t info;
    fsp_err_t open_result;
    fsp_err_t read_result;
    uint32_t runs;
} flash_demo_result_t;
void flash_demo_run(void);
void flash_demo_poll(uint32_t now_ms);
const flash_demo_result_t * flash_demo_result(void);
/* Draw the cached snapshot; returning an LCD error is separate from flash errors. */
fsp_err_t flash_demo_draw(void);
#endif
