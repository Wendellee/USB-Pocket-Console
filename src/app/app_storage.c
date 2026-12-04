#include "app_storage.h"
#include "app_storage_internal.h"
#include "storage_stress.h"
#include "components/storage/lfs_flash_bd.h"
#include "board/debug/debug_port.h"
#include "ui/widgets/ui_label.h"
#include "ui/gfx/fonts/ui_fonts.h"
#include <string.h>

/* Main-loop owner only. No other component may use this lfs_t or its caches. */
static lfs_t s_lfs;
static lfs_file_t s_file;
static uint8_t s_file_cache[POCKET_FS_CACHE_SIZE];
static const struct lfs_file_config s_file_config = {.buffer = s_file_cache};
static const char s_path[] = "/pocket-test.txt";
static const char s_payload[] = "Pocket USB Console\nW25Q64 littlefs persistence test v1\n";
static char s_readback[sizeof(s_payload)];
static app_storage_status_t s_status = {.operation = "Not mounted"};
static bool s_format_armed;
static uint32_t s_armed_ms;
static bool s_exclusive;
static uint8_t s_confirmation;
static uint32_t s_progress_done, s_progress_total;

const app_storage_status_t * app_storage_status(void) { return &s_status; }

static int report(const char * operation, int result)
{
    s_status.operation = operation; s_status.result = result; ++s_status.revision;
    debug_port_printf("[FS] %s: %d; mounted=%u verified=%u FSP=%u\r\n", operation, result,
        (unsigned)s_status.mounted, (unsigned)s_status.verified, (unsigned)lfs_flash_bd_last_error());
    if (result == LFS_ERR_IO) { debug_port_printf("[FS] I/O fault: stop tests; inspect status and reboot before retry.\r\n"); }
    return result;
}

int app_storage_unmount(void)
{
    if (s_exclusive) { return LFS_ERR_BADF; }
    int err = s_status.mounted ? lfs_unmount(&s_lfs) : 0;
    if (err == 0) { s_status.mounted = false; s_status.verified = false; }
    return report("Unmount", err);
}

int app_storage_mount(void)
{
    if (s_exclusive) { return LFS_ERR_BADF; }
    if (s_status.mounted) { return report("Already mounted", 0); }
    s_status.verified = false;
    int err = lfs_flash_bd_open() == FSP_SUCCESS ? 0 : LFS_ERR_IO;
    if (err == 0) { err = lfs_mount(&s_lfs, lfs_flash_bd_config()); }
    s_status.mounted = err == 0;
    if (err != 0) { debug_port_printf("[FS] Mount failed. NO automatic format. New media may require F then !.\r\n"); }
    return report("Mount", err);
}

int app_storage_format(void)
{
    if (s_exclusive) { return LFS_ERR_BADF; }
    s_progress_total = 0U;
    int err = app_storage_unmount();
    if (err == 0) { err = lfs_flash_bd_open() == FSP_SUCCESS ? 0 : LFS_ERR_IO; }
    if (err == 0) { err = lfs_flash_bd_prepare_write() == FSP_SUCCESS ? 0 : LFS_ERR_IO; }
    debug_port_printf("[FS] Explicit format: offsets 000000..7EFFFF only; reserved 7F0000..7FFFFF untouched.\r\n");
    if (err == 0) { err = lfs_format(&s_lfs, lfs_flash_bd_config()); }
    (void)report("Format", err);
    return err == 0 ? app_storage_mount() : err;
}

int app_storage_read_test(void)
{
    if (s_exclusive) { return LFS_ERR_BADF; }
    s_progress_total = 0U;
    s_status.verified = false;
    if (!s_status.mounted) { return report("Read: mount first", LFS_ERR_BADF); }
    int err = lfs_file_opencfg(&s_lfs, &s_file, s_path, LFS_O_RDONLY, &s_file_config);
    if (err == 0)
    {
        lfs_soff_t size = lfs_file_size(&s_lfs, &s_file);
        lfs_ssize_t count = lfs_file_read(&s_lfs, &s_file, s_readback, sizeof(s_readback));
        if (size < 0) { err = (int)size; }
        else if (count < 0) { err = (int)count; }
        else if (size != (lfs_soff_t)(sizeof(s_payload) - 1U) || count != size ||
                 memcmp(s_readback, s_payload, sizeof(s_payload) - 1U) != 0) { err = LFS_ERR_CORRUPT; }
        int closed = lfs_file_close(&s_lfs, &s_file);
        if (err == 0) { err = closed; }
    }
    s_status.verified = err == 0;
    if (err == 0) { debug_port_printf("[FS] READ PASS: existing /pocket-test.txt matches v1 (%u bytes); no rewrite.\r\n", (unsigned)(sizeof(s_payload)-1U)); }
    if (err == LFS_ERR_NOENT) { debug_port_printf("[FS] Test file absent; send t once to create it.\r\n"); }
    return report("Read/compare", err);
}

int app_storage_write_test(void)
{
    if (s_exclusive) { return LFS_ERR_BADF; }
    s_status.verified = false;
    if (!s_status.mounted) { return report("Write: mount first", LFS_ERR_BADF); }
    if (lfs_flash_bd_prepare_write() != FSP_SUCCESS) { return report("Write unlock", LFS_ERR_IO); }
    int err = lfs_file_opencfg(&s_lfs, &s_file, s_path, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC, &s_file_config);
    if (err == 0)
    {
        lfs_ssize_t count = lfs_file_write(&s_lfs, &s_file, s_payload, sizeof(s_payload)-1U);
        if (count < 0) { err = (int)count; }
        else if (count != (lfs_ssize_t)(sizeof(s_payload)-1U)) { err = LFS_ERR_IO; }
        if (err == 0) { err = lfs_file_sync(&s_lfs, &s_file); }
        int closed = lfs_file_close(&s_lfs, &s_file);
        if (err == 0) { err = closed; }
    }
    (void)report("Create/write/sync/close", err);
    return err == 0 ? app_storage_read_test() : err;
}

void app_storage_init(void)
{
    debug_port_printf("[FS] littlefs 2.11.2; 2032 x 4KiB blocks; static caches; E/N disabled.\r\n");
    debug_port_printf("[FS] F then !: FORMAT; m:mount; t:write test; r:read test; u:unmount; s:status.\r\n");
    debug_port_printf("[STRESS] S then !: 3-round ~92%% capacity test; v:read-only retention; k then !:delete test file; x:cancel.\r\n");
    if (app_storage_mount() == 0) { (void)app_storage_read_test(); }
}

bool app_storage_command(int key, uint32_t now_ms)
{
    if (s_format_armed && (uint32_t)(now_ms - s_armed_ms) > 10000U) { s_format_armed = false; }
    if (key < 0 || key == '\r' || key == '\n') { return false; }
    bool confirmed = s_format_armed && key == '!';
    uint8_t action = s_confirmation;
    s_format_armed = false;
    if (storage_stress_active())
    {
        if (key == 'x') { storage_stress_cancel(); }
        else if (key == 's') { (void)report(s_status.operation, s_status.result); }
        else { debug_port_printf("[STRESS] Active: only x(cancel) or s(status); command ignored.\r\n"); }
        return true;
    }
    if (confirmed)
    {
        if (action == 'S') { (void)storage_stress_start(false); }
        else if (action == 'k') { (void)storage_stress_cleanup(); }
        else { (void)app_storage_format(); }
        return true;
    }
    switch (key)
    {
        case 'F':
            s_format_armed = true; s_armed_ms = now_ms; s_confirmation = 'F';
            debug_port_printf("[FS] FORMAT deletes filesystem data. Send ! within 10s to confirm; other keys cancel.\r\n");
            return true;
        case 'S': case 'k':
            s_format_armed = true; s_armed_ms = now_ms; s_confirmation = (uint8_t)key;
            debug_port_printf("[STRESS] %s /pocket-stress.bin ONLY. Send ! within 10s; other keys cancel. No format.\r\n",
                              key == 'S' ? "Replace and stress-test" : "DELETE"); return true;
        case 'v': (void)storage_stress_start(true); return true;
        case '!': debug_port_printf("[FS] Operation NOT armed. Send F, S or k first.\r\n"); return true;
        case 'm': if (app_storage_mount() == 0) { (void)app_storage_read_test(); } return true;
        case 't': (void)app_storage_write_test(); return true;
        case 'r': (void)app_storage_read_test(); return true;
        case 'u': (void)app_storage_unmount(); return true;
        case 's': (void)report(s_status.operation, s_status.result); return true;
        default: return false;
    }
}

lfs_t * app_storage_acquire(void)
{
    if (!s_status.mounted || s_exclusive) { return NULL; }
    s_exclusive = true; s_status.verified = false; s_status.result = 0; ++s_status.revision;
    return &s_lfs;
}
int app_storage_remount_owned(void)
{
    if (!s_exclusive || !s_status.mounted) { return LFS_ERR_BADF; }
    int err = lfs_unmount(&s_lfs);
    if (err == 0)
    {
        s_status.mounted = false;
        err = lfs_mount(&s_lfs, lfs_flash_bd_config());
        s_status.mounted = err == 0;
    }
    return err;
}
void app_storage_progress(const char * operation, uint32_t done, uint32_t total)
{
    s_status.operation = operation; s_progress_done = done; s_progress_total = total; ++s_status.revision;
}
void app_storage_release(int result, bool verified)
{
    s_exclusive = false; s_status.result = result; s_status.verified = verified; ++s_status.revision;
}

fsp_err_t app_storage_draw(void)
{
    char result[] = "Result: +0000";
    uint32_t magnitude = (uint32_t)s_status.result;
    if (s_status.result < 0) { result[8] = '-'; magnitude = 0U - magnitude; }
    for (uint32_t i = 13U; i > 9U; )
    { --i; result[i] = (char)('0' + magnitude % 10U); magnitude /= 10U; }
    char progress[] = "Progress: 000%";
    uint32_t percent = s_progress_total != 0U ? s_progress_done * 100U / s_progress_total : 0U;
    for (uint32_t i = 13U; i > 10U; )
    { --i; progress[i] = (char)('0' + percent % 10U); percent /= 10U; }
    const char * lines[] = {"littlefs / 8128KiB", s_status.mounted ? "Mounted" : "Not mounted", result,
        s_progress_total != 0U ? s_status.operation : s_status.verified ? "File: READ PASS" : "File: not verified",
        s_progress_total != 0U ? progress : "RTT: F ! / t / r"};
    fsp_err_t err = FSP_SUCCESS;
    for (uint32_t i = 0U; i < sizeof(lines)/sizeof(lines[0]) && err == FSP_SUCCESS; ++i)
    { err = ui_label_draw(ui_font_11(), lines[i], 5, (int16_t)(39U+18U*i), 123U,
                         i == 3U && s_status.verified ? 0x07E0U :
                         i == 2U && s_status.result < 0 ? 0xF800U : 0xFFFFU, 0U); }
    return err;
}
