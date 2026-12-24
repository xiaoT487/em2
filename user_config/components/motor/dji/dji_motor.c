
#include "dji_motor.h"
#include <string.h>

static dji_motor dji_motor_device[CAN_DEVICE_NUM][DJI_MOTOR_MAX_DEVICE];
static uint8_t dji_motor_num[CAN_DEVICE_NUM] = {0};
volatile uint8_t dji_can_tx_buffer[CAN_DEVICE_NUM][5][8] = {0};
volatile uint16_t dji_id_map[5] = {0x2ff, 0x1ff, 0x2fe, 0x1fe, 0x200};

void dji_motor_create(const char *name, dji_model model, uint8_t id , can_type can_port , dji_ctrl_mode mode)
{
    if (can_port == CAN_DEVICE_NUM) return;
    for (int i = 0; i < dji_motor_num[can_port]; i++)
    {
        if (strcmp(dji_motor_device[can_port][i].name , name) == 0) return;
    }
    if (id < 1 || id > 8) return;
    if (id == 8 && model == DJI_MODEL_GM6020) return;
    if (dji_motor_num[can_port] >= DJI_MOTOR_MAX_DEVICE) return;

    dji_motor beef = {0};
    beef.model = model;
    beef.id = id;
    beef.can_port = can_port;
    beef.mode = mode;

    strncpy(beef.name, name, sizeof(beef.name) - 1);
    beef.name[sizeof(beef.name) - 1] = '\0';

    if (model == DJI_MODEL_GM6020)
    {
        if (beef.mode == DJI_CTRL_VOLTAGE) {
            beef.ctrl_id = beef.id < 5 ? 0x1ff : 0x2ff;
        }
        if (beef.mode == DJI_CTRL_CURRENT) {
            beef.ctrl_id = beef.id < 5 ? 0x1fe : 0x2fe;
        }
        beef.feedback_id = (uint16_t)(0x204 + beef.id);
    }

    if (model == DJI_MODEL_M3508 || model == DJI_MODEL_M2006)
    {
        beef.ctrl_id = beef.id < 5 ? 0x200 : 0x1ff;
        beef.feedback_id = (uint16_t)(0x200 + beef.id);
    }

    dji_motor_device[can_port][dji_motor_num[can_port]++] = beef;
}

void dji_motor_Init(const char *name , can_type can_port)
{
    uint8_t num = 64;
    for (int i = 0; i < dji_motor_num[can_port]; i++)
    {
        if (strcmp(dji_motor_device[can_port][i].name , name) == 0) num = i;
    }
    if (num == 64) return;
    if (dji_motor_device[can_port][num].enabled == true) return;

    can_id_register(dji_motor_device[can_port][num].can_port, dji_motor_device[can_port][num].feedback_id,dji_motor_can_callback);
    dji_motor_device[can_port][num].enabled = true;
}

void dji_motor_update(const char *name , can_type can_port , float output)
{
    uint8_t num = 64;
    for (int i = 0; i < dji_motor_num[can_port]; i++)
    {
        if (strcmp(dji_motor_device[can_port][i].name , name) == 0) num = i;
    }
    if (num == 64) return;
    if (dji_motor_device[can_port][num].enabled == false) return;

    uint8_t cid = 0;

    for (int i = 0; i < 5; i++)
    {
        if (dji_motor_device[can_port][num].ctrl_id == dji_id_map[i])
        {
            cid = i;
            break;
        }
    }

    uint8_t mid = dji_motor_device[can_port][num].id < 5 ? (dji_motor_device[can_port][num].id) : (uint8_t)(dji_motor_device[can_port][num].id - 4);
    int16_t val = (int16_t)output;

    dji_can_tx_buffer[can_port][cid][2 * mid - 2] = (uint8_t)(val >> 8);
    dji_can_tx_buffer[can_port][cid][2 * mid - 1] = (uint8_t)(val & 0xff);

}

void dji_motor_can_callback(can_type device, uint32_t id, const uint8_t *data, size_t len)
{
    dji_motor *p = NULL;
    for (int i = 0; i < dji_motor_num[device]; i++)
    {
        if (dji_motor_device[device][i].feedback_id == id)
        {
            p = &dji_motor_device[device][i];
            break;
        }
    }

    if (p == NULL || len < 7) return;

    const uint8_t *s = data;

    p->feedback.angle = (int16_t)((s[0] << 8) | s[1]);
    p->feedback.speed = (int16_t)((s[2] << 8) | s[3]);
    p->feedback.current = (int16_t)((s[4] << 8) | s[5]);
    p->feedback.temp = s[6];
}