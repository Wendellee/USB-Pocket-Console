#include "flash_demo.h"
#include "flash_write_demo.h"
#include "board/debug/debug_port.h"
#include "ui/widgets/ui_label.h"
#include "ui/gfx/fonts/ui_fonts.h"


static flash_demo_result_t s_result;
const flash_demo_result_t * flash_demo_result(void) { return &s_result; }

void flash_demo_run(void)
{
    uint32_t runs = s_result.runs + 1U;
    s_result = (flash_demo_result_t){.runs = runs, .read_result = FSP_ERR_NOT_OPEN};
    debug_port_printf("\r\n[FLASH] Read-only probe #%u; QSPI 10 MHz, Extended SPI\r\n", (unsigned)runs);
    s_result.open_result = w25q64_init();
    debug_port_printf("[FLASH] Open: %u\r\n", (unsigned)s_result.open_result);
    if (s_result.open_result == FSP_SUCCESS)
    {
        s_result.read_result = w25q64_read_info(&s_result.info);
        const w25q64_info_t * p = &s_result.info;
        debug_port_printf("[FLASH] JEDEC: %02X %02X %02X (expected EF 40 17)\r\n",
                          (unsigned)p->jedec[0], (unsigned)p->jedec[1], (unsigned)p->jedec[2]);
        debug_port_printf("[FLASH] Read result: %u; expected family: %u\r\n",
                          (unsigned)s_result.read_result, (unsigned)p->expected_id);
        if (s_result.read_result == FSP_SUCCESS)
        {
            debug_port_printf("[FLASH] SR1=%02X SR2=%02X SR3=%02X\r\n",
                              (unsigned)p->sr1, (unsigned)p->sr2, (unsigned)p->sr3);
            debug_port_printf("[FLASH] BUSY=%u WEL=%u QE=%u BP[2:0]=%u\r\n",
                              (unsigned)p->busy, (unsigned)p->write_enabled, (unsigned)p->quad_enabled,
                              (unsigned)((p->sr1 >> 2) & 7U));
            debug_port_printf("[FLASH] ID/status probe PASS. Array read/write is NOT tested.\r\n");
        }
        else { debug_port_printf("[FLASH] FAIL: check supply, CS/CLK/IO wiring and exact chip model.\r\n"); }
    }
    debug_port_printf("[FLASH] This probe uses read commands only.\r\n");
    debug_port_printf("[RTT] Send f to repeat; LCD: Help > Flash probe (re-enter to refresh).\r\n");
    debug_port_printf("[RTT] Send E to unlock + ERASE ALL 8MiB + program/readback test.\r\n");
    debug_port_printf("[RTT] Send W for WREN/WRDI latch diagnosis only (no erase/program).\r\n");
    debug_port_printf("[RTT] Send N for PERSISTENT BP unlock + ERASE ALL 8MiB + program/readback test.\r\n");
}

void flash_demo_poll(uint32_t now_ms)
{
    int key = debug_port_get_key();
    if (key == 'W')
    {
        if (flash_write_active()) { debug_port_printf("[WEL] Test busy; command ignored.\r\n"); }
        else
        {
            uint8_t before = 0U, enabled = 0U, disabled = 0U;
            fsp_err_t err = w25q64_init();
            if (err == FSP_SUCCESS) { err = w25q64_check_write_enable(&before, &enabled, &disabled); }
            debug_port_printf("[WEL] result=%u SR1 before=%02X after06=%02X after04=%02X\r\n",
                              (unsigned)err, (unsigned)before, (unsigned)enabled, (unsigned)disabled);
            debug_port_printf("[WEL] Expect WEL 0 -> 1 -> 0; BP unchanged. No status write/erase/program.\r\n");
        }
    }
    if (key == 'E') { flash_write_start(now_ms); }
    if (key == 'N') { flash_write_start_nonvolatile(now_ms); }
    if ((key == 'f') || (key == 'F'))
    {
        if (!flash_write_active()) { flash_demo_run(); }
        else { debug_port_printf("[RW] %s offset=0x%06X\r\n", flash_write_stage_name(), (unsigned)flash_write_result()->offset); }
    }
    flash_test_stage_t before = flash_write_result()->stage;
    flash_write_update(now_ms);
    if ((before != FLASH_TEST_PASS) && (flash_write_result()->stage == FLASH_TEST_PASS))
    { flash_demo_run(); /* Refresh the LCD status snapshot after a successful test. */ }
}

/* Fixed-width hex avoids printf's library stack usage in the LCD draw path. */
static void hex_byte(char * output, uint8_t value)
{
    static const char digits[] = "0123456789ABCDEF";
    output[0] = digits[value >> 4]; output[1] = digits[value & 15U];
}

fsp_err_t flash_demo_draw(void)
{
    char line[32] = "Open:0000 Read:0000";
    const w25q64_info_t * p = &s_result.info;
    hex_byte(&line[5], (uint8_t)((unsigned)s_result.open_result >> 8));
    hex_byte(&line[7], (uint8_t)s_result.open_result);
    hex_byte(&line[15], (uint8_t)((unsigned)s_result.read_result >> 8));
    hex_byte(&line[17], (uint8_t)s_result.read_result);
    fsp_err_t err = ui_label_draw(ui_font_11(), line, 5, 39, 123U, 0xFFFFU, 0U);
    if (err != FSP_SUCCESS) { return err; }
    char id[] = "ID:00 00 00";
    hex_byte(&id[3], p->jedec[0]); hex_byte(&id[6], p->jedec[1]); hex_byte(&id[9], p->jedec[2]);
    err = ui_label_draw(ui_font_11(), id, 5, 56, 123U, 0xFFFFU, 0U);
    if (err != FSP_SUCCESS) { return err; }
    char status[] = "SR:00 00 00";
    hex_byte(&status[3], p->sr1); hex_byte(&status[6], p->sr2); hex_byte(&status[9], p->sr3);
    err = ui_label_draw(ui_font_11(), status, 5, 73, 123U, 0xFFFFU, 0U);
    if (err != FSP_SUCCESS) { return err; }
    char bits[] = "B:0 W:0 Q:0";
    bits[2] = p->busy ? '1' : '0'; bits[6] = p->write_enabled ? '1' : '0'; bits[10] = p->quad_enabled ? '1' : '0';
    err = ui_label_draw(ui_font_11(), bits, 5, 90, 123U, 0xFFFFU, 0U);
    if (err != FSP_SUCCESS) { return err; }
    const flash_write_result_t * test = flash_write_result();
    const char * text = test->stage == FLASH_TEST_IDLE ?
        (s_result.read_result == FSP_SUCCESS ? "ID/status: PASS" : "Probe FAIL (RTT)") : flash_write_stage_name();
    return ui_label_draw(ui_font_11(), text, 5, 115, 123U,
                         test->stage == FLASH_TEST_FAILED ? 0xF800U : 0x07E0U, 0U);
}
