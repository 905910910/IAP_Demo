#include "basic_task.h"
#include "basic_uart.h"
#include "basic_log.h"
#include "basic_timer.h"
#include "iap_task.h"
#include "basic_flash.h"

uint8_t send_buff[10] = {0};
uint8_t read_buff[10] = {0};
uint16_t read_size = 0;

//uint32_t write_addr = 0x08004000;
//uint8_t write_data[6] = {0x11,0x12,0x13,0x14,0x15,0x16};
//uint8_t read_data_2[6];
//uint32_t last_addr = 0x08004005;

// 与systick定时器绑定，每1ms触发一次
void Basic_TASK_Handle(void)
{
    static uint16_t count_1000ms_flag = 0;
    static uint8_t count = 0;

    iap_task();

    if (count_1000ms_flag == 1000)
    {
        // basic_logi("hello world, %d, %x, %2x, %s", count, count, count, "test");
        count++;
        count_1000ms_flag = 0;
        
//        basic_flash_earse(write_addr, write_addr + sizeof(write_data));
//        basic_flash_write(write_addr, write_data, (sizeof(write_data)));
//		basic_logi("%d", write_addr);
//        basic_flash_read(write_addr, read_data_2, sizeof(read_data_2));

//        basic_logi("%x, %x, %x, %x, %x, %x", read_data_2[0], read_data_2[1], read_data_2[2], read_data_2[3], read_data_2[4], read_data_2[5]);
    }
    count_1000ms_flag++;
}
