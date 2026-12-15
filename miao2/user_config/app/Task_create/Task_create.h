
#ifndef MIAO1_TASK_CREATE_H
#define MIAO1_TASK_CREATE_H

#define TASK_DEFINE(fn, prio, stack_words)                  \
    void fn(void *argument);                                \
    osThreadId_t fn##_mainHandle;                           \
    static const osThreadAttr_t fn##_attributes = {         \
        .name       = #fn,                                  \
        .stack_size = (stack_words) * 4,                    \
        .priority   = (osPriority_t)(prio),                 \
    }

#define TASK_START(fn) \
    (fn##_mainHandle = osThreadNew(fn, NULL, &fn##_attributes))

#endif //MIAO1_TASK_CREATE_H
