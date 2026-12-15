#include "time.h"
#include <stdint.h>
#include <stm32h7xx_hal.h>
#include <string.h>

static time_s time_device[TIME_MAX_NUM];
static uint8_t time_number = 0;

void create_time_name(const char *name)
{
    if (name == NULL)                   return;
    if (time_number >= TIME_MAX_NUM)    return;

    for (int i = 0; i < time_number; i++)
    {
        if (strcmp(name, time_device[i].name) == 0) return;
    }

    size_t len = strlen(name);
    if (len > sizeof(time_device[0].name) - 1) len = sizeof(time_device[0].name) - 1;

    memcpy(time_device[time_number].name, name, len);
    time_device[time_number].name[len] = '\0';
    time_device[time_number].name_lenth = (uint8_t)len;
    time_device[time_number].last_time = 0;
    time_device[time_number].update_time = 0;
    time_device[time_number].interval_time = 0;
    time_device[time_number].status = NORMAL;
    time_number++;
}

void time_update(const char *name)
{
    int16_t num = -1;

    for (int i = 0; i < time_number; i++)
    {
        if (strcmp(name, time_device[i].name) == 0)
        {
            num = (int16_t)i;
        }
    }

    if (num < 0) return;

    time_device[num].last_time = time_device[num].update_time;
    time_device[num].update_time = HAL_GetTick();

    if (time_device[num].last_time == 0)
    {
        time_device[num].interval_time = 0;
    }
    else
    {
        time_device[num].interval_time = time_device[num].update_time - time_device[num].last_time;
    }
}

name_status time_check(const char *name , uint32_t time_out)
{
    time_s beef;
    int16_t num = -1;
    memset(&beef, 0, sizeof(beef));

    for (int i = 0; i < time_number; i++)
    {
        if (strcmp(name, time_device[i].name) == 0)
        {
            beef = time_device[i];
            num = (int16_t)i;
        }
    }

    if (num < 0) return NOT_FOUND;

    if (beef.interval_time > time_out)
    {
        time_device[num].status = TIMEOUT ;
        return TIMEOUT;
    }
    if (HAL_GetTick() - beef.update_time > time_out)
    {
        time_device[num].status = DISCONNECTED ;
        return DISCONNECTED;
    }
    time_device[num].status = NORMAL ;
    return NORMAL;
}

time_s time_get(const char *name)
{
    time_s beef;
    memset(&beef, 0, sizeof(beef));

    for (int i = 0; i < time_number; i++)
    {
        if (strcmp(name, time_device[i].name) == 0)
        {
            beef = time_device[i];
        }
    }

    return beef;
}