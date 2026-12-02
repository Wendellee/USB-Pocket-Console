#ifndef FLASH_WRITE_DEMO_H_
#define FLASH_WRITE_DEMO_H_
#include "components/flash/w25q64.h"
typedef enum
{
    FLASH_TEST_IDLE, FLASH_TEST_UNLOCK_WAIT, FLASH_TEST_ERASE_WAIT,
    FLASH_TEST_BLANK_CHECK, FLASH_TEST_PROGRAM, FLASH_TEST_PROGRAM_WAIT,
    FLASH_TEST_VERIFY, FLASH_TEST_PASS, FLASH_TEST_FAILED
} flash_test_stage_t;
typedef struct
{
    flash_test_stage_t stage;
    fsp_err_t error;
    uint32_t offset;        /* Scan progress, or first failing byte address. */
    uint32_t revision;
    uint8_t expected, actual;
} flash_write_result_t;
/* Destructive: requires an explicit application command, never called at boot. */
void flash_write_start(uint32_t now_ms);
void flash_write_start_nonvolatile(uint32_t now_ms);
void flash_write_update(uint32_t now_ms);
bool flash_write_active(void);
const flash_write_result_t * flash_write_result(void);
const char * flash_write_stage_name(void);
#endif
