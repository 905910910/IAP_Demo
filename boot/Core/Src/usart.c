/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    usart.c
 * @brief   This file provides code for the configuration
 *          of the USART instances.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "usart.h"
#include "stm32f1xx_hal_dma.h"
/* USER CODE BEGIN 0 */
#include "stdbool.h"
#include "string.h"

#define UART1_RX_BUF_SIZE 300  // 接收缓冲区大小
uint8_t uart1_rx_buf[UART1_RX_BUF_SIZE]; // DMA接收缓冲区
uint8_t uart1_receive_buf[UART1_RX_BUF_SIZE]; // DMA接收缓冲区
uint16_t uart1_rx_len = 0;               // 实际接收数据长度
bool uart1_receive_buff_have_data = false;
/* USER CODE END 0 */

UART_HandleTypeDef huart1;
DMA_HandleTypeDef hdma_usart1_rx;

/* USART1 init function */
void MX_USART1_UART_Init(void)
{
    /* USER CODE BEGIN USART1_Init 0 */
    /* USER CODE END USART1_Init 0 */

    /* USER CODE BEGIN USART1_Init 1 */
    /* USER CODE END USART1_Init 1 */
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 230400;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }
    /* USER CODE BEGIN USART1_Init 2 */
    // 初始化时启动Idle+DMA接收（替代在MspInit中启动，更规范）
    HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart1_rx_buf, UART1_RX_BUF_SIZE);
    __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT); // 禁用半传输中断（仅保留完成/错误）
    /* USER CODE END USART1_Init 2 */
}

void HAL_UART_MspInit(UART_HandleTypeDef *uartHandle)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    if (uartHandle->Instance == USART1)
    {
        /* USER CODE BEGIN USART1_MspInit 0 */
        /* USER CODE END USART1_MspInit 0 */
        // 1. 使能时钟
        __HAL_RCC_USART1_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
        __HAL_RCC_DMA1_CLK_ENABLE(); // 显式使能DMA时钟（CubeMX可能漏生成）

        // 2. 配置GPIO
        /**USART1 GPIO Configuration
        PA9     ------> USART1_TX
        PA10    ------> USART1_RX
        */
        GPIO_InitStruct.Pin = GPIO_PIN_9;
        GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        GPIO_InitStruct.Pin = GPIO_PIN_10;
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

        // 3. 配置DMA（USART1_RX对应DMA1 Channel5）
        hdma_usart1_rx.Instance = DMA1_Channel5;
        hdma_usart1_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
        hdma_usart1_rx.Init.PeriphInc = DMA_PINC_DISABLE;
        hdma_usart1_rx.Init.MemInc = DMA_MINC_ENABLE;
        hdma_usart1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
        hdma_usart1_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
        hdma_usart1_rx.Init.Mode = DMA_NORMAL;
        hdma_usart1_rx.Init.Priority = DMA_PRIORITY_LOW;
        if (HAL_DMA_Init(&hdma_usart1_rx) != HAL_OK)
        {
            Error_Handler();
        }

        // 4. 关联DMA到串口
        __HAL_LINKDMA(uartHandle, hdmarx, hdma_usart1_rx);

        // 5. 配置中断（NVIC层）
        // USART1中断配置
        HAL_NVIC_SetPriority(USART1_IRQn, 1, 0); // 降低优先级（避免抢占其他中断）
        HAL_NVIC_EnableIRQ(USART1_IRQn);
        // DMA1 Channel5中断配置（CubeMX默认漏配，需手动加）
        HAL_NVIC_SetPriority(DMA1_Channel5_IRQn, 2, 0);
        HAL_NVIC_EnableIRQ(DMA1_Channel5_IRQn);

        /* USER CODE BEGIN USART1_MspInit 1 */
        /* USER CODE END USART1_MspInit 1 */
    }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef *uartHandle)
{
    if (uartHandle->Instance == USART1)
    {
        /* USER CODE BEGIN USART1_MspDeInit 0 */
        /* USER CODE END USART1_MspDeInit 0 */
        // 1. 禁用外设时钟
        __HAL_RCC_USART1_CLK_DISABLE();
        // 2. 反初始化GPIO
        HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9 | GPIO_PIN_10);
        // 3. 反初始化DMA
        HAL_DMA_DeInit(uartHandle->hdmarx);
        // 4. 禁用中断
        HAL_NVIC_DisableIRQ(USART1_IRQn);
        HAL_NVIC_DisableIRQ(DMA1_Channel5_IRQn);
        /* USER CODE BEGIN USART1_MspDeInit 1 */
        /* USER CODE END USART1_MspDeInit 1 */
    }
}

/* USER CODE BEGIN 1 */
// 核心回调：Idle中断/DMA完成时触发（HAL库官方回调）
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart->Instance == USART1)
    {
        // 1. 记录实际接收长度（Size是HAL库自动计算的有效字节数）
        uart1_rx_len = Size;

        // // 2. 回显数据（示例逻辑，可替换为业务处理）
        // if (uart1_rx_len > 0 && uart1_rx_len <= UART1_RX_BUF_SIZE)
        // {
        //     HAL_UART_Transmit(&huart1, uart1_rx_buf, uart1_rx_len, 100); // 超时100ms足够
        // }
        memcpy(uart1_receive_buf, uart1_rx_buf, uart1_rx_len);
        uart1_receive_buff_have_data = true;
        // 3. 重启Idle+DMA接收（循环模式下仍需重启，保证下一次接收）
        // 先清除DMA标志，避免残留中断触发
        __HAL_DMA_CLEAR_FLAG(&hdma_usart1_rx, DMA_FLAG_TC5 | DMA_FLAG_HT5 | DMA_FLAG_TE5);
        HAL_DMA_Start(&hdma_usart1_rx, (uint32_t)&huart1.Instance->DR, (uint32_t)uart1_rx_buf, UART1_RX_BUF_SIZE);
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart1_rx_buf, UART1_RX_BUF_SIZE);
        __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);

        // 4. 清空缓冲区（仅清空有效数据部分，而非整个缓冲区，节省资源）
        if (uart1_rx_len > 0)
        {
            memset(uart1_rx_buf, 0, uart1_rx_len);
        }
    }
}

// 错误回调：串口/DMA错误时重启接收
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        // 1. 清除错误标志
        __HAL_UART_CLEAR_FLAG(huart, UART_FLAG_PE | UART_FLAG_FE | UART_FLAG_ORE | UART_FLAG_NE);
        // 2. 重启接收
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart1_rx_buf, UART1_RX_BUF_SIZE);
        __HAL_DMA_DISABLE_IT(&hdma_usart1_rx, DMA_IT_HT);
        // 3. 清空缓冲区
        memset(uart1_rx_buf, 0, UART1_RX_BUF_SIZE);
    }
}

// USART1中断服务函数（CubeMX可能自动生成，若未生成需手动加）
void USART1_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart1);
}

// DMA1 Channel5中断服务函数（必须手动加，CubeMX默认漏生成）
void DMA1_Channel5_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_usart1_rx);
}

// 封装串口发送函数（上层调用）
HAL_StatusTypeDef hal_uart_send(const uint8_t *pData, uint16_t Size, uint32_t Timeout)
{
    return HAL_UART_Transmit(&huart1, pData, Size, Timeout);
}

bool hal_uart_read(uint8_t *read_buff, uint16_t buff_Size, uint16_t *read_size)
{
    if (uart1_receive_buff_have_data && read_buff != NULL && buff_Size <= UART1_RX_BUF_SIZE && uart1_rx_len <= buff_Size) {
        *read_size = uart1_rx_len;
        memcpy(read_buff, uart1_receive_buf, uart1_rx_len);
        memset(uart1_receive_buf, 0, uart1_rx_len);
        uart1_receive_buff_have_data = false;
        
        return true;
    } else {
        return false;
    }
}



void Boot_UART_Interrupt_Clean(void)
{
    // 1. 先关闭全局中断，避免清理过程中触发中断
    __disable_irq();
    
    // 2. 复位串口1外设（彻底清空串口状态）
    RCC->APB2RSTR |= RCC_APB2RSTR_USART1RST;  // 置1：复位USART1
    __NOP();__NOP();  // 等待复位完成
    RCC->APB2RSTR &= ~RCC_APB2RSTR_USART1RST; // 置0：取消复位
    
    // 3. 清空串口1所有状态位（关键：清除残留的中断挂起）
    USART1->SR = 0x0000;  // 清空所有状态位（RXNE/IDLE/ERROR等）
    USART1->DR = 0x0000;  // 清空数据寄存器
    
    // 4. 若用DMA接收，清空DMA中断状态

    __HAL_DMA_CLEAR_FLAG(&hdma_usart1_rx, DMA_FLAG_GL5); // 清空DMA2通道5所有标志
    HAL_DMA_Abort(&hdma_usart1_rx); // 终止DMA接收（若残留）
    
    // 5. 重新使能串口1中断（强制恢复，不管App是否修改）
    NVIC_ClearPendingIRQ(USART1_IRQn);  // 清除NVIC挂起位
    NVIC_EnableIRQ(USART1_IRQn);        // 强制使能USART1中断

    NVIC_ClearPendingIRQ(DMA1_Channel5_IRQn);
    NVIC_EnableIRQ(DMA1_Channel5_IRQn);
    
    
    // 7. 开启全局中断
    __enable_irq();
}
/* USER CODE END 1 */
