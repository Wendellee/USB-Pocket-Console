#include "flash_write_demo.h"
#include "board/debug/debug_port.h"

#define TEST_FIRST (0x10F3UL)
#define TEST_LENGTH (1024UL)
#define TEST_LAST (W25Q64_CAPACITY - W25Q64_PAGE_SIZE)
static flash_write_result_t s_result;
static w25q64_info_t s_before;
static uint32_t s_started, s_polled, s_written, s_page_length, s_reported;
static uint8_t s_buffer[512];
static bool s_nonvolatile;

const flash_write_result_t * flash_write_result(void) { return &s_result; }
bool flash_write_active(void)
{ return s_result.stage > FLASH_TEST_IDLE && s_result.stage < FLASH_TEST_PASS; }
const char * flash_write_stage_name(void)
{
    static const char * const names[] = {"Not run", "Unlock wait", "Erasing 8MiB", "Blank check", "Programming", "Program wait", "Verifying", "RW test: PASS", "RW test: FAIL"};
    return names[s_result.stage];
}

static void set_stage(flash_test_stage_t stage, uint32_t now_ms)
{
    s_result.stage = stage; ++s_result.revision; s_started = now_ms; s_polled = now_ms; s_reported = now_ms;
    debug_port_printf("[RW] %s\r\n", flash_write_stage_name());
}

static void fail(fsp_err_t err, uint32_t now_ms)
{
    flash_test_stage_t failed_stage = s_result.stage;
    debug_port_printf("[RW] Failure at stage: %s; error=%u\r\n", flash_write_stage_name(), (unsigned)err);
    s_result.error = err;
    set_stage(FLASH_TEST_FAILED, now_ms);
    if ((failed_stage == FLASH_TEST_BLANK_CHECK) || (failed_stage == FLASH_TEST_VERIFY))
    {
        debug_port_printf("[RW] ERROR=%u offset=0x%06X expected=%02X actual=%02X\r\n",
                          (unsigned)err, (unsigned)s_result.offset, (unsigned)s_result.expected, (unsigned)s_result.actual);
    }
    debug_port_printf("[RW] Stopped; no automatic retry. If BUSY timed out, flash may still be operating.\r\n");
}

/* A deterministic address-dependent pattern catches page wrap and address aliasing. */
static uint8_t expected_byte(uint32_t address)
{
    if (((address >= TEST_FIRST) && (address < TEST_FIRST + TEST_LENGTH)) || (address >= TEST_LAST))
    { return (uint8_t)((address * 37U) ^ (address >> 8) ^ (address >> 16) ^ 0xA5U); }
    return 0xFFU;
}

static void start(uint32_t now_ms, bool nonvolatile)
{
    if (flash_write_active()) { debug_port_printf("[RW] Already running.\r\n"); return; }
    s_nonvolatile = nonvolatile;
    uint32_t revision = s_result.revision + 1U;
    s_result = (flash_write_result_t){.revision = revision};
    debug_port_printf("[RW] Requested: REMOVE PROTECTION, ERASE ALL 8MiB, PROGRAM, VERIFY.\r\n");
    fsp_err_t err = w25q64_init();
    if (err == FSP_SUCCESS) { err = w25q64_read_info(&s_before); }
    if ((err == FSP_SUCCESS) && s_before.busy) { err = FSP_ERR_IN_USE; }
    if (err != FSP_SUCCESS) { fail(err, now_ms); return; }
    debug_port_printf("[RW] Before SR1=%02X SR2=%02X SR3=%02X\r\n", (unsigned)s_before.sr1, (unsigned)s_before.sr2, (unsigned)s_before.sr3);
    debug_port_printf("[RW] Unlock mode: %s\r\n", s_nonvolatile ? "NONVOLATILE 06 + 01/SR1/SR2; BP persists after reset" : "VOLATILE 50 + 01/SR1");
    err = s_nonvolatile ? w25q64_unlock_nonvolatile_begin(&s_before) : w25q64_unlock_begin(&s_before);
    if (err != FSP_SUCCESS) { fail(err, now_ms); return; }
    set_stage(FLASH_TEST_UNLOCK_WAIT, now_ms);
}

void flash_write_start(uint32_t now_ms) { start(now_ms, false); }
void flash_write_start_nonvolatile(uint32_t now_ms) { start(now_ms, true); }

void flash_write_update(uint32_t now_ms)
{
    if (!flash_write_active()) { return; }
    fsp_err_t err = FSP_SUCCESS;
    if (s_result.stage == FLASH_TEST_UNLOCK_WAIT)
    {
        /* Volatile status writes do not assert BUSY; allow a refresh margin first. */
        if ((uint32_t)(now_ms - s_started) < 3U) { return; }
        /* Nonvolatile WRSR can remain BUSY. Only 05h is polled until ready;
         * JEDEC/status snapshot commands must not be issued during that write. */
        if (s_nonvolatile)
        {
            uint8_t sr1;
            err = w25q64_read_status(&sr1);
            if (err != FSP_SUCCESS) { fail(err, now_ms); return; }
            if ((uint32_t)(now_ms - s_started) >= 1000U) { fail(FSP_ERR_TIMEOUT, now_ms); return; }
            if ((sr1 & 1U) != 0U) { return; }
            if ((sr1 & 2U) != 0U) { fail(FSP_ERR_WRITE_FAILED, now_ms); return; }
        }
        w25q64_info_t after;
        err = w25q64_read_info(&after);
        debug_port_printf("[RW] After unlock read=%u: SR1=%02X SR2=%02X SR3=%02X\r\n",
                          (unsigned)err, (unsigned)after.sr1, (unsigned)after.sr2, (unsigned)after.sr3);
        debug_port_printf("[RW] Expected SR1(mask FC)=%02X SR2=%02X SR3=%02X\r\n",
                          (unsigned)(s_before.sr1 & 0xE0U), (unsigned)s_before.sr2, (unsigned)s_before.sr3);
        if (err == FSP_SUCCESS)
        {
            debug_port_printf("[RW] BP=%u SRP=%u SRL=%u CMP=%u WPS=%u QE=%u BUSY=%u\r\n",
                              (unsigned)((after.sr1 >> 2) & 7U), (unsigned)(after.sr1 >> 7),
                              (unsigned)(after.sr2 & 1U), (unsigned)((after.sr2 >> 6) & 1U),
                              (unsigned)((after.sr3 >> 2) & 1U), (unsigned)after.quad_enabled, (unsigned)after.busy);
        }
        if ((err == FSP_SUCCESS) && (((after.sr1 & 0xFCU) != (s_before.sr1 & 0xE0U)) ||
            (after.sr2 != s_before.sr2) || (after.sr3 != s_before.sr3) || after.busy))
        {
            debug_port_printf("[RW] Unlock verification mismatch: chip erase was NOT sent.\r\n");
            err = FSP_ERR_WRITE_FAILED;
        }
        if (err == FSP_SUCCESS)
        {
            debug_port_printf("[RW] Unlock verified: SR1=%02X SR2=%02X SR3=%02X; QE preserved.\r\n",
                              (unsigned)after.sr1, (unsigned)after.sr2, (unsigned)after.sr3);
            err = w25q64_chip_erase_begin();
        }
        if (err == FSP_SUCCESS) { set_stage(FLASH_TEST_ERASE_WAIT, now_ms); }
    }
    else if ((s_result.stage == FLASH_TEST_ERASE_WAIT) || (s_result.stage == FLASH_TEST_PROGRAM_WAIT))
    {
        uint32_t timeout = s_result.stage == FLASH_TEST_ERASE_WAIT ? 240000U : 1000U;
        if ((uint32_t)(now_ms - s_started) >= timeout) { fail(FSP_ERR_TIMEOUT, now_ms); return; }
        if ((uint32_t)(now_ms - s_polled) < 10U) { return; }
        s_polled = now_ms;
        uint8_t sr1;
        err = w25q64_read_status(&sr1);
        if ((err == FSP_SUCCESS) && (s_result.stage == FLASH_TEST_ERASE_WAIT) &&
            ((sr1 & 1U) != 0U) && ((uint32_t)(now_ms - s_reported) >= 1000U))
        {
            s_reported = now_ms;
            debug_port_printf("[RW] Erase BUSY, elapsed %u s\r\n", (unsigned)((now_ms - s_started) / 1000U));
        }
        if ((err == FSP_SUCCESS) && ((sr1 & 1U) == 0U))
        {
            if ((sr1 & 2U) != 0U) { err = FSP_ERR_WRITE_FAILED; }
            else if (s_result.stage == FLASH_TEST_ERASE_WAIT)
            { s_result.offset = 0U; set_stage(FLASH_TEST_BLANK_CHECK, now_ms); }
            else
            {
                s_written += s_page_length;
                set_stage(FLASH_TEST_PROGRAM, now_ms);
            }
        }
    }
    else if ((s_result.stage == FLASH_TEST_BLANK_CHECK) || (s_result.stage == FLASH_TEST_VERIFY))
    {
        /* Scan the whole device, not just the programmed bytes. This also catches stray writes. */
        err = w25q64_read(s_result.offset, s_buffer, sizeof(s_buffer));
        if (err == FSP_SUCCESS)
        {
            for (uint32_t i = 0U; i < sizeof(s_buffer); ++i)
            {
                uint8_t expected = s_result.stage == FLASH_TEST_BLANK_CHECK ? 0xFFU : expected_byte(s_result.offset + i);
                if (s_buffer[i] != expected)
                {
                    s_result.offset += i; s_result.expected = expected; s_result.actual = s_buffer[i];
                    fail(FSP_ERR_INVALID_DATA, now_ms); return;
                }
            }
            s_result.offset += sizeof(s_buffer);
            if ((s_result.offset % 0x100000U) == 0U)
            { ++s_result.revision; debug_port_printf("[RW] Checked %u / 8 MiB\r\n", (unsigned)(s_result.offset / 0x100000U)); }
            if (s_result.offset == W25Q64_CAPACITY)
            {
                if (s_result.stage == FLASH_TEST_BLANK_CHECK)
                { s_written = 0U; set_stage(FLASH_TEST_PROGRAM, now_ms); }
                else
                {
                    set_stage(FLASH_TEST_PASS, now_ms);
                    debug_port_printf("[RW] PASS: all 8MiB erased; 1280 test bytes programmed; all 8MiB verified.\r\n");
                    debug_port_printf("[RW] BP update: %s. Data pattern remains; no wear leveling claimed.\r\n",
                                      s_nonvolatile ? "persistent across reset/power loss" : "volatile; original protection returns after reset/power loss");
                }
            }
        }
    }
    else if (s_result.stage == FLASH_TEST_PROGRAM)
    {
        if (s_written == TEST_LENGTH + W25Q64_PAGE_SIZE)
        { s_result.offset = 0U; set_stage(FLASH_TEST_VERIFY, now_ms); return; }
        uint32_t address = s_written < TEST_LENGTH ? TEST_FIRST + s_written : TEST_LAST + s_written - TEST_LENGTH;
        uint32_t remaining = s_written < TEST_LENGTH ? TEST_LENGTH - s_written : TEST_LENGTH + W25Q64_PAGE_SIZE - s_written;
        s_page_length = W25Q64_PAGE_SIZE - address % W25Q64_PAGE_SIZE;
        if (s_page_length > remaining) { s_page_length = remaining; }
        for (uint32_t i = 0U; i < s_page_length; ++i) { s_buffer[i] = expected_byte(address + i); }
        s_result.offset = address;
        err = w25q64_program_page_begin(address, s_buffer, s_page_length);
        if (err == FSP_SUCCESS) { set_stage(FLASH_TEST_PROGRAM_WAIT, now_ms); }
    }
    if (err != FSP_SUCCESS) { fail(err, now_ms); }
}
