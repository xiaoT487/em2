
#ifndef MIAO1_DJI_MOTOR_H
#define MIAO1_DJI_MOTOR_H
#include <stdbool.h>

#include "can.h"

#define DJI_MOTOR_MAX_DEVICE 4
extern volatile uint8_t dji_can_tx_buffer[CAN_DEVICE_NUM][5][8];
extern volatile uint16_t dji_id_map[5];

typedef enum {
    DJI_CTRL_VOLTAGE ,
    DJI_CTRL_CURRENT ,
} dji_ctrl_mode;

typedef enum {
    DJI_MODEL_GM6020 ,
    DJI_MODEL_M3508 ,
    DJI_MODEL_M2006 ,
} dji_model;

typedef struct {
    int16_t angle;
    int16_t speed;
    int16_t current;
    uint16_t temp;
} dji_motor_feedback;

typedef struct {
    char name[32];
    dji_model model;
    dji_ctrl_mode mode;
    uint16_t id;
    can_type can_port;

    uint16_t ctrl_id;
    uint16_t feedback_id;

    bool enabled;

    dji_motor_feedback feedback;

} dji_motor;

void dji_motor_create(const char *name, dji_model model, uint8_t id,can_type can_port,dji_ctrl_mode mode);
void dji_motor_Init(const char *name , can_type can_port);
void dji_motor_update(const char *name , can_type can_port , float output);
void dji_motor_can_callback(can_type device, uint32_t id, const uint8_t *data, size_t len);

#endif //MIAO1_DJI_MOTOR_H
