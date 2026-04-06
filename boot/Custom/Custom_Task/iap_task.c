#include "iap_task.h"
#include "basic_flash.h"
#include "basic_log.h"
#include "basic_uart.h"
#include "basic_crc.h"
#include "string.h"
//#include "basic_timer.h"

typedef enum {
    CMD_NONE    = 0x00,
    CMD_SHAKE   = 0x01,
    CMD_ERASE   = 0x02,
    CMD_BURN    = 0x03,
    CMD_READ    = 0x04,
    CMD_OVER    = 0x05,
}CMD_ID;


#define CMD_POS     2
#define LEN_L_POS   4
#define LEN_H_POS   5
#define CRC_LEN     2

// 定义函数指针类型（匹配Cortex-M3的函数调用规则）
typedef void (*pFunction)(void);
#define APP_START_ADDRESS  0x08004000  // App起始地址（Boot结束后的第一个地址

#define MAX_RECEIVE_SIZE    300
#define MAX_BURN_SIZE    300
uint8_t iap_receive_buff[MAX_RECEIVE_SIZE];
uint8_t iap_reply_buff[MAX_RECEIVE_SIZE];
uint8_t burn_data[MAX_BURN_SIZE];
uint8_t read_data[MAX_BURN_SIZE];

uint16_t iap_recive_count;
uint16_t receive_crc;
uint16_t receive_data_len;
uint8_t receive_cmd;
bool iap_flag = false;


//uint8_t iap_check_timer = 0;


/**
 * @brief  从Boot跳转到App的核心函数
 * @param  无
 * @retval 无（跳转成功后不会返回）
 */
void Boot2App(void)
{
    pFunction JumpToApp;
    uint32_t AppStackAddr;
    uint32_t AppEntryAddr;
    basic_logi("boot2app\r\n");

	__disable_irq();
	
	// 新增：清零FAULTMASK和PRIMASK（关键！）
	__set_FAULTMASK(0);
	__set_PRIMASK(0);
	
	// 原代码：关闭SysTick、设MSP、配置VTOR...
	SysTick->CTRL = 0;
	SysTick->VAL = 0;
	SCB->ICSR |= SCB_ICSR_PENDSTCLR_Msk;
	
	__set_MSP(AppStackAddr);
	__DSB();
	
	SCB->VTOR = APP_START_ADDRESS;
	__DSB();
	__ISB();
	
	__enable_irq();
	
	AppEntryAddr = *(__IO uint32_t *)(APP_START_ADDRESS + 4);
	JumpToApp = (pFunction)AppEntryAddr;
	JumpToApp();
    while(1);
}


static uint16_t reply_package(CMD_ID cmd_id, uint8_t *reply_data, uint16_t data_size)
{
    memset(iap_reply_buff, 0, MAX_RECEIVE_SIZE);
    iap_reply_buff[0] = 0xAA;
    iap_reply_buff[1] = 0x12;

    iap_reply_buff[2] = cmd_id;
    iap_reply_buff[3] = 0x00;
    
    if (reply_data == NULL) {
        iap_reply_buff[4] = 0x00;
        iap_reply_buff[5] = 0x00;
    } else {
        iap_reply_buff[4] = data_size & 0xFF;
        iap_reply_buff[5] = (data_size & 0xFF00) >> 8;
        memcpy(&iap_reply_buff[6], reply_data, data_size);
    }

    uint16_t crc = crc16_ccitt_false(iap_reply_buff, 6 + data_size);
    iap_reply_buff[6 + data_size] = crc & 0x00FF;;
    iap_reply_buff[7 + data_size] = (crc & 0xFF00) >> 8;

    return (data_size + 8);
}

static void cmd_shake_handle(void)
{
//    if (iap_check_timer != 0) {
//        SoftTimer_Stop(iap_check_timer);
//        SoftTimer_Delete(iap_check_timer);
//    }

    uint16_t send_size = 0;
    send_size = reply_package(CMD_SHAKE, NULL, 0);
    basic_uart_send(iap_reply_buff, send_size, 100);
}

static void cmd_earse_handle(void)
{
    uint8_t result = 0;
    uint16_t send_size = 0;
    uint16_t earse_len = (iap_receive_buff[10] & 0x00FF) | ((iap_receive_buff[11] & 0x00FF) << 8);
    uint32_t earse_start_addr = (iap_receive_buff[6] & 0x000000FF) | ((iap_receive_buff[7] & 0x000000FF) << 8) | \
                                ((iap_receive_buff[8] & 0x000000FF) << 16) | ((iap_receive_buff[9] & 0x000000FF) << 24);
    if (basic_flash_earse(earse_start_addr, earse_start_addr + earse_len - 1) == HAL_OK){
        result = 1;
    }

    send_size = reply_package(CMD_ERASE, &result, 1);
    basic_uart_send(iap_reply_buff, send_size, 100);
}

static void cmd_burn_handle(void)
{
    uint8_t result = 0;
    uint16_t send_size = 0;
    uint16_t burn_len = (((iap_receive_buff[4] & 0x00FF) | ((iap_receive_buff[5] & 0x00FF) << 8)) - 4);
    uint32_t burn_start_addr = (iap_receive_buff[6] & 0x000000FF) | ((iap_receive_buff[7] & 0x000000FF) << 8) | \
                            ((iap_receive_buff[8] & 0x000000FF) << 16) | ((iap_receive_buff[9] & 0x000000FF) << 24);
    memcpy(burn_data, &iap_receive_buff[10], burn_len);

    if (basic_flash_write(burn_start_addr, burn_data, burn_len) == HAL_OK){
       result = 1;
    }

    send_size = reply_package(CMD_BURN, &result, 1);
    basic_uart_send(iap_reply_buff, send_size, 100);
}

static void cmd_read_handle(void)
{
    uint16_t send_size = 0;
    uint16_t read_len = ((iap_receive_buff[10] & 0x00FF) | ((iap_receive_buff[11] & 0x00FF) << 8));
    uint32_t read_start_addr = (iap_receive_buff[6] & 0x000000FF) | ((iap_receive_buff[7] & 0x000000FF) << 8) | \
                            ((iap_receive_buff[8] & 0x000000FF) << 16) | ((iap_receive_buff[9] & 0x000000FF) << 24);
    
    memset(read_data, 0, read_len);
    basic_flash_read(read_start_addr, read_data, read_len);
    send_size = reply_package(CMD_READ, read_data, read_len);
    
    basic_uart_send(iap_reply_buff, send_size, 100);
}

static void cmd_over_handle(void)
{
    uint16_t send_size = 0;
    send_size = reply_package(CMD_OVER, NULL, 0);
    basic_uart_send(iap_reply_buff, send_size, 100);
    iap_flag = false;
    Boot2App();
}



//void iap_check_timer_handler(void)
//{
//    Boot2App();
//}


void iap_task(void)
{
    static uint16_t count = 0;
    if (iap_flag == false) {
        if (count < 500) {
            count++;
        } else {
            count = 0;
            Boot2App();
        }
    }

    if (basic_uart_read(iap_receive_buff, MAX_RECEIVE_SIZE, &iap_recive_count)) {    
        receive_crc = crc16_ccitt_false(iap_receive_buff, (uint32_t)(iap_recive_count - 2));
        receive_data_len = iap_receive_buff[LEN_L_POS] | ((iap_receive_buff[LEN_H_POS] & 0x00FF) << 8);
            #if BASIC_LOG_USE
                // 数据回显
                basic_uart_send(iap_receive_buff, iap_recive_count, 100);
            #endif
        if ((receive_crc & 0xFF) == iap_receive_buff[iap_recive_count - 2] && \
            ((receive_crc & 0xFF00) >> 8) == iap_receive_buff[iap_recive_count - 1]) {
            
            receive_cmd = iap_receive_buff[CMD_POS];
            switch (receive_cmd)
            {
                case CMD_SHAKE: {
                    iap_flag = true;
                    cmd_shake_handle();
                }
                break;
                
                case CMD_ERASE: {
                    cmd_earse_handle();
                }
                break;

                case CMD_BURN: {
                    cmd_burn_handle();
                }
                break;

                case CMD_READ: {
                    cmd_read_handle();
                }
                break;

                case CMD_OVER: {
                    cmd_over_handle();
                }
                break;

                case CMD_NONE: {

                }
                break;
                
                default:
                
                break;
            }
        } else {
            basic_loge("crc fail, 0x%04X, len %d\r\n", receive_crc, iap_recive_count);

//            #if BASIC_LOG_USE
//                // 数据回显
//                basic_uart_send(iap_receive_buff, iap_recive_count, 100);
//            #endif
        }
    }
}

