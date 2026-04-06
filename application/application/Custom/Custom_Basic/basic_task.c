#include "basic_task.h"
#include "basic_uart.h"
#include "basic_log.h"
#include "basic_timer.h"
#include "uart_task.h"
#include "basic_flash.h"

uint8_t send_buff[10] = {0};
uint8_t read_buff[10] = {0};
uint16_t read_size = 0;

void Basic_TASK_Handle(void)
{
    static uint16_t count_1000ms_flag = 0;
    static uint8_t count = 0;

    uart_task();

    if (count_1000ms_flag == 1000)
    {
        basic_logi("hello world, %d, %x, %2x, %s", count, count, count, "test");
        count++;
        count_1000ms_flag = 0;
    }
    count_1000ms_flag++;
}
