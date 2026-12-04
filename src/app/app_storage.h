#ifndef APP_STORAGE_H_
#define APP_STORAGE_H_
#include "bsp_api.h"
typedef struct
{
    bool mounted, verified;
    int result; /* littlefs error (negative), separate from the board FSP error. */
    uint32_t revision;
    const char * operation;
} app_storage_status_t;
void app_storage_init(void);
int app_storage_mount(void);
int app_storage_unmount(void);
/* Never called on mount failure. Caller must explicitly request data loss. */
int app_storage_format(void);
int app_storage_write_test(void);
int app_storage_read_test(void);
bool app_storage_command(int key, uint32_t now_ms);
const app_storage_status_t * app_storage_status(void);
fsp_err_t app_storage_draw(void);
#endif
