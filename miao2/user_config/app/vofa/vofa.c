#include "vofa.h"
#include <string.h>
#include "uart.h"

char *vofa_getchar(uart_type device ,const char *head ,const char *tail)
{
    uint8_t len = Command_rx_GetLength(device);
    uint8_t free_date = 0;
    uint8_t data_len = 0;

    for (uint16_t read = 0; read + 4 <= len; read++)
    {
        if (Command_rx_Peek(device, read) == (uint8_t)head[0] &&
            Command_rx_Peek(device, read + 1) == (uint8_t)head[1] &&
            Command_rx_Peek(device, read + 2) == (uint8_t)head[2] &&
            Command_rx_Peek(device, read + 3) == (uint8_t)head[3])
        {
            free_date = read;
            for (uint16_t read2 = read + 5; read2 + 4 <= len; read2++)
            {
                if (Command_rx_Peek(device, read2) == (uint8_t)tail[0] &&
                    Command_rx_Peek(device, read2 + 1) == (uint8_t)tail[1] &&
                    Command_rx_Peek(device, read2 + 2) == (uint8_t)tail[2] &&
                    Command_rx_Peek(device, read2 + 3) == (uint8_t)tail[3])
                {
                    data_len = read2 - read - 4;
                    goto GET_END;
                }
            }
            return "error";   // 有帧头还没等到帧尾，保留数据等下次
        }
    }

    if (len > 3) Command_rx_AddReadIndex(device, len - 3);   // 没帧头：丢垃圾，留3字节防半个帧头
    return "error";

    GET_END:

    static uint8_t buff[BUFFER_SIZE];   // static：不能返回局部数组

    Command_rx_AddReadIndex(device, free_date);   // 丢掉帧头前的垃圾
    Command_rx_AddReadIndex(device, 4);           // 跳过帧头
    Command_rx_ReadData(device, buff, data_len);  // 取数据（读指针自动后移）
    Command_rx_AddReadIndex(device, 4);           // 跳过帧尾
    buff[data_len] = '\0';

    return (char*)buff;
}