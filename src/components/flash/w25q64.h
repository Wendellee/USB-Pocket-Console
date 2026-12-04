#ifndef W25Q64_H_
#define W25Q64_H_
#include "bsp_api.h"
typedef struct
{
    uint8_t jedec[3];
    uint8_t sr1, sr2, sr3;
    bool expected_id; /* EF 40 17 identifies the expected family, not the package suffix. */
    bool busy, write_enabled, quad_enabled;
} w25q64_info_t;
fsp_err_t w25q64_init(void);
fsp_err_t w25q64_read_info(w25q64_info_t * info);
#define W25Q64_CAPACITY (0x800000UL)
#define W25Q64_PAGE_SIZE (256U)
#define W25Q64_SECTOR_SIZE (4096U)
fsp_err_t w25q64_read_status(uint8_t * sr1);
/* Only exercise WEL with 06h/04h; never program/erase or write status bits. */
fsp_err_t w25q64_check_write_enable(uint8_t * before, uint8_t * enabled, uint8_t * disabled);
fsp_err_t w25q64_read(uint32_t offset, uint8_t * data, uint32_t length);
/* Begin functions launch operations; the caller must poll BUSY with a deadline. */
fsp_err_t w25q64_unlock_begin(const w25q64_info_t * before);
/* Persistent BP update; uses 06h and compatible 01h + SR1 + unchanged SR2. */
fsp_err_t w25q64_unlock_nonvolatile_begin(const w25q64_info_t * before);
fsp_err_t w25q64_chip_erase_begin(void);
/* 20h, three address bytes; offset must identify a complete aligned sector. */
fsp_err_t w25q64_sector_erase_begin(uint32_t offset);
fsp_err_t w25q64_program_page_begin(uint32_t offset, const uint8_t * data, uint32_t length);
#endif
