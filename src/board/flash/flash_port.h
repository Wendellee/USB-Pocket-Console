#ifndef FLASH_PORT_H_
#define FLASH_PORT_H_
#include "bsp_api.h"
fsp_err_t flash_port_init(void);
/* Main-loop only. Command and reply share one uninterrupted CS transaction. */
fsp_err_t flash_port_read_register(uint8_t command, uint8_t * data, uint32_t length);
/* Main-loop transaction. A reply keeps CS low between TX and RX. */
fsp_err_t flash_port_transfer(const uint8_t * tx, uint32_t tx_length, uint8_t * rx, uint32_t rx_length);
#endif
