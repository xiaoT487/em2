
#include "uart.h"
#include "stdarg.h"
#include <stdio.h>
#include <usart.h>

static UART_HandleTypeDef *handle[UART_NUM] = {
    [uart1] = &huart1,
    [uart2] = &huart2,
    [uart3] = &huart3,
    [uart5] = &huart5,
    [uart7] = &huart7,
    [uart10] = &huart10,
};

__attribute__((section(".RAM_D1"), aligned(32)))
static uint8_t rx_dma[UART_NUM][DMA_SIZE];
static volatile uint8_t tx_busy[UART_NUM];
static volatile uint8_t tx_len[UART_NUM];

volatile uint32_t  rx_time = 0;

void uart_init(void)
{
    HAL_UART_Init(&huart1);
    HAL_UART_Init(&huart2);
    HAL_UART_Init(&huart3);
    HAL_UART_Init(&huart5);
    HAL_UART_Init(&huart7);
    HAL_UART_Init(&huart10);

#if UART5_SBUS_INVERT
    huart5.Instance->CR2 |= USART_CR2_RXINV;
#endif

    for (int i=0;i<UART_NUM;i++)
    {
        UART_receive(i);
    }
}

static uart_type UART_get_device(UART_HandleTypeDef *h)
{
    for (int i=0;i<UART_NUM;i++)
    {
        if (handle[i] == h) return i;
    }
    return UART_NUM;
}

void UART_send(uart_type device , uint8_t *data , uint16_t length)
{
    if (device >= UART_NUM || handle[device] == NULL || data == NULL) return;
    HAL_UART_Transmit(handle[device], data , length, HAL_MAX_DELAY);
}

static void UART_start_tx(uart_type device)
{
    uint8_t *p;
    uint8_t len = Command_tx_GetContinuous(device, &p);

    if (len == 0) {
        tx_busy[device] = 0;
        return;
    }

    tx_len[device] = len;
    if (HAL_UART_Transmit_DMA(handle[device], p, len) == HAL_OK) {
        tx_busy[device] = 1;
    } else {
        tx_busy[device] = 0;
    }
}

void UART_send_async(uart_type device , uint8_t *data , uint16_t length)
{
    if (device >= UART_NUM || handle[device] == NULL || data == NULL || length == 0) return;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (Command_tx_GetRemain(device) >= length) {
        Command_tx_Write(device, data, (uint8_t)length);
    }

    if (!tx_busy[device]) {
        UART_start_tx(device);
    }
    __set_PRIMASK(primask);
}

void UART_send_char(uart_type device, char *data , ...)
{
    va_list ap;
    va_start(ap, data );
    uint8_t buf[BUFFER_SIZE];
    const int len = vsnprintf((char *) buf, BUFFER_SIZE, data, ap);
    va_end(ap);
    UART_send(device, buf, len);
}

void UART_receive(uart_type device)
{
    if (HAL_UARTEx_ReceiveToIdle_DMA(handle[device], rx_dma[device], DMA_SIZE) == HAL_OK) {
        __HAL_DMA_DISABLE_IT(handle[device]->hdmarx, DMA_IT_HT);
    }
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *h, uint16_t Size)
{
    uart_type device = UART_get_device(h);
    if (device == UART_NUM) return;

    Command_rx_Write(device, rx_dma[device], Size);
    UART_receive(device);
    rx_time = HAL_GetTick();
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *h)
{
    for (int i=0;i<UART_NUM;i++)
    {
        if (handle[i] == h)
        {
            Command_tx_AddReadIndex(i, tx_len[i]);
            UART_start_tx(i);
            break;
        }
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *h)
{
    uart_type device = UART_get_device(h);
    if (device == UART_NUM) return;

    if (tx_busy[device] && h->gState == HAL_UART_STATE_READY) {
        Command_tx_AddReadIndex(device, tx_len[device]);
        UART_start_tx(device);
    }
    if (h->RxState == HAL_UART_STATE_READY) {
        UART_receive(device);
    }
}