#ifndef BAISC_FLASH_H
#define BAISC_FLASH_H
#include "stm32f1xx_hal.h"



HAL_StatusTypeDef basic_flash_earse(uint32_t start_addr, uint32_t end_addr);
HAL_StatusTypeDef basic_flash_write(uint32_t start_addr, uint8_t *write_pData, uint16_t size);
void basic_flash_read(uint32_t start_addr, uint8_t *read_data, uint16_t length);
#endif
