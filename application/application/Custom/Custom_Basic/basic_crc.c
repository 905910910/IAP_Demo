#include "basic_crc.h"
#include "basic_log.h"

uint16_t crc16_ccitt_false(const uint8_t *data, uint32_t length)
{
    // 算法核心参数
    const uint16_t POLYNOMIAL = 0x1021; // 多项式
    uint16_t crc = 0xFFFF;              // 初始值
    if (length == 0)
        return crc;

    // 逐字节计算CRC
    while (length--)
    {
        crc ^= (*data++) << 8; // 左移8位，与CRC高8位异或
        // 逐位处理（16位）
        for (uint8_t i = 0; i < 8; i++)
        {
            if (crc & 0x8000)
            { // 检查最高位是否为1
                crc = (crc << 1) ^ POLYNOMIAL;
            }
            else
            {
                crc <<= 1;
            }
        }
    }

    // 结果无需反转、无需异或（FALSE版本特性）
    return crc & 0xFFFF; // 确保只保留16位
}
