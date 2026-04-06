#include "basic_uart.h"


HAL_StatusTypeDef basic_uart_send(const uint8_t *pData, uint16_t Size, uint32_t Timeout)
{
    return hal_uart_send(pData, Size, Timeout);
}

bool basic_uart_read(uint8_t *read_buff, uint16_t buff_Size, uint16_t *read_size)
{
    return hal_uart_read(read_buff, buff_Size, read_size);
}

