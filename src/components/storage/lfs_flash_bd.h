#ifndef LFS_FLASH_BD_H_
#define LFS_FLASH_BD_H_
/* Keep third-party inline conversion warnings out of application diagnostics. */
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#endif
#include "vendor/littlefs/lfs.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#include "components/flash/w25q64.h"
/* Logical block zero is physical offset zero. The last 64 KiB is reserved. */
#define POCKET_FS_OFFSET (0UL)
#define POCKET_FS_SIZE (0x7F0000UL)
#define POCKET_FS_CACHE_SIZE (256U)
const struct lfs_config * lfs_flash_bd_config(void);
fsp_err_t lfs_flash_bd_open(void);
/* Explicit write intent: volatile BP unlock, then verify every preserved bit. */
fsp_err_t lfs_flash_bd_prepare_write(void);
fsp_err_t lfs_flash_bd_last_error(void);
typedef struct { uint32_t read_blocks, programmed_blocks, erased_blocks; } lfs_flash_audit_t;
/* Diagnostic coverage, not persistent erase counters or a wear-leveling layer. */
void lfs_flash_bd_audit_begin(void);
lfs_flash_audit_t lfs_flash_bd_audit(void);
#endif
