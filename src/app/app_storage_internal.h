#ifndef APP_STORAGE_INTERNAL_H_
#define APP_STORAGE_INTERNAL_H_
#include "components/storage/lfs_flash_bd.h"
/* Internal diagnostic lease. Same filesystem owner and main-loop context;
 * never expose this pointer to ISRs or independent peripheral owners. */
lfs_t * app_storage_acquire(void);
int app_storage_remount_owned(void);
void app_storage_progress(const char * operation, uint32_t done, uint32_t total);
void app_storage_release(int result, bool verified);
#endif
