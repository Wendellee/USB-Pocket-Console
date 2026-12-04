#include "background.h"
#include <stdbool.h>
#include <stddef.h>
static background_service_t s_service;
static bool s_running;
void background_service_set(background_service_t service) { s_service = service; }
void background_service_poll(void)
{
    if (s_service != NULL && !s_running)
    { s_running = true; s_service(); s_running = false; }
}
