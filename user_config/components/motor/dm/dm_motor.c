
#include "dm_motor.h"

#include <string.h>

static dm_motor dm_motor_device[CAN_DEVICE_NUM][DM_MOTOR_MAX_DEVICE];
static uint8_t dm_motor_num[CAN_DEVICE_NUM] = {0};
volatile dm_tx_data dm_can_tx_buffer[CAN_DEVICE_NUM][DM_MOTOR_MAX_DEVICE] = {0};
volatile bool dm_can_tx_used[CAN_DEVICE_NUM][DM_MOTOR_MAX_DEVICE] = {false};

static int dm_float_to_uint(float x, float x_min, float x_max, int bits) {
    if (x < x_min) x = x_min;
    if (x > x_max) x = x_max;
    return (int)((x - x_min) * (float)((1 << bits) - 1) / (x_max - x_min) + 0.5f);
}

void dm_motor_create(const char *name, can_type port, dm_model model ,
                      dm_ctrl_mode ctrl_mode ,uint8_t slave_id ,uint8_t master_id ,
                      float p_max,float v_max,float t_max)
{
    if (port == CAN_DEVICE_NUM) return;
    for (int i = 0; i < dm_motor_num[port]; i++)
    {
        if (strcmp(dm_motor_device[port][i].name , name) == 0) return;
    }
    if (dm_motor_num[port] >= DM_MOTOR_MAX_DEVICE) return;

    dm_motor beef = {0};
    beef.model = model;
    beef.can_type = port;
    beef.ctrl_mode = ctrl_mode;
    beef.slave_id = slave_id;
    beef.feedback_id = master_id;
    beef.p_max = p_max;
    beef.v_max = v_max;
    beef.t_max = t_max;
    strncpy(beef.name, name, sizeof(beef.name) - 1);
    beef.name[sizeof(beef.name) - 1] = '\0';

    if (beef.ctrl_mode == DM_CTRL_MIT) beef.ctrl_id = beef.slave_id;
    if (beef.ctrl_mode == DM_CTRL_POSITION_SPEED) beef.ctrl_id = (uint16_t) (0x100 +beef.slave_id);
    if (beef.ctrl_mode == DM_CTRL_SPEED) beef.ctrl_id = (uint16_t) (0x200 +beef.slave_id);

    dm_motor_device[port][dm_motor_num[port]++] = beef;
}

void dm_motor_Init(const char *name, can_type port)
{
    uint8_t num = 64;
    for (int i = 0; i < dm_motor_num[port]; i++)
    {
        if (strcmp(dm_motor_device[port][i].name , name) == 0) num = i;
    }
    if (num == 64) return;
    if (dm_motor_device[port][num].enabled == true) return;

    can_id_register(dm_motor_device[port][num].can_type, dm_motor_device[port][num].feedback_id,dm_motor_can_callback);

    dm_tx_data msg = {0};
    msg.ctrl_id = dm_motor_device[port][num].ctrl_id;
    msg.data[0] = 0xff;
    msg.data[1] = 0xff;
    msg.data[2] = 0xff;
    msg.data[3] = 0xff;
    msg.data[4] = 0xff;
    msg.data[5] = 0xff;
    msg.data[6] = 0xff;
    msg.data[7] = 0xfc;

    for (int i = 0; i <= DM_MOTOR_MAX_DEVICE; i++)
    {
        if (i == 4) return;
        if (dm_can_tx_used[port][i] == false)
        {
            dm_can_tx_used[port][i] = true;
            dm_can_tx_buffer[port][i] = msg;
            break;
        }
    }

    dm_motor_device[port][num].enabled = true;
}

void dm_motor_update_speed(const char *name, can_type port , float speed)
{
    uint8_t num = 64;
    for (int i = 0; i < dm_motor_num[port]; i++)
    {
        if (strcmp(dm_motor_device[port][i].name , name) == 0) num = i;
    }
    if (num == 64) return;

    if (dm_motor_device[port][num].ctrl_mode != DM_CTRL_SPEED || !dm_motor_device[port][num].enabled) return;

    dm_tx_data msg = {0};
    msg.ctrl_id = dm_motor_device[port][num].ctrl_id;
    memcpy(msg.data , &speed, sizeof(speed));

    for (int i = 0; i <= DM_MOTOR_MAX_DEVICE; i++)
    {
        if (i == 4) return;
        if (dm_can_tx_used[port][i] == false)
        {
            dm_can_tx_used[port][i] = true;
            dm_can_tx_buffer[port][i] = msg;
            break;
        }
    }
}

void dm_motor_update_pos_speed(const char *name, can_type port ,float position ,float speed)
{
    uint8_t num = 64;
    for (int i = 0; i < dm_motor_num[port]; i++)
    {
        if (strcmp(dm_motor_device[port][i].name , name) == 0) num = i;
    }
    if (num == 64) return;

    if (dm_motor_device[port][num].ctrl_mode != DM_CTRL_POSITION_SPEED || !dm_motor_device[port][num].enabled) return;

    dm_tx_data msg = {0};
    msg.ctrl_id = dm_motor_device[port][num].ctrl_id;
    memcpy(msg.data , &position, sizeof(position));
    memcpy(msg.data + sizeof(position), &speed, sizeof(speed));

    for (int i = 0; i <= DM_MOTOR_MAX_DEVICE; i++)
    {
        if (i == 4) return;
        if (dm_can_tx_used[port][i] == false)
        {
            dm_can_tx_used[port][i] = true;
            dm_can_tx_buffer[port][i] = msg;
            break;
        }
    }
}

void dm_motor_update_mit(const char *name, can_type port ,float position ,float speed ,float kp, float kd, float torque)
{
    uint8_t num = 64;
    for (int i = 0; i < dm_motor_num[port]; i++)
    {
        if (strcmp(dm_motor_device[port][i].name , name) == 0) num = i;
    }
    if (num == 64) return;

    if (dm_motor_device[port][num].ctrl_mode != DM_CTRL_MIT || !dm_motor_device[port][num].enabled) return;

    uint16_t p_des = (uint16_t) dm_float_to_uint(position, -dm_motor_device[port][num].p_max, dm_motor_device[port][num].p_max, 16),
         v_des = (uint16_t) dm_float_to_uint(speed, -dm_motor_device[port][num].v_max, dm_motor_device[port][num].v_max, 12),
         kp_raw = (uint16_t) dm_float_to_uint(kp, 0, 500, 12),
         kd_raw = (uint16_t) dm_float_to_uint(kd, 0, 5, 12),
         t_ff = (uint16_t) dm_float_to_uint(torque, -dm_motor_device[port][num].t_max, dm_motor_device[port][num].t_max, 12);

    dm_tx_data msg = {0};
    msg.data[0] = (uint8_t) (p_des >> 8);
    msg.data[1] = (uint8_t) (p_des & 0xff);
    msg.data[2] = (uint8_t) (v_des >> 4);
    msg.data[3] = (uint8_t) (((v_des & 0xf) << 4) | (kp_raw >> 8));
    msg.data[4] = (uint8_t) (kp_raw & 0xff);
    msg.data[5] = (uint8_t) (kd_raw >> 4);
    msg.data[6] = (uint8_t) (((kd_raw & 0xf) << 4) | (t_ff >> 8));
    msg.data[7] = (uint8_t) (t_ff & 0xff);
    msg.ctrl_id = dm_motor_device[port][num].ctrl_id;

    for (int i = 0; i <= DM_MOTOR_MAX_DEVICE; i++)
    {
        if (i == 4) return;
        if (dm_can_tx_used[port][i] == false)
        {
            dm_can_tx_used[port][i] = true;
            dm_can_tx_buffer[port][i] = msg;
            break;
        }
    }
}

void dm_motor_can_callback(can_type device, uint32_t id, const uint8_t *data, size_t len)
{
    dm_motor *p = NULL;
    for (int i = 0; i < dm_motor_num[device]; i++)
    {
        if (dm_motor_device[device][i].feedback_id == id)
        {
            p = &dm_motor_device[device][i];
            break;
        }
    }

    if (p == NULL || len < 8) return;

    const uint8_t *s = data;

    p->feedback.err = (uint8_t) (s[0] >> 4);
    p->feedback.id = (uint8_t) (s[0] & 0xf);
    p->feedback.pos = (uint16_t) ((s[1] << 8) | s[2]);
    p->feedback.vel = (uint16_t) ((s[3] << 4) | (s[4] >> 4));
    p->feedback.torque = (uint16_t) (((s[4] & 0xf) << 8) | s[5]);
    p->feedback.t_mos = s[6];
    p->feedback.t_rotor = s[7];
}