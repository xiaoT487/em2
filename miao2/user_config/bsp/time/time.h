#ifndef MIAO1_TIME_H
#define MIAO1_TIME_H

#define TIME_MAX_NUM 16
#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    NORMAL ,
    DISCONNECTED ,
    TIMEOUT ,
    NOT_FOUND ,
} name_status;

typedef struct
{
    char name[256];
    uint8_t name_lenth;
    uint32_t last_time;
    uint32_t update_time ;
    uint32_t interval_time;
    name_status status;
} time_s;

void create_time_name(const char *time_name);
void time_update(const char *name);
name_status time_check(const char *name , uint32_t time_out);
time_s time_get(const char *name);

#endif //MIAO1_TIME_H