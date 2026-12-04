#include "w25q64.h"
#include "board/flash/flash_port.h"
#include <stddef.h>

fsp_err_t w25q64_init(void) { return flash_port_init(); }

fsp_err_t w25q64_read_info(w25q64_info_t * info)
{
    if (info == NULL) { return FSP_ERR_INVALID_POINTER; }
    *info = (w25q64_info_t){0};
    fsp_err_t err = flash_port_read_register(0x9FU, info->jedec, 3U);
    if (err != FSP_SUCCESS) { return err; }
    info->expected_id = (info->jedec[0] == 0xEFU) && (info->jedec[1] == 0x40U) && (info->jedec[2] == 0x17U);
    /* An API success does not prove that a responding flash exists on the bus.
     * Do not interpret vendor-specific status bytes after an unexpected ID. */
    if (!info->expected_id) { return FSP_ERR_INVALID_DATA; }
    err = flash_port_read_register(0x05U, &info->sr1, 1U);
    if (err == FSP_SUCCESS) { err = flash_port_read_register(0x35U, &info->sr2, 1U); }
    if (err == FSP_SUCCESS) { err = flash_port_read_register(0x15U, &info->sr3, 1U); }
    if (err == FSP_SUCCESS)
    {
        info->busy = (info->sr1 & 0x01U) != 0U;
        info->write_enabled = (info->sr1 & 0x02U) != 0U;
        info->quad_enabled = (info->sr2 & 0x02U) != 0U;
    }
    return err;
}

/* One owner in the bare-metal main loop; never call these APIs from an ISR. */
static fsp_err_t w25q64_ready(void)
{
    uint8_t sr1;
    fsp_err_t err = w25q64_read_status(&sr1);
    return err != FSP_SUCCESS ? err : (sr1 & 1U) ? FSP_ERR_IN_USE : FSP_SUCCESS;
}

fsp_err_t w25q64_read_status(uint8_t * sr1)
{ return flash_port_read_register(0x05U, sr1, 1U); }

fsp_err_t w25q64_check_write_enable(uint8_t * before, uint8_t * enabled, uint8_t * disabled)
{
    if ((before == NULL) || (enabled == NULL) || (disabled == NULL)) { return FSP_ERR_INVALID_POINTER; }
    *before = 0U; *enabled = 0U; *disabled = 0U;
    fsp_err_t err = w25q64_read_status(before);
    if (err != FSP_SUCCESS) { return err; }
    if ((*before & 1U) != 0U) { return FSP_ERR_IN_USE; }
    uint8_t command = 0x06U;
    err = flash_port_transfer(&command, 1U, NULL, 0U);
    if (err == FSP_SUCCESS) { err = w25q64_read_status(enabled); }
    /* Always attempt WRDI after WREN, even when the diagnostic read failed. */
    command = 0x04U;
    fsp_err_t cleanup = flash_port_transfer(&command, 1U, NULL, 0U);
    if (cleanup == FSP_SUCCESS) { cleanup = w25q64_read_status(disabled); }
    if (err != FSP_SUCCESS) { return err; }
    if (cleanup != FSP_SUCCESS) { return cleanup; }
    return (((*enabled & 3U) == 2U) && ((*disabled & 3U) == 0U)) ? FSP_SUCCESS : FSP_ERR_WRITE_FAILED;
}

fsp_err_t w25q64_read(uint32_t offset, uint8_t * data, uint32_t length)
{
    if ((data == NULL) || (length == 0U) || (offset >= W25Q64_CAPACITY) || (length > W25Q64_CAPACITY - offset))
    { return FSP_ERR_INVALID_ARGUMENT; }
    fsp_err_t err = w25q64_ready();
    if (err != FSP_SUCCESS) { return err; }
    uint8_t tx[4] = {0x03U, (uint8_t)(offset >> 16), (uint8_t)(offset >> 8), (uint8_t)offset};
    return flash_port_transfer(tx, 4U, data, length);
}

fsp_err_t w25q64_unlock_begin(const w25q64_info_t * before)
{
    if ((before == NULL) || !before->expected_id) { return FSP_ERR_INVALID_ARGUMENT; }
    /* This implementation handles BP-based protection only. Never alter OTP,
     * CMP, WPS, QE, or a locked status register by copying a fixed constant. */
    if (((before->sr2 & 0x41U) != 0U) || ((before->sr3 & 0x04U) != 0U))
    { return FSP_ERR_UNSUPPORTED; }
    fsp_err_t err = w25q64_ready();
    if (err != FSP_SUCCESS) { return err; }
    uint8_t command = 0x50U;
    err = flash_port_transfer(&command, 1U, NULL, 0U);
    if (err != FSP_SUCCESS) { return err; }
    /* Volatile SR1 write: protection returns to its nonvolatile value after reset/power loss.
     * Keep SRP/TB/SEC unchanged; clear only BP2:BP0. SR2 (including QE) is untouched. */
    uint8_t tx[2] = {0x01U, (uint8_t)(before->sr1 & 0xE0U)};
    return flash_port_transfer(tx, 2U, NULL, 0U);
}

static fsp_err_t w25q64_write_enable(void)
{
    fsp_err_t err = w25q64_ready();
    if (err != FSP_SUCCESS) { return err; }
    uint8_t command = 0x06U, sr1;
    err = flash_port_transfer(&command, 1U, NULL, 0U);
    if (err == FSP_SUCCESS) { err = w25q64_read_status(&sr1); }
    if ((err == FSP_SUCCESS) && ((sr1 & 2U) == 0U)) { err = FSP_ERR_WRITE_FAILED; }
    return err;
}

fsp_err_t w25q64_unlock_nonvolatile_begin(const w25q64_info_t * before)
{
    if ((before == NULL) || !before->expected_id) { return FSP_ERR_INVALID_ARGUMENT; }
    if (((before->sr2 & 0x41U) != 0U) || ((before->sr3 & 4U) != 0U)) { return FSP_ERR_UNSUPPORTED; }
    if ((before->sr1 & 0x1CU) == 0U) { return w25q64_ready(); }
    fsp_err_t err = w25q64_write_enable();
    if (err != FSP_SUCCESS) { return err; }
    /* Preserve the second byte explicitly: legacy parts may clear QE/CMP if
     * 01h is terminated after only SR1. Never invent new OTP lock bits. */
    uint8_t tx[3] = {0x01U, (uint8_t)(before->sr1 & 0xE0U), before->sr2};
    return flash_port_transfer(tx, 3U, NULL, 0U);
}

fsp_err_t w25q64_chip_erase_begin(void)
{
    w25q64_info_t info;
    fsp_err_t err = w25q64_read_info(&info);
    if (err != FSP_SUCCESS) { return err; }
    if (((info.sr1 & 0x1CU) != 0U) || ((info.sr2 & 0x40U) != 0U) || ((info.sr3 & 4U) != 0U))
    { return FSP_ERR_WRITE_FAILED; }
    err = w25q64_write_enable();
    if (err != FSP_SUCCESS) { return err; }
    uint8_t command = 0xC7U;
    return flash_port_transfer(&command, 1U, NULL, 0U);
}

fsp_err_t w25q64_sector_erase_begin(uint32_t offset)
{
    if ((offset % W25Q64_SECTOR_SIZE != 0U) ||
        (offset > W25Q64_CAPACITY - W25Q64_SECTOR_SIZE))
    { return FSP_ERR_INVALID_ARGUMENT; }
    fsp_err_t err = w25q64_write_enable();
    if (err != FSP_SUCCESS) { return err; }
    uint8_t tx[4] = {0x20U, (uint8_t)(offset >> 16), (uint8_t)(offset >> 8), (uint8_t)offset};
    return flash_port_transfer(tx, sizeof(tx), NULL, 0U);
}

fsp_err_t w25q64_program_page_begin(uint32_t offset, const uint8_t * data, uint32_t length)
{
    if ((data == NULL) || (length == 0U) || (length > W25Q64_PAGE_SIZE) ||
        (offset >= W25Q64_CAPACITY) || (length > W25Q64_CAPACITY - offset) ||
        (length > W25Q64_PAGE_SIZE - offset % W25Q64_PAGE_SIZE))
    { return FSP_ERR_INVALID_ARGUMENT; }
    fsp_err_t err = w25q64_write_enable();
    if (err != FSP_SUCCESS) { return err; }
    static uint8_t tx[4U + W25Q64_PAGE_SIZE];
    tx[0] = 0x02U; tx[1] = (uint8_t)(offset >> 16); tx[2] = (uint8_t)(offset >> 8); tx[3] = (uint8_t)offset;
    for (uint32_t i = 0U; i < length; ++i) { tx[4U + i] = data[i]; }
    return flash_port_transfer(tx, 4U + length, NULL, 0U);
}
