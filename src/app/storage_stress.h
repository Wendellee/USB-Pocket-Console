#ifndef STORAGE_STRESS_H_
#define STORAGE_STRESS_H_
#include <stdbool.h>
#include <stdint.h>
typedef enum
{
    STORAGE_STRESS_IDLE, STORAGE_STRESS_WRITE, STORAGE_STRESS_VERIFY,
    STORAGE_STRESS_PASS, STORAGE_STRESS_FAILED, STORAGE_STRESS_CANCELLED
} storage_stress_stage_t;
typedef struct
{
    storage_stress_stage_t stage;
    uint32_t round, offset, target, checked_bytes, mismatches;
    uint8_t expected, actual;
    int error;
    bool read_only;
} storage_stress_status_t;
bool storage_stress_active(void);
const storage_stress_status_t * storage_stress_status(void);
int storage_stress_start(bool read_only);
void storage_stress_update(void);
void storage_stress_cancel(void);
int storage_stress_cleanup(void);
#endif
