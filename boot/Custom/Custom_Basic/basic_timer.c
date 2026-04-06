#include "basic_timer.h"
#include "stm32f1xx_hal.h"
#include "stdio.h"
#include "stdbool.h"

volatile SysTick_CallbackType systick_system_handle = NULL;

#ifdef USE_SOFT_TIMER
// 软件定时器结构体（每个定时器的核心参数）
typedef struct
{
    uint32_t timeout_ms;   // 超时时间（ms）
    uint32_t count_ms;     // 当前计数（ms）
    SoftTimer_Mode mode;   // 触发模式
    SoftTimer_Callback cb; // 回调函数
    bool enable;           // 使能标志（true=运行，false=停止）
    bool used;             // 占用标志（true=已注册，false=空闲）
} SoftTimer_HandleTypeDef;

// -------------------------- 2. 配置参数（可按需调整） --------------------------
#define SOFT_TIMER_MAX_NUM 8                                          // 最大支持8个软件定时器（可扩展）
static SoftTimer_HandleTypeDef soft_timers[SOFT_TIMER_MAX_NUM] = {0}; // 定时器数组

// -------------------------- 3. 软件定时器核心API --------------------------
/**
 * @brief  注册软件定时器（分配空闲定时器，初始化参数）
 * @param  timeout_ms: 超时时间（ms）
 * @param  mode: 触发模式（单次/周期性）
 * @param  cb: 回调函数（超时后执行）
 * @retval 定时器ID（0~SOFT_TIMER_MAX_NUM-1），TIMER_ID_ILLEGAL 0xFF表示注册失败
 */
uint8_t SoftTimer_Register(uint32_t timeout_ms, SoftTimer_Mode mode, SoftTimer_Callback cb)
{
    // 入参校验
    if (timeout_ms == 0 || cb == NULL)
        return TIMER_ID_ILLEGAL;

    // 遍历数组，找空闲定时器
    for (uint8_t i = 0; i < SOFT_TIMER_MAX_NUM; i++)
    {
        __disable_irq(); // 关中断保护（避免遍历中修改定时器状态）
        if (!soft_timers[i].used)
        {
            // 初始化定时器参数
            soft_timers[i].timeout_ms = timeout_ms;
            soft_timers[i].count_ms = 0;
            soft_timers[i].mode = mode;
            soft_timers[i].cb = cb;
            soft_timers[i].enable = false; // 默认注册后不启动
            soft_timers[i].used = true;
            __enable_irq();
            return i; // 返回定时器ID
        }
        __enable_irq();
    }
    return TIMER_ID_ILLEGAL; // 无空闲定时器
}

/**
 * @brief  启动软件定时器
 * @param  timer_id: 定时器ID（注册时返回的值）
 * @retval bool: true=启动成功，false=ID无效/定时器未注册
 */
bool SoftTimer_Start(uint8_t timer_id)
{
    if (timer_id >= SOFT_TIMER_MAX_NUM || !soft_timers[timer_id].used)
        return false;

    __disable_irq();
    soft_timers[timer_id].count_ms = 0;  // 重置计数
    soft_timers[timer_id].enable = true; // 使能定时器
    __enable_irq();
    return true;
}

/**
 * @brief  停止软件定时器
 * @param  timer_id: 定时器ID
 * @retval bool: true=停止成功，false=ID无效
 */
bool SoftTimer_Stop(uint8_t timer_id)
{
    if (timer_id >= SOFT_TIMER_MAX_NUM)
        return false;

    __disable_irq();
    soft_timers[timer_id].enable = false;
    __enable_irq();
    return true;
}

/**
 * @brief  删除软件定时器（释放资源）
 * @param  timer_id: 定时器ID
 * @retval bool: true=删除成功，false=ID无效
 */
bool SoftTimer_Delete(uint8_t timer_id)
{
    if (timer_id >= SOFT_TIMER_MAX_NUM)
        return false;

    __disable_irq();
    // 清空定时器参数，标记为空闲
    soft_timers[timer_id].used = false;
    soft_timers[timer_id].enable = false;
    soft_timers[timer_id].cb = NULL;
    __enable_irq();
    return true;
}

static void SoftTimer_Hanlde(void)
{
    // 遍历所有软件定时器，更新计数并检查超时
    for (uint8_t i = 0; i < SOFT_TIMER_MAX_NUM; i++)
    {
        __disable_irq();
        // 仅处理已注册、已使能的定时器
        if (soft_timers[i].used && soft_timers[i].enable)
        {
            soft_timers[i].count_ms++; // 1ms中断，计数+1

            // 检查是否超时
            if (soft_timers[i].count_ms >= soft_timers[i].timeout_ms)
            {
                // 触发回调（先关中断，避免回调中修改定时器状态导致异常）
                if (soft_timers[i].cb != NULL)
                {
                    __enable_irq();      // 回调中允许其他中断（如串口）
                    soft_timers[i].cb(); // 执行用户回调
                    __disable_irq();
                }

                // 处理触发模式
                if (soft_timers[i].mode == SOFT_TIMER_ONCE)
                {
                    soft_timers[i].enable = false; // 单次触发：停止定时器
                }
                else
                {
                    soft_timers[i].count_ms = 0; // 周期触发：重置计数
                }
            }
        }
        __enable_irq();
    }
}

#endif

//  注册SysTick回调函数（上层业务调用）
void SysTick_RegisterCallback(SysTick_CallbackType cb)
{
    // 关中断保护（避免赋值过程中触发中断，导致指针不完整）
    __disable_irq();
    systick_system_handle = cb;
    __enable_irq();
}

void SysTick_Handler(void)
{
    // 注意：HAL库默认会在SysTick_Handler中调用HAL_IncTick()，需保留（否则HAL_Delay失效）
    HAL_IncTick(); // 必须保留！HAL库的系统时钟计数依赖此函数

#ifdef USE_SOFT_TIMER
    SoftTimer_Hanlde();
#endif

    if (systick_system_handle != NULL)
    {
        systick_system_handle();
    }
}
