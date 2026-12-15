#include "main.h"
#include <string.h>
#include <usart.h>

#include "uart.h"

static UART_HandleTypeDef *handle[UART_NUM] = {
    [uart1] = &huart1,
    [uart2] = &huart2,
    [uart3] = &huart3,
    [uart5] = &huart5,
    [uart7] = &huart7,
    [uart10] = &huart10,
};

__attribute__((section(".RAM_D1"), aligned(32)))
static uint8_t tx_buffer[UART_NUM][BUFFER_SIZE];
static uint8_t rx_buffer[UART_NUM][BUFFER_SIZE];
volatile static uint8_t tx_writeindex[UART_NUM];
volatile static uint8_t rx_writeindex[UART_NUM];
volatile static uint8_t tx_readindex[UART_NUM];
volatile static uint8_t rx_readindex[UART_NUM];
static uart_callback callback[UART_NUM];

void Command_tx_AddReadIndex(uart_type device , uint8_t length)
{
    tx_readindex[device] += length;
    tx_readindex[device] %= BUFFER_SIZE;
}

void Command_rx_AddReadIndex(uart_type device , uint8_t length)
{
    rx_readindex[device] += length;
    rx_readindex[device] %= BUFFER_SIZE;
}

uint8_t Command_tx_Read(uart_type device , uint8_t i) {
    uint8_t index = i % BUFFER_SIZE;
    return tx_buffer[device][index];
}

uint8_t Command_rx_Read(uart_type device , uint8_t i) {
    uint8_t index = i % BUFFER_SIZE;
    return rx_buffer[device][index];
}

uint8_t Command_tx_GetLength(uart_type device) {
    return (tx_writeindex[device] + BUFFER_SIZE - tx_readindex[device]) % BUFFER_SIZE;
}

uint8_t Command_rx_GetLength(uart_type device) {
    return (rx_writeindex[device] + BUFFER_SIZE - rx_readindex[device]) % BUFFER_SIZE;
}

uint8_t Command_tx_GetRemain(uart_type device) {
    return BUFFER_SIZE - 1 - Command_tx_GetLength(device);
}

uint8_t Command_rx_GetRemain(uart_type device) {
    return BUFFER_SIZE - 1 - Command_rx_GetLength(device);
}

uint8_t Command_tx_GetContinuous(uart_type device, uint8_t **ptr)
{
    uint8_t  len    = Command_tx_GetLength(device);
    uint16_t to_end = BUFFER_SIZE - tx_readindex[device];
    *ptr = &tx_buffer[device][tx_readindex[device]];
    return (len < to_end) ? len : (uint8_t)to_end;
}

uint8_t Command_tx_Write(uart_type device , uint8_t *data, uint8_t length) {

    if (Command_tx_GetRemain(device) < length) {
        return 0;
    }

    if (tx_writeindex[device] + length < BUFFER_SIZE) {
        memcpy(tx_buffer[device] + tx_writeindex[device], data, length);
        tx_writeindex[device] += length;
    } else {
        uint8_t firstLength = BUFFER_SIZE - tx_writeindex[device];
        memcpy(tx_buffer[device] + tx_writeindex[device], data, firstLength);
        memcpy(tx_buffer[device], data + firstLength, length - firstLength);
        tx_writeindex[device] = length - firstLength;
    }
    return length;
}

uint8_t Command_rx_Write(uart_type device , uint8_t *data, uint8_t length) {

    if (Command_rx_GetRemain(device) < length) {
        return 0;
    }

    if (rx_writeindex[device] + length < BUFFER_SIZE) {
        memcpy(rx_buffer[device] + rx_writeindex[device], data, length);
        rx_writeindex[device] += length;
    } else {
        uint8_t firstLength = BUFFER_SIZE - rx_writeindex[device];
        memcpy(rx_buffer[device] + rx_writeindex[device], data, firstLength);
        memcpy(rx_buffer[device], data + firstLength, length - firstLength);
        rx_writeindex[device] = length - firstLength;
    }
    return length;
}

uint8_t Command_rx_Peek(uart_type device, uint8_t offset)
{
    return Command_rx_Read(device, rx_readindex[device] + offset);
}

uint8_t Command_rx_ReadData(uart_type device, uint8_t *data, uint8_t length)
{
    if (Command_rx_GetLength(device) < length) {
        length = Command_rx_GetLength(device);
    }

    if (rx_readindex[device] + length < BUFFER_SIZE) {
        memcpy(data, rx_buffer[device] + rx_readindex[device], length);
    } else {
        uint8_t firstLength = BUFFER_SIZE - rx_readindex[device];
        memcpy(data, rx_buffer[device] + rx_readindex[device], firstLength);
        memcpy(data + firstLength, rx_buffer[device], length - firstLength);
    }
    Command_rx_AddReadIndex(device, length);
    return length;
}

void clear_rx_buffer(uart_type device)
{
    rx_readindex[device] = rx_writeindex[device];
}

void UART_callback(uart_type device, uart_callback func)
{
    callback[device] = func;

    HAL_UARTEx_ReceiveToIdle_DMA(handle[device], rx_buffer[device], BUFFER_SIZE);
    __HAL_DMA_DISABLE_IT(handle[device]->hdmarx, DMA_IT_HT);
}