#include <stdio.h>
#include "string.h"
#include <cmsis_os2.h>
#include "FreeRTOS.h"

/** include ************************************************************/
/* include start */

#include "bsp/buzzer/buzzer.h"
#include "bsp/can/can.h"
#include "components/motor/dji/dji_motor.h"
#include "Task_create/Task_create.h"

/* include end */

/** typedef ************************************************************/
/* typedef start */

/* typedef end */

/** define *************************************************************/
/* define start */

/* define end */

/** variables **********************************************************/
/* variables start */

/* variables end */

/** create Task(define) ************************************************/
/* create Task(define) start */

TASK_DEFINE(task_status , osPriorityNormal , 128);
TASK_DEFINE(ins_task , osPriorityNormal , 512);
TASK_DEFINE(motor_send , osPriorityNormal , 128);

/* create Task(define) end */

/** user_code **********************************************************/
/* user_code_1 start */

/* user_code_1 end */
/* user_code_2 start */

/* user_code_2 end */
/* user_code_3 start */

/* user_code_3 end */

void user_main(void *argument)
{
 /* Init ************************************************************/
 /* Init start */

 can_init(can1);

 /* Init end */

 /* user_code *******************************************************/
 /* user_code_1 start */

 /* user_code_1 end */
 /* user_code_2 start */

 /* user_code_2 end */

 /* create Task(start) **********************************************/
 /* create Task(start) start */

 TASK_START(task_status);
 TASK_START(ins_task);
 TASK_START(motor_send);

 /* create Task(start) end */

 /* change Task priority ********************************************/
 osThreadSetPriority(osThreadGetId(), osPriorityNormal);

 while (1)
 {
  /* user_code start */

  /* user_code end */

  osDelay(1);
 }

 /* user_code *******************************************************/
 /* user_code_1 start */

 /* user_code_1 end */
 /* user_code_2 start */

 /* user_code_2 end */
 /* user_code_3 start */

 /* user_code_3 end */


}