#ifndef BASIC_TIMER_H
#define BASIC_TIMER_H

#include "stdint.h"
#include "stdbool.h"

// #define USE_SOFT_TIMER 0

typedef void (*SysTick_CallbackType)(void);

#ifdef USE_SOFT_TIMER

#define TIMER_ID_ILLEGAL 0xFF

// 软件定时器回调函数类型（无参无返回值，通用设计）
typedef void (*SoftTimer_Callback)(void);

// -------------------------- 1. 软件定时器核心定义 --------------------------
// 定时器触发模式
typedef enum
{
    SOFT_TIMER_ONCE = 0, // 单次触发（触发后自动停止）
    SOFT_TIMER_PERIODIC  // 周期性触发（持续循环）
} SoftTimer_Mode;

uint8_t SoftTimer_Register(uint32_t timeout_ms, SoftTimer_Mode mode, SoftTimer_Callback cb);
bool SoftTimer_Start(uint8_t timer_id);
bool SoftTimer_Stop(uint8_t timer_id);
bool SoftTimer_Delete(uint8_t timer_id);

#endif

extern volatile uint32_t g_system_ms;

void SysTick_RegisterCallback(SysTick_CallbackType cb);
void TIM1_UP_IRQHandler(void);

#endif
