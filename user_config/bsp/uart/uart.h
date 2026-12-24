
#ifndef MIAO1_UART_H
#define MIAO1_UART_H

#include <stdint.h>

#define BUFFER_SIZE 256
#define DMA_SIZE 128


typedef enum
{
    uart1 ,
    uart2 ,
    uart3 ,
    uart5 ,
    uart7 ,
    uart10 ,
    UART_NUM
} uart_type ;

typedef void (*uart_callback) (uart_type device, const uint8_t *data, uint8_t len);

void uart_init(void);
void UART_send(uart_type device , uint8_t *data , uint16_t length);
void UART_send_async(uart_type device , uint8_t *data , uint16_t length);
void UART_send_char(uart_type device, char *data , ...);
void UART_receive(uart_type device);

void Command_tx_AddReadIndex(uart_type device , uint8_t length);
void Command_rx_AddReadIndex(uart_type device , uint8_t length);
uint8_t Command_tx_Read(uart_type device , uint8_t i);
uint8_t Command_rx_Read(uart_type device , uint8_t i);
uint8_t Command_tx_GetLength(uart_type device);
uint8_t Command_rx_GetLength(uart_type device);
uint8_t Command_tx_GetRemain(uart_type device);
uint8_t Command_rx_GetRemain(uart_type device);
uint8_t Command_tx_GetContinuous(uart_type device, uint8_t **ptr);
uint8_t Command_tx_Write(uart_type device , uint8_t *data, uint8_t length);
uint8_t Command_rx_Write(uart_type device , uint8_t *data, uint8_t length);
uint8_t Command_rx_Peek(uart_type device, uint8_t offset);
uint8_t Command_rx_ReadData(uart_type device, uint8_t *data, uint8_t length);
void clear_rx_buffer(uart_type device);
void UART_callback(uart_type device, uart_callback func);

#endif //MIAO1_UART_H
