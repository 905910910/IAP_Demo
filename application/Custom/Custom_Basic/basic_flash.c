#include "basic_flash.h"
#include "basic_log.h"

#define FLASH_SAVE_ADDR 0x08004000

static HAL_StatusTypeDef basic_flash_unlock(void)
{
    return HAL_FLASH_Unlock();
}

static HAL_StatusTypeDef basic_flash_lock(void)
{
    return HAL_FLASH_Lock();
}

static HAL_StatusTypeDef basic_flash_earse_page(uint32_t page_addr)
{
    HAL_StatusTypeDef result = HAL_ERROR;
    FLASH_EraseInitTypeDef FlashSet;
    FlashSet.TypeErase = FLASH_TYPEERASE_PAGES;
    FlashSet.PageAddress = page_addr;
    FlashSet.NbPages = 1;

    uint32_t error_code = 0;
    result = HAL_FLASHEx_Erase(&FlashSet, &error_code);
    //	if (HAL_OK != result) {
    //        basic_logi("eare flash error %d", error_code);
    //    }
    return result;
}

HAL_StatusTypeDef basic_flash_earse(uint32_t start_addr, uint32_t end_addr)
{
    if ((start_addr - 0x08000000) % 0x400 != 0)
    {
        return HAL_ERROR;
    }

    if (HAL_OK == basic_flash_unlock())
    {
        uint32_t earse_addr = start_addr;
        do
        {
            if (HAL_OK != basic_flash_earse_page(earse_addr))
            {
                basic_flash_lock();
                return HAL_ERROR;
            }
            earse_addr += 0x400;
        } while (earse_addr < end_addr);
        basic_flash_lock();
        return HAL_OK;
    }
    return HAL_ERROR;
}

HAL_StatusTypeDef basic_flash_write(uint32_t start_addr, uint8_t *write_pData, uint16_t size)
{
    if (HAL_OK == basic_flash_unlock())
    {
        uint16_t half_word = 0;
        for (uint16_t i = 0; i < (size / 2); i++)
        {
            half_word = ((write_pData[2 * i + 1] & 0x00FF) << 8) | (write_pData[2 * i] & 0x00FF);
            if (HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, start_addr + 2 * i, half_word))
            {
                basic_flash_lock();
                return HAL_ERROR;
            }
        }
        if (size % 2 == 1)
        {
            uint32_t read_addr = start_addr + size;
            uint8_t read_data = *(__IO uint8_t *)(read_addr); // 以字节为单位读取Flash
            half_word = ((read_data & 0x00FF) << 8) | (write_pData[size - 1] & 0x00FF);
            if (HAL_OK != HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, (start_addr + size - 1), half_word))
            {
                basic_flash_lock();
                return HAL_ERROR;
            }
        }

        basic_flash_lock();
        return HAL_OK;
    }
    return HAL_ERROR;
}

void basic_flash_read(uint32_t start_addr, uint8_t *read_data, uint16_t length)
{
    uint32_t read_addr = start_addr;
    for (uint16_t i = 0; i < length; i++)
    {
        read_data[i] = *(__IO uint8_t *)(read_addr + i); // 以字节为单位读取Flash
    }
}
