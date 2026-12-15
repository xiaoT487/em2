
#include "task_status.h"
#include <cmsis_os2.h>

#include "ws2812.h"
#include "bsp/buzzer/buzzer.h"

static uint8_t error = 0;

void status_error(void)
{
    error = 1 ;
}

void status_normal(void)
{
    error = 0;
}

static void task_status_error(void)
{
    for (int i = 0; i < 2; i++)
    {
        led_control(red , 100);
        buzzer_alarm(30 , 100);
        osDelay(50);
        led_control(black , 100);
        buzzer_alarm(0 , 100);
        osDelay(50);
    }

    osDelay(100);
}

void task_status(void * argument)
{
    (void)argument;

    led_control(green , 100);
    buzzer_alarm(30 , 100);
    osDelay(250);
    buzzer_alarm(0 , 100);
    led_control(black , 100);

    for (;;)
    {
        if (error == 1)
        {
            task_status_error();
        } else
        {
            WS2812_Breath_Rainbow(100);
            osDelay(15);
        }
        osDelay(1);
    }
}
