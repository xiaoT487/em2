
#ifndef MIAO1_DM_MOTOR_H
#define MIAO1_DM_MOTOR_H
#include <stdbool.h>

#include "can.h"

#define DM_MOTOR_MAX_DEVICE 4

typedef enum {
    DM_CTRL_MIT ,
    DM_CTRL_POSITION_SPEED ,
    DM_CTRL_SPEED ,
} dm_ctrl_mode;

typedef enum {
    DM_MODEL_J4310 ,
    DM_MODEL_J8009P ,
} dm_model;

typedef struct {
    uint8_t id;
    uint8_t err;

    uint16_t pos;
    uint16_t vel;
    uint16_t torque;

    uint8_t t_mos;
    uint8_t t_rotor;
} dm_motor_feedback;

typedef struct
{
    char name[128];
    dm_model model;
    dm_ctrl_mode ctrl_mode;

    can_type can_type;
    uint16_t slave_id;
    uint16_t feedback_id;

    uint16_t ctrl_id;

    dm_motor_feedback feedback;

    bool enabled;

    float p_max;
    float v_max;
    float t_max;

} dm_motor;

typedef struct
{
    uint16_t ctrl_id;
    uint8_t data[8];
} dm_tx_data;

extern volatile dm_tx_data dm_can_tx_buffer[CAN_DEVICE_NUM][DM_MOTOR_MAX_DEVICE];
extern volatile bool dm_can_tx_used[CAN_DEVICE_NUM][DM_MOTOR_MAX_DEVICE];

void dm_motor_create(const char *name, can_type port, dm_model model ,
                      dm_ctrl_mode ctrl_mode ,uint8_t slave_id ,uint8_t master_id ,
                      float p_max,float v_max,float t_max);
void dm_motor_Init(const char *name, can_type port);
void dm_motor_update_speed(const char *name, can_type port , float speed);
void dm_motor_update_pos_speed(const char *name, can_type port ,float position ,float speed);
void dm_motor_update_mit(const char *name, can_type port ,float position ,float speed ,float kp, float kd, float torque);
void dm_motor_can_callback(can_type device, uint32_t id, const uint8_t *data, size_t len);
#endif //MIAO1_DM_MOTOR_H
