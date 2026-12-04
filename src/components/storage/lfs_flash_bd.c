#include "lfs_flash_bd.h"
#include "board/service/background.h"
#include <string.h>

static uint8_t s_read_cache[POCKET_FS_CACHE_SIZE];
static uint8_t s_prog_cache[POCKET_FS_CACHE_SIZE];
static uint8_t s_lookahead[32];
static uint8_t s_verify[POCKET_FS_CACHE_SIZE];
static fsp_err_t s_error;
static bool s_writable, s_faulted;
#define AUDIT_BYTES ((POCKET_FS_SIZE / W25Q64_SECTOR_SIZE + 7U) / 8U)
static uint8_t s_read_map[AUDIT_BYTES], s_prog_map[AUDIT_BYTES], s_erase_map[AUDIT_BYTES];
static lfs_flash_audit_t s_audit;
static bool s_audit_enabled;

void lfs_flash_bd_audit_begin(void)
{
    memset(s_read_map, 0, sizeof(s_read_map)); memset(s_prog_map, 0, sizeof(s_prog_map));
    memset(s_erase_map, 0, sizeof(s_erase_map)); s_audit = (lfs_flash_audit_t){0}; s_audit_enabled = true;
}
lfs_flash_audit_t lfs_flash_bd_audit(void) { return s_audit; }
static void audit_mark(uint8_t * map, uint32_t * count, lfs_block_t block)
{
    if (!s_audit_enabled) { return; }
    uint8_t mask = (uint8_t)(1U << (block % 8U));
    if ((map[block / 8U] & mask) == 0U) { map[block / 8U] |= mask; ++*count; }
}

static int record(fsp_err_t err)
{
    s_error = err;
    /* Stop issuing commands after an I/O fault. Reboot and inspect BUSY first. */
    if (err != FSP_SUCCESS) { s_faulted = true; s_writable = false; }
    return err == FSP_SUCCESS ? LFS_ERR_OK : LFS_ERR_IO;
}

static fsp_err_t wait_ready(uint32_t timeout_ms)
{
    for (uint32_t elapsed = 0U; elapsed <= timeout_ms; ++elapsed)
    {
        background_service_poll();
        uint8_t status;
        fsp_err_t err = w25q64_read_status(&status);
        if (err != FSP_SUCCESS) { return err; }
        if ((status & 1U) == 0U) { return FSP_SUCCESS; }
        if (elapsed != timeout_ms) { R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MILLISECONDS); }
    }
    return FSP_ERR_TIMEOUT;
}

static bool valid(const struct lfs_config * c, lfs_block_t block, lfs_off_t off, lfs_size_t size)
{
    return !s_faulted && block < c->block_count && off <= c->block_size &&
           size != 0U && size <= c->block_size - off && off % 16U == 0U && size % 16U == 0U;
}

static int bd_read(const struct lfs_config * c, lfs_block_t block, lfs_off_t off, void * data, lfs_size_t size)
{
    if (!data || !valid(c, block, off, size)) { return s_faulted ? LFS_ERR_IO : LFS_ERR_INVAL; }
    background_service_poll();
    int err = record(w25q64_read(POCKET_FS_OFFSET + block * c->block_size + off, data, size));
    if (err == 0) { audit_mark(s_read_map, &s_audit.read_blocks, block); }
    return err;
}

static int bd_prog(const struct lfs_config * c, lfs_block_t block, lfs_off_t off, const void * data, lfs_size_t size)
{
    if (!data || !valid(c, block, off, size)) { return s_faulted ? LFS_ERR_IO : LFS_ERR_INVAL; }
    if (!s_writable) { return LFS_ERR_IO; }
    uint32_t address = POCKET_FS_OFFSET + block * c->block_size + off;
    const uint8_t * source = data;
    /* Split at physical page boundaries even if littlefs changes cache sizes. */
    while (size != 0U)
    {
        uint32_t n = W25Q64_PAGE_SIZE - address % W25Q64_PAGE_SIZE;
        if (n > size) { n = size; }
        fsp_err_t err = w25q64_program_page_begin(address, source, n);
        if (err == FSP_SUCCESS) { err = wait_ready(20U); }
        if (err == FSP_SUCCESS) { err = w25q64_read(address, s_verify, n); }
        if (err == FSP_SUCCESS && memcmp(source, s_verify, n) != 0) { err = FSP_ERR_WRITE_FAILED; }
        if (record(err) != 0) { return LFS_ERR_IO; }
        audit_mark(s_prog_map, &s_audit.programmed_blocks, block);
        address += n; source += n; size -= n;
    }
    return 0;
}

static int bd_erase(const struct lfs_config * c, lfs_block_t block)
{
    if (s_faulted) { return LFS_ERR_IO; }
    if (block >= c->block_count) { return LFS_ERR_INVAL; }
    if (!s_writable) { return LFS_ERR_IO; }
    uint32_t address = POCKET_FS_OFFSET + block * c->block_size;
    fsp_err_t err = w25q64_sector_erase_begin(address);
    if (err == FSP_SUCCESS) { err = wait_ready(1000U); }
    /* A transport success is not proof that protection allowed the erase. */
    for (uint32_t off = 0U; off < c->block_size && err == FSP_SUCCESS; off += sizeof(s_verify))
    {
        err = w25q64_read(address + off, s_verify, sizeof(s_verify));
        for (uint32_t i = 0U; i < sizeof(s_verify) && err == FSP_SUCCESS; ++i)
        { if (s_verify[i] != 0xFFU) { err = FSP_ERR_ERASE_FAILED; } }
    }
    if (err == FSP_SUCCESS) { audit_mark(s_erase_map, &s_audit.erased_blocks, block); }
    return record(err);
}

static int bd_sync(const struct lfs_config * c)
{
    (void)c;
    return s_faulted ? LFS_ERR_IO : record(wait_ready(1000U));
}

static const struct lfs_config s_config =
{
    .read = bd_read, .prog = bd_prog, .erase = bd_erase, .sync = bd_sync,
    .read_size = 16U, .prog_size = 16U, .block_size = W25Q64_SECTOR_SIZE,
    .block_count = POCKET_FS_SIZE / W25Q64_SECTOR_SIZE,
    .block_cycles = 500, .cache_size = POCKET_FS_CACHE_SIZE,
    .lookahead_size = sizeof(s_lookahead), .read_buffer = s_read_cache,
    .prog_buffer = s_prog_cache, .lookahead_buffer = s_lookahead,
};

const struct lfs_config * lfs_flash_bd_config(void) { return &s_config; }
fsp_err_t lfs_flash_bd_last_error(void) { return s_error; }

fsp_err_t lfs_flash_bd_open(void)
{
    if (s_faulted) { return s_error; }
    fsp_err_t err = w25q64_init();
    if (err == FSP_SUCCESS) { err = wait_ready(1000U); }
    w25q64_info_t info;
    if (err == FSP_SUCCESS) { err = w25q64_read_info(&info); }
    (void)record(err);
    return err;
}

fsp_err_t lfs_flash_bd_prepare_write(void)
{
    if (s_faulted) { return s_error; }
    w25q64_info_t before, after;
    fsp_err_t err = w25q64_read_info(&before);
    if (err == FSP_SUCCESS && before.busy) { err = FSP_ERR_IN_USE; }
    if (err == FSP_SUCCESS) { err = w25q64_unlock_begin(&before); }
    /* Volatile status writes require recovery time even when BUSY stays clear. */
    if (err == FSP_SUCCESS) { R_BSP_SoftwareDelay(3U, BSP_DELAY_UNITS_MILLISECONDS); err = wait_ready(20U); }
    if (err == FSP_SUCCESS) { err = w25q64_read_info(&after); }
    if (err == FSP_SUCCESS && (((after.sr1 & 0xFCU) != (before.sr1 & 0xE0U)) ||
        after.sr2 != before.sr2 || after.sr3 != before.sr3 || after.busy))
    { err = FSP_ERR_WRITE_FAILED; }
    (void)record(err);
    s_writable = err == FSP_SUCCESS;
    return err;
}
