

#include "remote.h"

#include <stm32h7xx_hal.h>
#include <usart.h>

#include "uart.h"

static volatile remote_type remote_mode = NOT_INIT ;

static volatile HT_10A_feedback_prt ht_10_a_feedback_prt;
static volatile HT_10A_feedback ht_10_a_feedback;

static volatile DR16_feedback dr16_feedback_prt;

void remote_type_switch(remote_type type)
{

    if (type == NOT_INIT) return;

    remote_mode = type ;

    if (type == HT_10A )
    {
        huart5.Init.BaudRate   = 100000;
        huart5.Init.WordLength = UART_WORDLENGTH_9B;
        huart5.Init.Parity     = UART_PARITY_NONE;
        huart5.Init.StopBits   = UART_STOPBITS_2;
    }
    if (type == DR16 )
    {
        huart5.Init.BaudRate   = 100000;
        huart5.Init.WordLength = UART_WORDLENGTH_8B;
        huart5.Init.Parity     = UART_PARITY_EVEN;
        huart5.Init.StopBits   = UART_STOPBITS_1;
    }

    HAL_UART_AbortReceive(&huart5);
    HAL_UART_Init(&huart5);
    UART_receive(REMOTE_USE_UART);
}

remote_type receive_remote_type(void)
{
    return remote_mode ;
}

static HT_10A_feedback_prt date_feedback( uint8_t *feedback )
{
    HT_10A_feedback_prt raw;
    raw.CH1 = (uint16_t)((feedback[0] | feedback[1] << 8) & 0x07FF) ;
    raw.CH2 = (uint16_t)((feedback[1] >>3 | feedback[2] << 5) & 0x07FF) ;
    raw.CH3 = (uint16_t)((feedback[2] >> 6 | feedback[3] << 2 | feedback[4] << 10) & 0x07FF) ;
    raw.CH4 = (uint16_t)((feedback[4] >> 1 | feedback[5] << 7) & 0x07FF) ;
    raw.CH5 = (uint16_t)((feedback[5] >> 4 | feedback[6] << 4) & 0x07FF) ;
    raw.CH6 = (uint16_t)((feedback[6] >> 7 | feedback[7] << 1 | feedback[8] << 9) & 0x07FF) ;
    raw.CH7 = (uint16_t)((feedback[8] >> 2 | feedback[9] << 6) & 0x07FF) ;
    raw.CH8 = (uint16_t)((feedback[9] >> 5 | feedback[10] << 3) & 0x07FF) ;
    raw.CH9 = (uint16_t)((feedback[11] | feedback[12] << 8) & 0x07FF) ;
    raw.CH10 = (uint16_t)((feedback[12] >> 3 | feedback[13] << 5) & 0x07FF) ;
    raw.CH11 = (uint16_t)((feedback[13] >> 6 | feedback[14] << 2 | feedback[15] << 10) & 0x07FF) ;
    raw.CH12 = (uint16_t)((feedback[15] >> 1 | feedback[16] << 7) & 0x07FF) ;
    raw.CH13 = (uint16_t)((feedback[16] >> 4 | feedback[17] << 4) & 0x07FF) ;
    raw.CH14 = (uint16_t)((feedback[17] >> 7 | feedback[18] << 1 | feedback[19] << 9) & 0x07FF) ;
    raw.CH15 = (uint16_t)((feedback[19] >> 2 | feedback[20] << 6) & 0x07FF) ;
    raw.CH16 =(uint16_t)((feedback[20] >> 5 | feedback[21] << 3) & 0x07FF) ;

    if (feedback[23] == 0x00 || feedback[23] == 0x04 || feedback[23] == 0x14 || feedback[23] == 0x24)
        raw.status = true ;
    else raw.status = false ;

    return raw ;
}

static HT_10A_feedback cul_feedback(HT_10A_feedback_prt raw)
{
    HT_10A_feedback cul;

    cul.r_x = raw.CH1;
    cul.r_y = raw.CH2;
    cul.l_x = raw.CH3;
    cul.l_y = raw.CH4;

    if (raw.CH5 == 192) cul.swa = -1;
    else if (raw.CH5 == 992) cul.swa = 0;
    else cul.swa = 1;

    if (raw.CH6 == 192) cul.swb = -1;
    else cul.swb = 1;

    if (raw.CH7 == 192) cul.swc = -1;
    else cul.swc = 1;

    if (raw.CH8 == 192) cul.swd = -1;
    else if (raw.CH8 == 992) cul.swd = 0;
    else cul.swd = 1;

    cul.vra = raw.CH9;
    cul.vrb = raw.CH10;

    cul.status = raw.status;

    return cul ;
}

HT_10A_feedback_prt ht_10a_feedback_prt_send(void)
{
    HT_10A_feedback_prt temp;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    temp = ht_10_a_feedback_prt;
    __set_PRIMASK(primask);
    return temp ;
}

HT_10A_feedback ht_10a_feedback_send(void)
{
    HT_10A_feedback temp;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    temp = ht_10_a_feedback;
    __set_PRIMASK(primask);
    return temp ;
}


static DR16_feedback date_feedback2(uint8_t *feedback)
{
    DR16_feedback raw ;
    raw.CH1 = (uint16_t)((feedback[0] | feedback[1] << 8) & 0x07FF) ;
    raw.CH2 = (uint16_t)((feedback[1] >>3 | feedback[2] << 5) & 0x07FF) ;
    raw.CH3 = (uint16_t)((feedback[2] >> 6 | feedback[3] << 2 | feedback[4] << 10) & 0x07FF) ;
    raw.CH4 = (uint16_t)((feedback[4] >> 1 | feedback[5] << 7) & 0x07FF) ;
    raw.CH5 = (uint8_t)((feedback[5] >> 4) & 0x0003) ;
    raw.CH6 = (uint8_t)((feedback[5] >> 6) & 0x0003) ;
    raw.CH7 = (uint16_t)((feedback[6] | feedback[7] << 8) & 0xFFFF) ;
    raw.CH8 = (uint16_t)((feedback[8] | feedback[9] << 8) & 0xFFFF) ;
    raw.CH9 = (uint16_t)((feedback[10] | feedback[11] << 8) & 0xFFFF) ;
    raw.CH10 = (uint8_t)(feedback[12] & 0x00FF) ;
    raw.CH11 = (uint8_t)(feedback[13] & 0x00FF) ;
    raw.CH12 = (uint16_t)((feedback[14] | feedback[15] << 8) & 0xFFFF) ;
    raw.CH13 = (uint16_t)((feedback[16] | feedback[17] << 8) & 0xFFFF) ;

    if (raw.CH5 > 0 && raw.CH5 < 4 && raw.CH6 > 0 && raw.CH6 < 4) raw.status = true ;
    else raw.status = false ;

    return raw ;
}

DR16_feedback dr16_feedback_prt_send(void)
{
    DR16_feedback temp;
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    temp = dr16_feedback_prt;
    __set_PRIMASK(primask);
    return temp ;
}

void remote_rx_callback(uint8_t *data, uint16_t size)
{
    if (data == 0 || size == 0) return;

    if (remote_mode == HT_10A)
    {
        for (uint16_t i = 0; i + 25 <= size; i++)
        {
            if (data[i] != 0x0F) continue;

            HT_10A_feedback_prt raw = date_feedback(&data[i + 1]);
            if (raw.status == true)
            {
                HT_10A_feedback cul = cul_feedback(raw);
                cul.last_time = ht_10_a_feedback.time;
                cul.time = HAL_GetTick();

                ht_10_a_feedback_prt = raw;
                ht_10_a_feedback = cul;
                i += 24;
            }
        }
    }
    else if (remote_mode == DR16)
    {
        for (uint16_t i = 0; i + 18 <= size; i += 18)
        {
            DR16_feedback raw = date_feedback2(&data[i]);
            raw.last_time = dr16_feedback_prt.time;
            raw.time = HAL_GetTick();
            dr16_feedback_prt = raw;
        }
    }
}
