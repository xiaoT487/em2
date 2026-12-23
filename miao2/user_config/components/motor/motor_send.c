

#include <cmsis_os2.h>
#include <string.h>

#include "dji/dji_motor.h"
#include "dm/dm_motor.h"

void motor_send(void * argument)
{
   for (;;)
   {
      for (int i = 0; i < CAN_DEVICE_NUM; i++)
      {
         for (int j = 0; j < 5; j++)
         {
            can_send(i , dji_id_map[j] , dji_can_tx_buffer[i][j] , 8);
         }
      }

      for (int i = 0; i < CAN_DEVICE_NUM; i++)
      {
         for (int j = 0; j < 4; j++)
         {
            if (dm_can_tx_used[i][j] == true)
            {
               can_send(i , dm_can_tx_buffer[i][j].ctrl_id , dm_can_tx_buffer[i][j].data , 8);
               dm_can_tx_used[i][j] = false;
            }
         }
      }

      osDelay(1);

   }
}
