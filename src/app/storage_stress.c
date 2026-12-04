#include "storage_stress.h"
#include "app_storage_internal.h"
#include "board/debug/debug_port.h"
#include <string.h>

/* 92% of the filesystem is >90% of the complete 8 MiB chip. Leave space for
 * metadata and copy-on-write. This is payload coverage, not all-address proof. */
#define STRESS_TARGET ((((POCKET_FS_SIZE / 100U) * 92U + 511U) / 512U) * 512U)
#define CHIP_BLOCKS (W25Q64_CAPACITY / W25Q64_SECTOR_SIZE)
#define STRESS_PATH "/pocket-stress.bin"
static storage_stress_status_t s_status;
static lfs_t * s_fs;
static lfs_file_t s_file;
static uint8_t s_cache[256], s_data[512];
static const struct lfs_file_config s_file_config = {.buffer = s_cache};
static bool s_file_open;
static uint32_t s_percent;

bool storage_stress_active(void)
{ return s_status.stage == STORAGE_STRESS_WRITE || s_status.stage == STORAGE_STRESS_VERIFY; }
const storage_stress_status_t * storage_stress_status(void) { return &s_status; }

static uint8_t header_byte(uint32_t offset, uint32_t round)
{
    static const uint8_t magic[8] = {'P','K','S','T','R','S','0','1'};
    if (offset < 8U) { return magic[offset]; }
    uint32_t word = offset < 12U ? 1U : offset < 16U ? round : offset < 20U ? STRESS_TARGET :
                    offset < 24U ? ~STRESS_TARGET : ~round;
    return (uint8_t)(word >> ((offset % 4U) * 8U));
}
static uint32_t header_hash(uint32_t round)
{
    uint32_t hash = 2166136261UL;
    for (uint32_t i = 0U; i < 28U; ++i) { hash = (hash ^ header_byte(i, round)) * 16777619UL; }
    return hash;
}
static uint8_t expected_byte(uint32_t offset, uint32_t round)
{
    if (offset < 28U) { return header_byte(offset, round); }
    if (offset < 32U) { return (uint8_t)(header_hash(round) >> ((offset % 4U) * 8U)); }
    if (round < 2U) { return round == 0U ? 0U : 0xFFU; }
    /* Address-dependent word pattern detects aliasing and byte-order mistakes. */
    uint32_t x = (offset / 4U) ^ 0x6D2B79F5UL;
    x ^= x >> 16; x *= 0x7FEB352DUL; x ^= x >> 15; x *= 0x846CA68BUL; x ^= x >> 16;
    return (uint8_t)(x >> ((offset % 4U) * 8U));
}
static int close_file(bool sync)
{
    if (!s_file_open) { return 0; }
    int err = sync ? lfs_file_sync(s_fs, &s_file) : 0;
    int closed = lfs_file_close(s_fs, &s_file); s_file_open = false;
    return err != 0 ? err : closed;
}
static int finish(int err, bool cancelled)
{
    int closed = close_file(false);
    if (err == 0) { err = closed; }
    s_status.error = err;
    s_status.stage = cancelled ? STORAGE_STRESS_CANCELLED : err != 0 ? STORAGE_STRESS_FAILED : STORAGE_STRESS_PASS;
    lfs_flash_audit_t audit = lfs_flash_bd_audit();
    debug_port_printf("[STRESS] %s: error=%d round=%u offset=%u checked=%u mismatches=%u\r\n",
        cancelled ? "CANCELLED" : err ? "FAIL" : "PASS", err, (unsigned)(s_status.round + 1U),
        (unsigned)s_status.offset, (unsigned)s_status.checked_bytes, (unsigned)s_status.mismatches);
    if (!s_status.read_only)
    {
        debug_port_printf("[STRESS] Unique read/program/erase sectors=%u/%u/%u; chip=2048, FS=2032.\r\n",
            (unsigned)audit.read_blocks, (unsigned)audit.programmed_blocks, (unsigned)audit.erased_blocks);
        debug_port_printf("[STRESS] Chip sector coverage: program=%u%% erase=%u%%; reserved 16 sectors excluded.\r\n",
            (unsigned)(audit.programmed_blocks * 100U / CHIP_BLOCKS), (unsigned)(audit.erased_blocks * 100U / CHIP_BLOCKS));
    }
    debug_port_printf("[STRESS] File retained; no auto-format or auto-retry. v:verify retained file, k:delete test file.\r\n");
    app_storage_progress(cancelled ? "Stress CANCELLED" : err ? "Stress FAIL" :
                         s_status.read_only ? "Retained READ PASS" : "Stress 3/3 PASS", s_status.offset, s_status.target);
    app_storage_release(err, err == 0 && !cancelled);
    s_fs = NULL;
    return err;
}
static int open_writer(void)
{
    int err = lfs_remove(s_fs, STRESS_PATH);
    if (err == LFS_ERR_NOENT) { err = 0; }
    if (err == 0) { err = lfs_file_opencfg(s_fs, &s_file, STRESS_PATH,
                                         LFS_O_WRONLY | LFS_O_CREAT | LFS_O_EXCL, &s_file_config); }
    s_file_open = err == 0;
    s_status.offset = 0U; s_status.stage = STORAGE_STRESS_WRITE; s_percent = 101U;
    return err;
}
static int open_reader(bool discover_round)
{
    int err = lfs_file_opencfg(s_fs, &s_file, STRESS_PATH, LFS_O_RDONLY, &s_file_config);
    if (err != 0) { return err; }
    s_file_open = true;
    lfs_soff_t size = lfs_file_size(s_fs, &s_file);
    if (size < 0) { return (int)size; }
    if ((uint32_t)size != STRESS_TARGET) { return LFS_ERR_CORRUPT; }
    lfs_ssize_t count = lfs_file_read(s_fs, &s_file, s_data, 32U);
    if (count < 0) { return (int)count; }
    if (count != 32) { return LFS_ERR_CORRUPT; }
    if (discover_round)
    { s_status.round = (uint32_t)s_data[12] | ((uint32_t)s_data[13] << 8) |
                       ((uint32_t)s_data[14] << 16) | ((uint32_t)s_data[15] << 24); }
    if (s_status.round > 2U) { return LFS_ERR_CORRUPT; }
    for (uint32_t i = 0U; i < 32U; ++i)
    { if (s_data[i] != expected_byte(i, s_status.round)) { return LFS_ERR_CORRUPT; } }
    lfs_soff_t offset = lfs_file_seek(s_fs, &s_file, 0, LFS_SEEK_SET);
    if (offset < 0) { return (int)offset; }
    s_status.offset = 0U; s_status.stage = STORAGE_STRESS_VERIFY; s_percent = 101U;
    return 0;
}

int storage_stress_start(bool read_only)
{
    if (storage_stress_active()) { return LFS_ERR_BADF; }
    s_fs = app_storage_acquire();
    if (s_fs == NULL) { debug_port_printf("[STRESS] Mount first; filesystem owner unavailable.\r\n"); return LFS_ERR_BADF; }
    s_status = (storage_stress_status_t){.target = STRESS_TARGET, .read_only = read_only};
    s_file_open = false;
    if (read_only)
    {
        debug_port_printf("[STRESS] READ-ONLY retained-file check; no unlock/program/erase.\r\n");
        int err = open_reader(true);
        return err == 0 ? 0 : finish(err, false);
    }
    int err = lfs_flash_bd_prepare_write() == FSP_SUCCESS ? 0 : LFS_ERR_IO;
    /* Only the dedicated test file may be replaced. Never format to make room. */
    if (err == 0)
    { err = lfs_remove(s_fs, STRESS_PATH); if (err == LFS_ERR_NOENT) { err = 0; } }
    lfs_ssize_t used = err == 0 ? lfs_fs_size(s_fs) : err;
    if (used < 0) { err = (int)used; }
    else if ((uint32_t)used * 100U > lfs_flash_bd_config()->block_count * 4U)
    { err = LFS_ERR_NOSPC; debug_port_printf("[STRESS] Existing files use >4%%; refuse near-full test. No format.\r\n"); }
    if (err != 0) { return finish(err, false); }
    lfs_flash_bd_audit_begin();
    debug_port_printf("[STRESS] Three rounds: 00, FF, address pattern. %u bytes/round (~92%% FS).\r\n", (unsigned)STRESS_TARGET);
    debug_port_printf("[STRESS] Close -> unmount/remount -> compare ALL bytes each round. x:cancel.\r\n");
    err = open_writer();
    return err == 0 ? 0 : finish(err, false);
}

void storage_stress_update(void)
{
    if (!storage_stress_active()) { return; }
    uint32_t n = s_status.target - s_status.offset;
    if (n > sizeof(s_data)) { n = sizeof(s_data); }
    bool writing = s_status.stage == STORAGE_STRESS_WRITE;
    if (writing)
    { for (uint32_t i = 0U; i < n; ++i) { s_data[i] = expected_byte(s_status.offset + i, s_status.round); } }
    lfs_ssize_t count = writing ? lfs_file_write(s_fs, &s_file, s_data, n) : lfs_file_read(s_fs, &s_file, s_data, n);
    if (count < 0 || (uint32_t)count != n) { (void)finish(count < 0 ? (int)count : LFS_ERR_IO, false); return; }
    if (!writing)
    {
        for (uint32_t i = 0U; i < n; ++i)
        {
            uint8_t expected = expected_byte(s_status.offset + i, s_status.round);
            if (s_data[i] != expected)
            {
                s_status.offset += i; s_status.expected = expected; s_status.actual = s_data[i]; ++s_status.mismatches;
                debug_port_printf("[STRESS] MISMATCH offset=%u expected=%02X actual=%02X\r\n",
                                  (unsigned)s_status.offset, (unsigned)expected, (unsigned)s_status.actual);
                (void)finish(LFS_ERR_CORRUPT, false); return;
            }
        }
        s_status.checked_bytes += n;
    }
    s_status.offset += n;
    uint32_t percent = s_status.offset * 100U / s_status.target;
    if (percent != s_percent)
    {
        s_percent = percent;
        app_storage_progress(writing ? "Stress WRITE" : "Stress VERIFY", s_status.offset, s_status.target);
        if (percent % 10U == 0U)
        { debug_port_printf("[STRESS] Round %u/3 %s %u%%\r\n", (unsigned)(s_status.round+1U), writing ? "WRITE" : "VERIFY", (unsigned)percent); }
    }
    if (s_status.offset != s_status.target) { return; }
    int err = close_file(writing);
    if (writing && err == 0) { err = app_storage_remount_owned(); }
    if (writing && err == 0) { err = open_reader(false); }
    else if (!writing && err == 0)
    {
        if (!s_status.read_only && s_status.round < 2U) { ++s_status.round; err = open_writer(); }
        else
        {
            lfs_flash_audit_t audit = lfs_flash_bd_audit();
            if (!s_status.read_only && (audit.programmed_blocks * 100U < CHIP_BLOCKS * 90U ||
                                       audit.erased_blocks * 100U < CHIP_BLOCKS * 90U))
            { err = LFS_ERR_INVAL; debug_port_printf("[STRESS] Coverage below 90%% of chip sectors; no PASS.\r\n"); }
            (void)finish(err, false); return;
        }
    }
    if (err != 0) { (void)finish(err, false); }
}
void storage_stress_cancel(void)
{ if (storage_stress_active()) { (void)finish(0, true); } }
int storage_stress_cleanup(void)
{
    if (storage_stress_active()) { return LFS_ERR_BADF; }
    s_fs = app_storage_acquire(); if (s_fs == NULL) { return LFS_ERR_BADF; }
    int err = lfs_flash_bd_prepare_write() == FSP_SUCCESS ? lfs_remove(s_fs, STRESS_PATH) : LFS_ERR_IO;
    if (err == LFS_ERR_NOENT) { err = 0; }
    app_storage_progress("Stress file deleted", 0U, 0U); app_storage_release(err, false); s_fs = NULL;
    debug_port_printf("[STRESS] Delete test file: %d. Other files preserved.\r\n", err);
    return err;
}
