#include "flash_port.h"
#include "hal_data.h"
#include <stddef.h>

static bool s_open;
static bool s_active;

static bool flash_port_context_valid(void)
{
    return (__get_IPSR() == 0U) && (__get_PRIMASK() == 0U) &&
           (__get_BASEPRI() == 0U) && (__get_FAULTMASK() == 0U);
}

fsp_err_t flash_port_init(void)
{
    if (!flash_port_context_valid()) { return FSP_ERR_INVALID_CALL; }
    if (s_active) { return FSP_ERR_IN_USE; }
    if (s_open) { return FSP_SUCCESS; }
    fsp_err_t err = R_QSPI_Open(&g_qspi_flash_ctrl, &g_qspi_flash_cfg);
    if (err == FSP_SUCCESS)
    {
        /* RA6M5 hardware manual, QIO2/QIO3 state table:
         * in Standard/Dual SPI, QIO2 drives SFMPMD.SFMWPL, initially LOW.
         * FSP Open clears SFMPMD. Release the active-low WP signal before
         * any status-register write. GPIO drive strength does not set this level.
         * Configure only in ROM access mode, outside a direct transaction. */
        R_QSPI->SFMPMD |= R_QSPI_SFMPMD_SFMWPL_Msk;
        __DSB();
    }
    s_open = err == FSP_SUCCESS;
    return err;
}

fsp_err_t flash_port_read_register(uint8_t command, uint8_t * data, uint32_t length)
{
    if (!(((command == 0x9FU) && (length == 3U)) ||
          (((command == 0x05U) || (command == 0x35U) || (command == 0x15U)) && (length == 1U))))
    { return FSP_ERR_INVALID_ARGUMENT; }
    return flash_port_transfer(&command, 1U, data, length);
}

fsp_err_t flash_port_transfer(const uint8_t * tx, uint32_t tx_length, uint8_t * rx, uint32_t rx_length)
{
    if (!flash_port_context_valid()) { return FSP_ERR_INVALID_CALL; }
    if ((tx == NULL) || (tx_length == 0U) || ((rx_length != 0U) && (rx == NULL)))
    { return FSP_ERR_INVALID_ARGUMENT; }
    if (!s_open) { return FSP_ERR_NOT_OPEN; }
    if (s_active) { return FSP_ERR_IN_USE; }
    s_active = true;
    /* A write-only transaction must release CS to launch erase/program. */
    fsp_err_t err = R_QSPI_DirectWrite(&g_qspi_flash_ctrl, tx, tx_length, rx_length != 0U);
    if ((err == FSP_SUCCESS) && (rx_length != 0U)) { err = R_QSPI_DirectRead(&g_qspi_flash_ctrl, rx, rx_length); }
    if (err != FSP_SUCCESS)
    {
        /* Leave no unfinished direct transaction for a later mapped read. */
        (void)R_QSPI_Close(&g_qspi_flash_ctrl);
        s_open = false;
    }
    s_active = false;
    return err;
}
