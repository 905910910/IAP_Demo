#ifndef BASIC_UART_H
#define BASIC_UART_H
#include "usart.h"
#include "stdint.h"
#include "stdbool.h"

HAL_StatusTypeDef basic_uart_send(const uint8_t *pData, uint16_t Size, uint32_t Timeout);
bool basic_uart_read(uint8_t *read_buff, uint16_t buff_Size, uint16_t *read_size);

#endif
