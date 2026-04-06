#include "uart_task.h"
#include "basic_flash.h"
#include "basic_log.h"
#include "basic_uart.h"
#include "basic_crc.h"
#include "string.h"

typedef enum
{
    CMD_NONE = 0x00,
    CMD_SHAKE = 0x01,
    CMD_ERASE = 0x02,
    CMD_BURN = 0x03,
    CMD_READ = 0x04,
    CMD_OVER = 0x05,
} CMD_ID;

#define CMD_POS 2
#define LEN_L_POS 4
#define LEN_H_POS 5
#define CRC_LEN 2

#define MAX_RECEIVE_SIZE 300
#define MAX_BURN_SIZE 300
uint8_t iap_receive_buff[MAX_RECEIVE_SIZE];
uint8_t iap_reply_buff[MAX_RECEIVE_SIZE];
uint8_t burn_data[MAX_BURN_SIZE];
uint8_t read_data[MAX_BURN_SIZE];

uint16_t iap_recive_count;
uint16_t receive_crc;
uint16_t receive_data_len;
uint8_t receive_cmd;

static uint16_t reply_package(CMD_ID cmd_id, uint8_t *reply_data, uint16_t data_size)
{
    memset(iap_reply_buff, 0, MAX_RECEIVE_SIZE);
    iap_reply_buff[0] = 0xAA;
    iap_reply_buff[1] = 0x12;

    iap_reply_buff[2] = cmd_id;
    iap_reply_buff[3] = 0x00;

    if (reply_data == NULL)
    {
        iap_reply_buff[4] = 0x00;
        iap_reply_buff[5] = 0x00;
    }
    else
    {
        iap_reply_buff[4] = data_size & 0xFF;
        iap_reply_buff[5] = (data_size & 0xFF00) >> 8;
        memcpy(&iap_reply_buff[6], reply_data, data_size);
    }

    uint16_t crc = crc16_ccitt_false(iap_reply_buff, 6 + data_size);
    iap_reply_buff[6 + data_size] = crc & 0x00FF;
    ;
    iap_reply_buff[7 + data_size] = (crc & 0xFF00) >> 8;

    return (data_size + 8);
}

void JumpToBoot(void)
{
    // 1. 关闭所有中断，避免干扰
    __disable_irq();

    // 2. 获取Boot的复位函数地址（Boot向量表+4）
    void (*boot_reset)(void) = (void (*)(void))(*((uint32_t *)0x08000004));

    // 3. 设置栈顶为Boot的栈顶地址（Boot向量表+0）
    __set_MSP(*(uint32_t *)0x08000000);

    // 4. 跳转到Boot
    boot_reset();
}

void uart_task(void)
{
    if (basic_uart_read(iap_receive_buff, MAX_RECEIVE_SIZE, &iap_recive_count))
    {
        receive_crc = crc16_ccitt_false(iap_receive_buff, (uint32_t)(iap_recive_count - 2));
        receive_data_len = iap_receive_buff[LEN_L_POS] | ((iap_receive_buff[LEN_H_POS] & 0x00FF) << 8);

        if ((receive_crc & 0xFF) == iap_receive_buff[iap_recive_count - 2] &&
            ((receive_crc & 0xFF00) >> 8) == iap_receive_buff[iap_recive_count - 1])
        {

            receive_cmd = iap_receive_buff[CMD_POS];
            switch (receive_cmd)
            {
            case CMD_SHAKE:
            {
                NVIC_SystemReset();
            }
            break;

            default:

                break;
            }
        }
        else
        {
            basic_loge("crc fail, 0x%04X, len %d\r\n", receive_crc, iap_recive_count);

#if BASIC_LOG_USE
            // 数据回显
            basic_uart_send(iap_receive_buff, iap_recive_count, 100);
#endif
        }
    }
}
